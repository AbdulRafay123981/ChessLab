#include "chesslab/ui/engine_library_widget.hpp"
#include "chesslab/ui/workspace_style.hpp"

#include <algorithm>
#include <climits>
#include <cstdint>

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace chesslab::ui {

EngineLibraryWidget::EngineLibraryWidget(engines::EngineRegistry* registry, QWidget* parent)
    : QWidget(parent), registry_(registry)
{
    setStyleSheet(workspaceStyleSheet() + QStringLiteral(R"(
        QPushButton#importEngineButton {
            background:#3a3021; border-color:#8f7446; color:#f0e5cf;
        }
        QPushButton#importEngineButton:hover { background:#4a3b26; }
    )"));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(14);
    auto* heading = new QLabel(QStringLiteral("Engines"), this);
    heading->setStyleSheet(QStringLiteral("font-size:22pt;font-weight:700;color:#E8E6E1;"));
    auto* description = new QLabel(
        QStringLiteral("Import UCI-compatible engines once. ChessLab will identify each engine and discover its available configuration options. Your library is shared by Analysis and Engine Match."), this);
    description->setWordWrap(true);
    description->setStyleSheet(QStringLiteral("color:#A6A29A;font-size:10pt;"));
    list_ = new QListWidget(this);
    list_->setStyleSheet(QStringLiteral("QListWidget{background:#1E2024;border:1px solid #2E3238;border-radius:8px;padding:8px;} QListWidget::item{padding:12px;color:#E8E6E1;border-bottom:1px solid #2E3238;}"));
    statusLabel_ = new QLabel(QStringLiteral(""), this);
    statusLabel_->setWordWrap(true);
    statusLabel_->setStyleSheet(QStringLiteral("color:#A6A29A;font-size:9pt;"));
    auto* actions = new QHBoxLayout;
    auto* add = new QPushButton(QStringLiteral("Import engine"), this);
    add->setObjectName(QStringLiteral("importEngineButton"));
    auto* configure = new QPushButton(QStringLiteral("Configure"), this);
    auto* redetect = new QPushButton(QStringLiteral("Re-detect"), this);
    auto* remove = new QPushButton(QStringLiteral("Remove"), this);
    add->setFixedHeight(38); configure->setFixedHeight(38);
    redetect->setFixedHeight(38); remove->setFixedHeight(38);
    actions->addWidget(add); actions->addWidget(configure);
    actions->addWidget(redetect); actions->addWidget(remove); actions->addStretch(1);
    root->addWidget(heading);
    root->addWidget(description);
    root->addWidget(list_, 1);
    root->addWidget(statusLabel_);
    root->addLayout(actions);
    connect(add, &QPushButton::clicked, this, &EngineLibraryWidget::importEngine);
    connect(configure, &QPushButton::clicked, this, &EngineLibraryWidget::configureSelected);
    connect(redetect, &QPushButton::clicked, this, &EngineLibraryWidget::redetectSelected);
    connect(remove, &QPushButton::clicked, this, &EngineLibraryWidget::removeSelected);
    connect(registry_, &engines::EngineRegistry::profilesChanged, this, &EngineLibraryWidget::refresh);
    refresh();
}

void EngineLibraryWidget::refresh()
{
    list_->clear();
    for (const auto& profile : registry_->profiles()) {
        const QString metadata = !profile.metadataDetected
            ? QStringLiteral("Metadata not yet detected")
            : (profile.author.isEmpty() ? QStringLiteral("Author not reported") : profile.author);
        const QString optionSummary = profile.metadataDetected
            ? QStringLiteral("%1 options").arg(profile.discoveredOptions.size())
            : QStringLiteral("Options not yet detected");
        auto* item = new QListWidgetItem(
            QStringLiteral("%1  ·  %2\n%3\n%4")
                .arg(profile.name)
                .arg(optionSummary)
                .arg(metadata)
                .arg(QDir::toNativeSeparators(profile.program)), list_);
        item->setData(Qt::UserRole, profile.id);
        item->setToolTip(profile.program);
    }
    if (registry_->profiles().isEmpty())
        list_->addItem(QStringLiteral("No engines imported yet. Use “Import engine” to add a UCI engine."));
}

void EngineLibraryWidget::importEngine()
{
    if (probingEngine_) {
        QMessageBox::information(this, QStringLiteral("Engine discovery"),
            QStringLiteral("ChessLab is already identifying an engine. Please wait for it to finish."));
        return;
    }
    const auto path = QFileDialog::getOpenFileName(this, QStringLiteral("Import UCI engine"));
    if (path.isEmpty()) return;
    if (!QFileInfo(path).isFile()) {
        QMessageBox::warning(this, QStringLiteral("Import failed"),
            QStringLiteral("The selected executable could not be found."));
        return;
    }
    engines::EngineProfile profile;
    profile.name = QFileInfo(path).completeBaseName();
    profile.program = path;
    beginProbe(profile);
}

void EngineLibraryWidget::redetectSelected()
{
    if (probingEngine_) {
        QMessageBox::information(this, QStringLiteral("Engine discovery"),
            QStringLiteral("ChessLab is already identifying an engine. Please wait for it to finish."));
        return;
    }
    const auto* item = list_->currentItem();
    if (!item || !item->data(Qt::UserRole).isValid()) return;
    const auto* saved = registry_->find(item->data(Qt::UserRole).toString());
    if (!saved) return;
    if (!QFileInfo(saved->program).isFile()) {
        QMessageBox::warning(this, QStringLiteral("Engine discovery"),
            QStringLiteral("The saved engine executable could not be found. The existing profile was left unchanged."));
        return;
    }
    beginProbe(*saved);
}

void EngineLibraryWidget::beginProbe(const engines::EngineProfile& profile)
{
    pendingProfile_ = profile;
    // Preserve the profile ID and user options. Replace discovered metadata
    // only after a successful UCI handshake.
    pendingProfile_.author.clear();
    pendingProfile_.discoveredOptions.clear();
    pendingProfile_.metadataDetected = false;
    replacingExistingProfile_ = !profile.id.isEmpty();
    probeHandshakeComplete_ = false;
    probeFailed_ = false;
    probeError_.clear();

    probingEngine_ = new uci::EngineProcess(this);
    auto* engine = probingEngine_;
    connect(engine, &uci::EngineProcess::engineNameReceived, this,
            [this](const QString& name) {
                if (!name.trimmed().isEmpty()) pendingProfile_.name = name.trimmed();
            });
    connect(engine, &uci::EngineProcess::authorReceived, this,
            [this](const QString& author) {
                if (!author.trimmed().isEmpty()) pendingProfile_.author = author.trimmed();
            });
    connect(engine, &uci::EngineProcess::optionDiscovered, this,
            [this](const uci::EngineOption& option) {
                pendingProfile_.discoveredOptions.push_back(option);
            });
    connect(engine, &uci::EngineProcess::uciHandshakeCompleted, this,
            [this, engine] {
                probeHandshakeComplete_ = true;
                pendingProfile_.metadataDetected = true;
                statusLabel_->setText(QStringLiteral("Identified %1; saving %2 discovered UCI options…")
                    .arg(pendingProfile_.name).arg(pendingProfile_.discoveredOptions.size()));
                engine->shutdown(100, 500);
            });
    connect(engine, &uci::EngineProcess::engineErrorOccurred, this,
            [this, engine](const QString& message) {
                if (probeFailed_) return;
                probeFailed_ = true;
                probeError_ = message;
                if (!engine->isRunning()) finishProbe();
            });
    connect(engine, &uci::EngineProcess::processFinished, this,
            [this](int, QProcess::ExitStatus) {
                if (!probeHandshakeComplete_ && !probeFailed_) {
                    probeFailed_ = true;
                    probeError_ = QStringLiteral("The executable exited before completing its UCI handshake.");
                    finishProbe();
                }
            });
    connect(engine, &uci::EngineProcess::shutdownCompleted, this,
            [this] { finishProbe(); });

    statusLabel_->setText(QStringLiteral("Starting %1 and discovering UCI capabilities…")
        .arg(pendingProfile_.name));
    engine->start(pendingProfile_.program, pendingProfile_.arguments);
}

void EngineLibraryWidget::finishProbe()
{
    if (!probingEngine_) return;
    auto* engine = probingEngine_;
    probingEngine_ = nullptr;
    engine->deleteLater();

    if (probeFailed_ || !probeHandshakeComplete_) {
        statusLabel_->setText(QStringLiteral("Engine discovery failed."));
        QMessageBox::warning(this,
            replacingExistingProfile_ ? QStringLiteral("Engine re-detection failed")
                                       : QStringLiteral("Engine import failed"),
            probeError_.isEmpty()
                ? QStringLiteral("The selected executable did not complete its UCI handshake. The saved profile was left unchanged.")
                : probeError_);
        replacingExistingProfile_ = false;
        return;
    }
    if (!registry_->add(pendingProfile_)) {
        statusLabel_->setText(QStringLiteral("Engine profile could not be saved."));
        QMessageBox::warning(this, QStringLiteral("Engine discovery"),
            QStringLiteral("The discovered metadata could not be saved. The existing profile was left unchanged."));
        replacingExistingProfile_ = false;
        return;
    }
    const QString action = replacingExistingProfile_
        ? QStringLiteral("Re-detected %1").arg(pendingProfile_.name)
        : QStringLiteral("%1 imported").arg(pendingProfile_.name);
    statusLabel_->setText(QStringLiteral("%1 · %2 UCI options discovered.")
        .arg(action).arg(pendingProfile_.discoveredOptions.size()));
    replacingExistingProfile_ = false;
}

void EngineLibraryWidget::configureSelected()
{
    const auto* item = list_->currentItem();
    if (!item || !item->data(Qt::UserRole).isValid()) return;
    const auto* saved = registry_->find(item->data(Qt::UserRole).toString());
    if (!saved) return;
    auto profile = *saved;

    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Configure %1").arg(profile.name));
    dialog.setMinimumWidth(460);
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    QMap<QString, QWidget*> editors;
    for (const auto& option : profile.discoveredOptions) {
        const QString name = QString::fromStdString(option.name);
        const QString fallback = option.defaultValue
            ? QString::fromStdString(*option.defaultValue) : QString();
        const QString current = profile.configuredOptions.value(name, fallback);
        QWidget* editor = nullptr;

        switch (option.type) {
        case uci::OptionType::Check: {
            auto* check = new QCheckBox(&dialog);
            check->setChecked(current.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0
                              || current == QStringLiteral("1"));
            editor = check;
            break;
        }
        case uci::OptionType::Spin: {
            auto* spin = new QSpinBox(&dialog);
            const auto minimum = option.minimum.value_or(0);
            const auto maximum = option.maximum.value_or(100);
            spin->setRange(
                static_cast<int>(std::clamp<std::int64_t>(minimum, INT_MIN, INT_MAX)),
                static_cast<int>(std::clamp<std::int64_t>(maximum, INT_MIN, INT_MAX)));
            bool valid = false;
            const int value = current.toInt(&valid);
            if (valid) spin->setValue(value);
            editor = spin;
            break;
        }
        case uci::OptionType::Combo: {
            auto* combo = new QComboBox(&dialog);
            for (const auto& choice : option.choices)
                combo->addItem(QString::fromStdString(choice));
            const int index = combo->findText(current);
            if (index >= 0) combo->setCurrentIndex(index);
            editor = combo;
            break;
        }
        case uci::OptionType::String: {
            auto* line = new QLineEdit(current, &dialog);
            editor = line;
            break;
        }
        case uci::OptionType::Button:
        case uci::OptionType::Unknown:
            continue;
        }
        if (editor) {
            form->addRow(name, editor);
            editors.insert(name, editor);
        }
    }

    if (editors.isEmpty()) {
        auto* empty = new QLabel(
            QStringLiteral("This engine did not advertise any editable UCI settings."), &dialog);
        empty->setWordWrap(true);
        layout->addWidget(empty);
    } else {
        layout->addLayout(form);
    }

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel,
                                          &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted) return;

    for (auto it = editors.cbegin(); it != editors.cend(); ++it) {
        QString value;
        if (auto* check = qobject_cast<QCheckBox*>(it.value()))
            value = check->isChecked() ? QStringLiteral("true") : QStringLiteral("false");
        else if (auto* spin = qobject_cast<QSpinBox*>(it.value()))
            value = QString::number(spin->value());
        else if (auto* combo = qobject_cast<QComboBox*>(it.value()))
            value = combo->currentText();
        else if (auto* line = qobject_cast<QLineEdit*>(it.value()))
            value = line->text();
        profile.configuredOptions.insert(it.key(), value);
    }

    if (registry_->add(profile))
        statusLabel_->setText(QStringLiteral("Saved configuration for %1.").arg(profile.name));
}

void EngineLibraryWidget::removeSelected()
{
    const auto* item = list_->currentItem();
    if (!item || !item->data(Qt::UserRole).isValid()) return;
    if (QMessageBox::question(this, QStringLiteral("Remove engine"),
        QStringLiteral("Remove %1 from the saved engine library?").arg(item->text().section(QLatin1Char('\n'), 0, 0)))
        != QMessageBox::Yes) return;
    registry_->remove(item->data(Qt::UserRole).toString());
}

} // namespace chesslab::ui
