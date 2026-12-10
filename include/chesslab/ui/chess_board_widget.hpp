#pragma once
#include <QWidget>
#include <QString>
#include <string>
namespace chesslab::ui {
class ChessBoardWidget final : public QWidget {
    Q_OBJECT
public:
    explicit ChessBoardWidget(QWidget* parent = nullptr);
    void setFen(const std::string& fen);
protected:
    void paintEvent(QPaintEvent* event) override;
private:
    QString placement_;
};
}
