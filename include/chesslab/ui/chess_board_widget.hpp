#pragma once

#include <QColor>
#include <QPoint>
#include <QSize>
#include <QWidget>
#include <QVector>
#include <QElapsedTimer>

class QMouseEvent;
class QKeyEvent;
class QTimer;

#include <string>

namespace chesslab::ui {

// One shared visual configuration keeps every board presentation consistent.
struct ChessBoardStyle {
    QColor background{QStringLiteral("#0f141b")};
    QColor lightSquare{QStringLiteral("#f0d9b5")};
    QColor darkSquare{QStringLiteral("#b58863")};
    QColor lightCoordinate{QStringLiteral("#795638")};
    QColor darkCoordinate{QStringLiteral("#f7ead7")};
    QColor border{QStringLiteral("#303946")};
    qreal pieceScale = 1.00;
    int coordinateFontSize = 10;
};

class ChessBoardWidget final : public QWidget {
    Q_OBJECT

public:
    explicit ChessBoardWidget(QWidget* parent = nullptr);

    void setFen(const std::string& fen);
    void setInteractive(bool interactive);
    void setSelectedSquare(int file, int rank);
    void setLegalMoveSquares(const QVector<QPoint>& squares);
    void setLastMoveSquares(const QPoint& from, const QPoint& to);
    void setCheckSquare(int file, int rank);
    void setBoardStyle(const ChessBoardStyle& style);
    void setFlipped(bool flipped);
    void flipBoard();
    bool isFlipped() const { return flipped_; }
    void setCoordinatesVisible(bool visible);
    [[nodiscard]] const ChessBoardStyle& boardStyle() const { return style_; }

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

signals:
    void squareClicked(int file, int rank);
    void moveRequested(int fromFile, int fromRank, int toFile, int toRank);

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    struct PieceAnimation {
        QChar piece;
        QPoint from;
        QPoint to;
    };

    QString placement_;
    ChessBoardStyle style_;
    bool interactive_ = false;
    bool flipped_ = false;
    bool coordinatesVisible_ = true;
    int selectedFile_ = -1;
    int selectedRank_ = -1;
    QVector<QPoint> legalMoveSquares_;
    QPoint lastMoveFrom_{-1, -1};
    QPoint lastMoveTo_{-1, -1};
    QPoint checkSquare_{-1, -1};
    bool dragging_ = false;
    QPoint dragPosition_;
    int dragStartFile_ = -1;
    int dragStartRank_ = -1;
    QChar draggedPiece_;
    QVector<PieceAnimation> pieceAnimations_;
    QTimer* animationTimer_ = nullptr;
    QElapsedTimer animationClock_;
    int animationDurationMs_ = 180;
};

} // namespace chesslab::ui
