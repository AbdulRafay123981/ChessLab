#pragma once

#include <QColor>
#include <QSize>
#include <QWidget>

#include <string>

namespace chesslab::ui {

// One shared visual configuration keeps every board presentation consistent.
struct ChessBoardStyle {
    QColor background{QStringLiteral("#0f141b")};
    QColor lightSquare{QStringLiteral("#d9dfd1")};
    QColor darkSquare{QStringLiteral("#718b73")};
    QColor lightCoordinate{QStringLiteral("#405b43")};
    QColor darkCoordinate{QStringLiteral("#f4f6ef")};
    QColor border{QStringLiteral("#303946")};
    qreal pieceScale = 0.82;
    int coordinateFontSize = 10;
};

class ChessBoardWidget final : public QWidget {
    Q_OBJECT

public:
    explicit ChessBoardWidget(QWidget* parent = nullptr);

    void setFen(const std::string& fen);
    void setBoardStyle(const ChessBoardStyle& style);
    [[nodiscard]] const ChessBoardStyle& boardStyle() const { return style_; }

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString placement_;
    ChessBoardStyle style_;
};

} // namespace chesslab::ui
