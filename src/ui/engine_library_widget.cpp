#include "chesslab/ui/engine_library_widget.hpp"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace chesslab::ui {

EngineLibraryWidget::EngineLibraryWidget(engines::EngineRegistry* registry, QWidget* parent)
    : QWidget(parent), registry_(registry)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(14);
    auto* heading = new QLabel(QStringLiteral("Engines"), this);
    heading->setStyleSheet(QStringLiteral("font-size:22pt;font-weight:700;color:#e6eaf0;"));
    auto* description = new QLabel(
        QStringLiteral("Import UCI-compatible engines once. Your engine library is saved between sessions and shared by Analysis and Engine Match."), this);
    description->setWordWrap(true);
    description->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:10pt;"));
    list_ = new QListWidget(this);
    list_->setStyleSheet(QStringLiteral("QListWidget{background:#141b24;border:1px solid #303946;border-radius:8px;padding:8px;} QListWidget::item{padding:12px;color:#e6eaf0;border-bottom:1px solid #303946;}"));
    auto* actions = new QHBoxLayout;
    auto* add = new QPushButton(QStringLiteral("＋ Import engine"), this);
    auto* remove = new QPushButton(QStringLiteral("Remove"), this);
    add->setFixedHeight(38); remove->setFixedHeight(38);
    actions->addWidget(add); actions->addWidget(remove); actions->addStretch(1);
    root->addWidget(heading);
    root->addWidget(description);
    root->addWidget(list_, 1);
    root->addLayout(actions);
    connect(add, &QPushButton::clicked, this, &EngineLibraryWidget::importEngine);
    connect(remove, &QPushButton::clicked, this, &EngineLibraryWidget::removeSelected);
    connect(registry_, &engines::EngineRegistry::profilesChanged, this, &EngineLibraryWidget::refresh);
    refresh();
}

void EngineLibraryWidget::refresh()
{
    list_->clear();
    for (const auto& profile : registry_->profiles()) {
        auto* item = new QListWidgetItem(
            QStringLiteral("%1\n%2").arg(profile.name, QDir::toNativeSeparators(profile.program)), list_);
        item->setData(Qt::UserRole, profile.id);
        item->setToolTip(profile.program);
    }
    if (registry_->profiles().isEmpty())
        list_->addItem(QStringLiteral("No engines imported yet. Use “Import engine” to add a UCI engine."));
}

void EngineLibraryWidget::importEngine()
{
    const auto path = QFileDialog::getOpenFileName(this, QStringLiteral("Import UCI engine"));
    if (path.isEmpty()) return;
    const auto name = QFileInfo(path).completeBaseName();
    engines::EngineProfile profile;
    profile.name = name;
    profile.program = path;
    if (!registry_->add(profile))
        QMessageBox::warning(this, QStringLiteral("Import failed"), QStringLiteral("The engine needs a name and executable path."));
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
