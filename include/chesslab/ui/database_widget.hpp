#pragma once

#include <QWidget>
#include <QString>

class QListWidget;
class QPushButton;

namespace chesslab::ui {

class DatabaseWidget final : public QWidget {
    Q_OBJECT

public:
    explicit DatabaseWidget(QWidget* parent = nullptr);
    [[nodiscard]] bool savePgnText(const QString& pgnText);

signals:
    void openGameRequested(const QString& pgnText);

private:
    [[nodiscard]] QString libraryDirectory() const;
    void importPgn();
    void openSelected();
    void deleteSelected();
    void refreshGames();

    QListWidget* gamesList_ = nullptr;
    QPushButton* openButton_ = nullptr;
    QPushButton* deleteButton_ = nullptr;
};

} // namespace chesslab::ui
