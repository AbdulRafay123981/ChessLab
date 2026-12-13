#include "chesslab/ui/database_widget.hpp"
#include "chesslab/games/pgn_codec.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QSaveFile>
#include <QVBoxLayout>

#include <map>
#include <string_view>
#include <vector>

namespace chesslab::ui {
namespace {

constexpr int WhiteRole = Qt::UserRole + 2;
constexpr int BlackRole = Qt::UserRole + 3;
constexpr int EventRole = Qt::UserRole + 4;
constexpr int DateRole = Qt::UserRole + 5;
constexpr int ResultRole = Qt::UserRole + 6;
constexpr int VariantRole = Qt::UserRole + 7;

QString tagValue(const std::map<std::string, std::string>& tags, const char* name)
{
    const auto it = tags.find(name);
    return it == tags.end() ? QString() : QString::fromStdString(it->second);
}

} // namespace

DatabaseWidget::DatabaseWidget(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("databaseWorkspace"));
    setStyleSheet(QStringLiteral(R"(
        QWidget#databaseWorkspace { background:#0f141b; color:#e6eaf0; }
        QFrame#libraryCard { background:#171f29; border:1px solid #303946; border-radius:9px; }
        QPushButton { background:#263342; color:#e6eaf0; border:1px solid #465364;
            border-radius:5px; padding:8px 14px; }
        QPushButton:hover { background:#34465b; }
        QPushButton:disabled { color:#657181; background:#1b2430; }
        QListWidget { background:#111821; color:#d8dee8; border:1px solid #303946;
            border-radius:6px; padding:5px; }
        QListWidget::item { padding:10px 8px; border-bottom:1px solid #263342; }
        QListWidget::item:selected { background:#2b3b4c; color:#ffffff; }
        QLineEdit, QComboBox, QDateEdit {
            background:#111821; color:#e6eaf0; border:1px solid #3a4655;
            border-radius:5px; padding:6px;
        }
        QCheckBox { color:#cbd3dd; spacing:8px; }
        QCheckBox::indicator {
            width:16px; height:16px; border-radius:4px;
            background:#111821; border:1px solid #596271;
        }
        QCheckBox::indicator:hover { border-color:#c9a25e; }
        QCheckBox::indicator:checked {
            background:#c9a25e; border:1px solid #c9a25e;
        }
        QCheckBox::indicator:disabled {
            background:#1b2430; border-color:#3a4655;
        }
    )"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 26, 28, 26);
    root->setSpacing(14);

    auto* heading = new QLabel(QStringLiteral("Saved Games"), this);
    heading->setStyleSheet(QStringLiteral("font-size:22pt;font-weight:700;color:#f0f3f6;"));
    root->addWidget(heading);

    auto* description = new QLabel(
        QStringLiteral("Keep your PGN games in one place. Open a saved game in Analysis, "
                       "or import another PGN file into your local ChessLab library."), this);
    description->setWordWrap(true);
    description->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:10pt;"));
    root->addWidget(description);

    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("libraryCard"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto* toolbar = new QHBoxLayout;
    auto* importButton = new QPushButton(QStringLiteral("Import PGN"), card);
    openButton_ = new QPushButton(QStringLiteral("Open in Analysis"), card);
    deleteButton_ = new QPushButton(QStringLiteral("Delete"), card);
    auto* refreshButton = new QPushButton(QStringLiteral("Refresh"), card);
    toolbar->addWidget(importButton);
    toolbar->addStretch(1);
    toolbar->addWidget(openButton_);
    toolbar->addWidget(deleteButton_);
    toolbar->addWidget(refreshButton);
    layout->addLayout(toolbar);

    auto* filters = new QGridLayout;
    filters->setHorizontalSpacing(10);
    filters->setVerticalSpacing(8);

    playerSearch_ = new QLineEdit(card);
    playerSearch_->setPlaceholderText(QStringLiteral("Search either player"));
    eventSearch_ = new QLineEdit(card);
    eventSearch_->setPlaceholderText(QStringLiteral("Search event name"));

    resultFilter_ = new QComboBox(card);
    resultFilter_->addItem(QStringLiteral("Any result"), QString());
    resultFilter_->addItem(QStringLiteral("White won"), QStringLiteral("1-0"));
    resultFilter_->addItem(QStringLiteral("Black won"), QStringLiteral("0-1"));
    resultFilter_->addItem(QStringLiteral("Draw"), QStringLiteral("1/2-1/2"));
    resultFilter_->addItem(QStringLiteral("Unfinished (*)"), QStringLiteral("*"));

    variantFilter_ = new QComboBox(card);
    variantFilter_->addItem(QStringLiteral("Any variant"), QString());
    variantFilter_->addItem(QStringLiteral("Standard"), QStringLiteral("Standard"));
    variantFilter_->addItem(QStringLiteral("Chess960"), QStringLiteral("Chess960"));

    fromDateEnabled_ = new QCheckBox(QStringLiteral("From"), card);
    fromDate_ = new QDateEdit(QDate::currentDate(), card);
    fromDate_->setCalendarPopup(true);
    fromDate_->setDisplayFormat(QStringLiteral("yyyy.MM.dd"));
    fromDate_->setEnabled(false);

    toDateEnabled_ = new QCheckBox(QStringLiteral("To"), card);
    toDate_ = new QDateEdit(QDate::currentDate(), card);
    toDate_->setCalendarPopup(true);
    toDate_->setDisplayFormat(QStringLiteral("yyyy.MM.dd"));
    toDate_->setEnabled(false);

    filters->addWidget(new QLabel(QStringLiteral("Player"), card), 0, 0);
    filters->addWidget(playerSearch_, 0, 1);
    filters->addWidget(new QLabel(QStringLiteral("Event"), card), 0, 2);
    filters->addWidget(eventSearch_, 0, 3);
    filters->addWidget(new QLabel(QStringLiteral("Result"), card), 1, 0);
    filters->addWidget(resultFilter_, 1, 1);
    filters->addWidget(new QLabel(QStringLiteral("Variant"), card), 1, 2);
    filters->addWidget(variantFilter_, 1, 3);
    filters->addWidget(fromDateEnabled_, 2, 0);
    filters->addWidget(fromDate_, 2, 1);
    filters->addWidget(toDateEnabled_, 2, 2);
    filters->addWidget(toDate_, 2, 3);

    auto* filterFooter = new QHBoxLayout;
    countLabel_ = new QLabel(card);
    countLabel_->setStyleSheet(QStringLiteral("color:#9aa4b2;"));
    auto* clearButton = new QPushButton(QStringLiteral("Clear filters"), card);
    filterFooter->addWidget(countLabel_);
    filterFooter->addStretch(1);
    filterFooter->addWidget(clearButton);

    layout->addLayout(filters);
    layout->addLayout(filterFooter);

    emptyStateLabel_ = new QLabel(
        QStringLiteral("No saved games yet. Import a PGN to start building your library."),
        card);
    emptyStateLabel_->setAlignment(Qt::AlignCenter);
    emptyStateLabel_->setWordWrap(true);
    emptyStateLabel_->setMinimumHeight(180);
    emptyStateLabel_->setStyleSheet(QStringLiteral(
        "color:#a6a29a;background:#111821;border:1px dashed #3a3f47;"
        "border-radius:7px;padding:24px;font-size:10pt;"));
    layout->addWidget(emptyStateLabel_);
    gamesList_ = new QListWidget(card);
    gamesList_->setMinimumHeight(360);
    layout->addWidget(gamesList_, 1);
    root->addWidget(card, 1);

    connect(importButton, &QPushButton::clicked, this, &DatabaseWidget::importPgn);
    connect(openButton_, &QPushButton::clicked, this, &DatabaseWidget::openSelected);
    connect(deleteButton_, &QPushButton::clicked, this, &DatabaseWidget::deleteSelected);
    connect(refreshButton, &QPushButton::clicked, this, &DatabaseWidget::refreshGames);
    connect(clearButton, &QPushButton::clicked, this, &DatabaseWidget::clearFilters);
    connect(gamesList_, &QListWidget::itemDoubleClicked,
            this, [this] { openSelected(); });
    connect(gamesList_, &QListWidget::currentRowChanged, this, [this](int row) {
        const bool selected = row >= 0;
        openButton_->setEnabled(selected);
        deleteButton_->setEnabled(selected);
    });

    connect(playerSearch_, &QLineEdit::textChanged,
            this, &DatabaseWidget::filterGames);
    connect(eventSearch_, &QLineEdit::textChanged,
            this, &DatabaseWidget::filterGames);
    connect(resultFilter_, &QComboBox::currentIndexChanged,
            this, &DatabaseWidget::filterGames);
    connect(variantFilter_, &QComboBox::currentIndexChanged,
            this, &DatabaseWidget::filterGames);
    connect(fromDateEnabled_, &QCheckBox::toggled, this, [this](bool enabled) {
        fromDate_->setEnabled(enabled);
        filterGames();
    });
    connect(toDateEnabled_, &QCheckBox::toggled, this, [this](bool enabled) {
        toDate_->setEnabled(enabled);
        filterGames();
    });
    connect(fromDate_, &QDateEdit::dateChanged,
            this, &DatabaseWidget::filterGames);
    connect(toDate_, &QDateEdit::dateChanged,
            this, &DatabaseWidget::filterGames);

    refreshGames();
}

QString DatabaseWidget::libraryDirectory() const
{
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
        + QStringLiteral("/games");
}

bool DatabaseWidget::savePgnText(const QString& pgnText)
{
    const QByteArray bytes = pgnText.toUtf8();
    auto parsed = games::PgnCodec::parse(std::string_view(
        bytes.constData(), static_cast<std::size_t>(bytes.size())));
    if (!parsed || bytes.isEmpty())
        return false;

    QDir directory;
    if (!directory.mkpath(libraryDirectory()))
        return false;

    const QString basePath = libraryDirectory() + QStringLiteral("/engine-match");
    QString path = basePath + QStringLiteral(".pgn");
    int suffix = 2;
    while (QFileInfo::exists(path))
        path = basePath + QStringLiteral(" (%1).pgn").arg(suffix++);

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)
        || file.write(bytes) != bytes.size()
        || !file.commit())
        return false;

    refreshGames();
    return true;
}

void DatabaseWidget::importPgn()
{
    const QString source = QFileDialog::getOpenFileName(
        this, QStringLiteral("Import PGN"), QString(),
        QStringLiteral("PGN files (*.pgn);;All files (*)"));
    if (source.isEmpty())
        return;

    QFile input(source);
    if (!input.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("Saved Games"),
                             QStringLiteral("Could not read the selected PGN file."));
        return;
    }
    const QByteArray sourceBytes = input.readAll();
    input.close();
    const auto validation = games::PgnCodec::parseMany(std::string_view(
        sourceBytes.constData(), static_cast<std::size_t>(sourceBytes.size())));
    if (!validation) {
        QMessageBox::warning(this, QStringLiteral("Invalid PGN"),
            QStringLiteral("%1\nAt character %2.")
                .arg(QString::fromStdString(validation.error))
                .arg(validation.errorOffset));
        return;
    }

    QDir directory;
    if (!directory.mkpath(libraryDirectory())) {
        QMessageBox::warning(this, QStringLiteral("Saved Games"),
                             QStringLiteral("Could not create the ChessLab game library."));
        return;
    }

    const QFileInfo sourceInfo(source);
    QString destination = libraryDirectory() + QLatin1Char('/')
        + sourceInfo.fileName();
    if (QFileInfo(destination).absoluteFilePath()
        == sourceInfo.absoluteFilePath()) {
        refreshGames();
        return;
    }

    const QString baseName = sourceInfo.completeBaseName();
    const QString suffix = sourceInfo.suffix().isEmpty()
        ? QStringLiteral("pgn") : sourceInfo.suffix();
    int copyIndex = 2;
    while (QFileInfo::exists(destination)) {
        destination = libraryDirectory() + QLatin1Char('/')
            + QStringLiteral("%1 (%2).%3").arg(baseName).arg(copyIndex++).arg(suffix);
    }

    if (!QFile::copy(source, destination)) {
        QMessageBox::warning(this, QStringLiteral("Saved Games"),
                             QStringLiteral("The PGN file could not be copied into the library."));
        return;
    }
    refreshGames();
}

void DatabaseWidget::openSelected()
{
    const auto* item = gamesList_->currentItem();
    if (!item)
        return;
    const QString path = item->data(Qt::UserRole).toString();
    const int gameIndex = item->data(Qt::UserRole + 1).toInt();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("Saved Games"),
                             QStringLiteral("Could not open the selected PGN file."));
        return;
    }
    const QByteArray bytes = file.readAll();
    auto collection = games::PgnCodec::parseMany(std::string_view(
        bytes.constData(), static_cast<std::size_t>(bytes.size())));
    if (!collection || gameIndex < 0
        || static_cast<std::size_t>(gameIndex) >= collection.records.size()) {
        QMessageBox::warning(this, QStringLiteral("Saved Games"),
                             QStringLiteral("The selected game could not be parsed."));
        return;
    }
    emit openGameRequested(QString::fromStdString(
        games::PgnCodec::write(*collection.records[static_cast<std::size_t>(gameIndex)])));
}

void DatabaseWidget::deleteSelected()
{
    const auto* item = gamesList_->currentItem();
    if (!item)
        return;
    const QString path = item->data(Qt::UserRole).toString();
    const int gameIndex = item->data(Qt::UserRole + 1).toInt();
    const QString targetName = gameIndex >= 0
        ? QStringLiteral("this game from the collection")
        : QStringLiteral("the invalid PGN file");
    const auto answer = QMessageBox::question(
        this, QStringLiteral("Delete saved game"),
        QStringLiteral("Remove %1 '%2' from the ChessLab library?")
            .arg(targetName, QFileInfo(path).fileName()));
    if (answer != QMessageBox::Yes)
        return;

    if (gameIndex < 0) {
        if (!QFile::remove(path)) {
            QMessageBox::warning(this, QStringLiteral("Saved Games"),
                                 QStringLiteral("The selected file could not be deleted."));
            return;
        }
        refreshGames();
        return;
    }

    QFile input(path);
    if (!input.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("Saved Games"),
                             QStringLiteral("Could not read the selected collection."));
        return;
    }
    const QByteArray bytes = input.readAll();
    input.close();
    auto collection = games::PgnCodec::parseMany(std::string_view(
        bytes.constData(), static_cast<std::size_t>(bytes.size())));
    if (!collection || static_cast<std::size_t>(gameIndex) >= collection.records.size()) {
        QMessageBox::warning(this, QStringLiteral("Saved Games"),
                             QStringLiteral("The selected game could not be found."));
        return;
    }
    if (collection.records.size() == 1) {
        if (!QFile::remove(path)) {
            QMessageBox::warning(this, QStringLiteral("Saved Games"),
                                 QStringLiteral("The selected file could not be deleted."));
            return;
        }
    } else {
        std::vector<const games::GameRecord*> remaining;
        remaining.reserve(collection.records.size() - 1);
        for (std::size_t i = 0; i < collection.records.size(); ++i) {
            if (i != static_cast<std::size_t>(gameIndex))
                remaining.push_back(collection.records[i].get());
        }
        const QByteArray updated = QByteArray::fromStdString(
            games::PgnCodec::writeMany(remaining));
        QSaveFile output(path);
        if (!output.open(QIODevice::WriteOnly | QIODevice::Text)
            || output.write(updated) != updated.size() || !output.commit()) {
            QMessageBox::warning(this, QStringLiteral("Saved Games"),
                                 QStringLiteral("The collection could not be updated."));
            return;
        }
    }
    refreshGames();
}

void DatabaseWidget::refreshGames()
{
    gamesList_->clear();
    QDir directory(libraryDirectory());
    if (!directory.exists())
        directory.mkpath(QStringLiteral("."));
    const auto files = directory.entryInfoList(
        {QStringLiteral("*.pgn")}, QDir::Files, QDir::Name);
    for (const auto& fileInfo : files) {
        QFile file(fileInfo.absoluteFilePath());
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            auto* item = new QListWidgetItem(
                fileInfo.fileName() + QStringLiteral("  ·  Could not read file"), gamesList_);
            item->setData(Qt::UserRole, fileInfo.absoluteFilePath());
            item->setData(Qt::UserRole + 1, -1);
            continue;
        }
        const QByteArray bytes = file.readAll();
        auto collection = games::PgnCodec::parseMany(std::string_view(
            bytes.constData(), static_cast<std::size_t>(bytes.size())));
        if (!collection) {
            auto* item = new QListWidgetItem(
                fileInfo.fileName() + QStringLiteral("  ·  Invalid PGN"), gamesList_);
            item->setData(Qt::UserRole, fileInfo.absoluteFilePath());
            item->setData(Qt::UserRole + 1, -1);
            continue;
        }
        for (std::size_t i = 0; i < collection.records.size(); ++i) {
            const auto& record = *collection.records[i];
            const auto& tags = record.tags();
            const QString white = tagValue(tags, "White");
            const QString black = tagValue(tags, "Black");
            const QString event = tagValue(tags, "Event");
            const QString date = tagValue(tags, "Date");
            const QString result = QString::fromStdString(record.result());
            const QString variant = record.variant() == chess::Variant::Chess960
                ? QStringLiteral("Chess960") : QStringLiteral("Standard");

            const QString whiteName = white.isEmpty() ? QStringLiteral("White") : white;
            const QString blackName = black.isEmpty() ? QStringLiteral("Black") : black;
            QString description = QStringLiteral("%1  ·  %2 vs %3")
                .arg(fileInfo.fileName(), whiteName, blackName);
            if (!event.isEmpty())
                description += QStringLiteral("  ·  ") + event;
            if (!date.isEmpty())
                description += QStringLiteral("  ·  ") + date;
            description += QStringLiteral("  ·  %1  ·  %2 plies")
                .arg(result)
                .arg(record.mainline().size());

            auto* item = new QListWidgetItem(description, gamesList_);
            item->setData(Qt::UserRole, fileInfo.absoluteFilePath());
            item->setData(Qt::UserRole + 1, static_cast<int>(i));
            item->setData(WhiteRole, white);
            item->setData(BlackRole, black);
            item->setData(EventRole, event);
            item->setData(DateRole, date);
            item->setData(ResultRole, result);
            item->setData(VariantRole, variant);
            item->setToolTip(fileInfo.absoluteFilePath());
        }
    }
    openButton_->setEnabled(false);
    deleteButton_->setEnabled(false);
    filterGames();
}

void DatabaseWidget::filterGames()
{
    const QString player = playerSearch_->text().trimmed();
    const QString event = eventSearch_->text().trimmed();
    const QString result = resultFilter_->currentData().toString();
    const QString variant = variantFilter_->currentData().toString();
    const bool hasFrom = fromDateEnabled_->isChecked();
    const bool hasTo = toDateEnabled_->isChecked();
    const QDate from = fromDate_->date();
    const QDate to = toDate_->date();

    if (hasFrom && hasTo && from > to) {
        for (int i = 0; i < gamesList_->count(); ++i)
            gamesList_->item(i)->setHidden(true);
        gamesList_->setCurrentRow(-1);
        countLabel_->setText(QStringLiteral("Invalid date range: From must not be after To."));
        emptyStateLabel_->setText(QStringLiteral("The start date must not be later than the end date."));
        emptyStateLabel_->show();
        gamesList_->hide();
        return;
    }

    int visible = 0;
    const int total = gamesList_->count();
    for (int i = 0; i < total; ++i) {
        auto* item = gamesList_->item(i);
        const bool validGame = item->data(Qt::UserRole + 1).toInt() >= 0;
        const QString white = item->data(WhiteRole).toString();
        const QString black = item->data(BlackRole).toString();
        const QString itemEvent = item->data(EventRole).toString();
        const QString itemResult = item->data(ResultRole).toString();
        const QString itemVariant = item->data(VariantRole).toString();
        const bool filtersActive = !player.isEmpty() || !event.isEmpty()
            || !result.isEmpty() || !variant.isEmpty() || hasFrom || hasTo;
        bool matches = !validGame
            ? !filtersActive
            : (player.isEmpty()
                || white.contains(player, Qt::CaseInsensitive)
                || black.contains(player, Qt::CaseInsensitive))
                && (event.isEmpty()
                    || itemEvent.contains(event, Qt::CaseInsensitive))
                && (result.isEmpty() || itemResult == result)
                && (variant.isEmpty() || itemVariant == variant);

        if (matches && validGame && (hasFrom || hasTo)) {
            const QDate gameDate = QDate::fromString(
                item->data(DateRole).toString(), QStringLiteral("yyyy.MM.dd"));
            // Unknown or partial PGN dates cannot be placed inside a date range.
            matches = gameDate.isValid()
                && (!hasFrom || gameDate >= from)
                && (!hasTo || gameDate <= to);
        }

        item->setHidden(!matches);
        if (matches)
            ++visible;
    }

    if (gamesList_->currentItem() && gamesList_->currentItem()->isHidden())
        gamesList_->setCurrentRow(-1);
    countLabel_->setText(QStringLiteral("Showing %1 of %2 entries").arg(visible).arg(total));
    if (visible == 0) {
        emptyStateLabel_->setText(total == 0
            ? QStringLiteral("No saved games yet. Import a PGN to start building your library.")
            : QStringLiteral("No games match these filters. Try changing or clearing your filters."));
        emptyStateLabel_->show();
        gamesList_->hide();
    } else {
        emptyStateLabel_->hide();
        gamesList_->show();
    }
}

void DatabaseWidget::clearFilters()
{
    playerSearch_->clear();
    eventSearch_->clear();
    resultFilter_->setCurrentIndex(0);
    variantFilter_->setCurrentIndex(0);
    fromDateEnabled_->setChecked(false);
    toDateEnabled_->setChecked(false);
    fromDate_->setDate(QDate::currentDate());
    toDate_->setDate(QDate::currentDate());
    filterGames();
}

} // namespace chesslab::ui
