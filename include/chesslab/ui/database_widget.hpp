#pragma once

#include <QWidget>
#include <QString>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QListWidget;
class QLineEdit;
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
    void filterGames();
    void clearFilters();

    QListWidget* gamesList_ = nullptr;
    QLabel* emptyStateLabel_ = nullptr;
    QPushButton* openButton_ = nullptr;
    QPushButton* deleteButton_ = nullptr;
    QLineEdit* playerSearch_ = nullptr;
    QLineEdit* eventSearch_ = nullptr;
    QComboBox* resultFilter_ = nullptr;
    QComboBox* variantFilter_ = nullptr;
    QCheckBox* fromDateEnabled_ = nullptr;
    QDateEdit* fromDate_ = nullptr;
    QCheckBox* toDateEnabled_ = nullptr;
    QDateEdit* toDate_ = nullptr;
    QLabel* countLabel_ = nullptr;
};

} // namespace chesslab::ui
