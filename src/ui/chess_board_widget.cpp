#include "chesslab/ui/chess_board_widget.hpp"
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QAction>
#include <QActionGroup>
#include <QPaintEvent>
#include <QSvgRenderer>
#include <QHash>
#include <QPixmap>
#include <QSizePolicy>
#include <QFont>
#include <algorithm>
namespace chesslab::ui {
namespace {
QPixmap piecePixmap(QChar piece) {
    QString key;
    key += piece.isUpper() ? QLatin1Char('w') : QLatin1Char('b');
    key += piece.toUpper();
    static QHash<QString,QPixmap> cache;
    const auto found=cache.constFind(key);
    if(found!=cache.cend()) return found.value();
    QSvgRenderer renderer(QStringLiteral(":/pieces/cburnett/%1.svg").arg(key));
    if(!renderer.isValid()) return {};
    QPixmap pixmap(256,256); pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap); painter.setRenderHint(QPainter::Antialiasing);
    renderer.render(&painter,QRectF(8,8,240,240));
    cache.insert(key,pixmap); return pixmap;
}
}
ChessBoardWidget::ChessBoardWidget(QWidget* parent):QWidget(parent) {
    setAttribute(Qt::WA_OpaquePaintEvent);
    setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    setMinimumSize(0,0);
    setFocusPolicy(Qt::StrongFocus);
    placement_=QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR");
}
QSize ChessBoardWidget::sizeHint() const { return QSize(640, 640); }

QSize ChessBoardWidget::minimumSizeHint() const { return QSize(320, 320); }

void ChessBoardWidget::setInteractive(bool interactive) {
    interactive_ = interactive;
    setCursor(interactive ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

void ChessBoardWidget::setSelectedSquare(int file, int rank) {
    selectedFile_ = file;
    selectedRank_ = rank;
    update();
}

void ChessBoardWidget::setLegalMoveSquares(const QVector<QPoint>& squares) {
    legalMoveSquares_ = squares;
    update();
}

void ChessBoardWidget::setCheckSquare(int file, int rank) {
    checkSquare_ = QPoint(file, rank);
    update();
}

void ChessBoardWidget::setLastMoveSquares(const QPoint& from, const QPoint& to) {
    lastMoveFrom_ = from;
    lastMoveTo_ = to;
    update();
}

void ChessBoardWidget::setFlipped(bool flipped) { flipped_ = flipped; update(); }
void ChessBoardWidget::flipBoard() { setFlipped(!flipped_); }
void ChessBoardWidget::setCoordinatesVisible(bool visible) { coordinatesVisible_ = visible; update(); }
void ChessBoardWidget::keyPressEvent(QKeyEvent* event) { if (event->key() == Qt::Key_F) { flipBoard(); event->accept(); return; } QWidget::keyPressEvent(event); }

void ChessBoardWidget::mousePressEvent(QMouseEvent* event) {
    setFocus(Qt::MouseFocusReason);
    if (event->button() == Qt::RightButton) {
        QMenu menu(this);
        QAction* flipAction = menu.addAction(QStringLiteral("Flip board"));
        QAction* coordinatesAction = menu.addAction(QStringLiteral("Show coordinates"));
        coordinatesAction->setCheckable(true);
        coordinatesAction->setChecked(coordinatesVisible_);
        QMenu* themeMenu = menu.addMenu(QStringLiteral("Board theme"));
        QActionGroup themeGroup(themeMenu);
        themeGroup.setExclusive(true);
        const auto addTheme = [&](const QString& label, const QColor& light,
                                  const QColor& dark, const QColor& lightText,
                                  const QColor& darkText) {
            QAction* action = themeMenu->addAction(label);
            action->setCheckable(true);
            themeGroup.addAction(action);
            action->setData(QVariant::fromValue(QList<QColor>{light, dark, lightText, darkText}));
            return action;
        };
        QAction* brown = addTheme(QStringLiteral("Classic brown"),
            QColor("#f0d9b5"), QColor("#b58863"), QColor("#795638"), QColor("#f7ead7"));
        QAction* green = addTheme(QStringLiteral("Tournament green"),
            QColor("#eeeed2"), QColor("#769656"), QColor("#526b3d"), QColor("#f5f5e8"));
        QAction* blue = addTheme(QStringLiteral("Ocean blue"),
            QColor("#dee3e8"), QColor("#6b8eaf"), QColor("#49647c"), QColor("#f4f7fb"));
        QAction* slate = addTheme(QStringLiteral("Midnight slate"),
            QColor("#c8ccd2"), QColor("#596575"), QColor("#596575"), QColor("#eef1f5"));
        const QColor lightSquare = style_.lightSquare;
        const QColor darkSquare = style_.darkSquare;
        if (lightSquare == QColor("#eeeed2") && darkSquare == QColor("#769656")) green->setChecked(true);
        else if (lightSquare == QColor("#dee3e8") && darkSquare == QColor("#6b8eaf")) blue->setChecked(true);
        else if (lightSquare == QColor("#c8ccd2") && darkSquare == QColor("#596575")) slate->setChecked(true);
        else brown->setChecked(true);
        QAction* chosen = menu.exec(event->globalPos());
        if (chosen == flipAction) flipBoard();
        else if (chosen == coordinatesAction) setCoordinatesVisible(coordinatesAction->isChecked());
        else if (chosen == brown || chosen == green || chosen == blue || chosen == slate) {
            const auto colors = chosen->data().value<QList<QColor>>();
            if (colors.size() == 4) {
                ChessBoardStyle updated = style_;
                updated.lightSquare = colors[0];
                updated.darkSquare = colors[1];
                updated.lightCoordinate = colors[2];
                updated.darkCoordinate = colors[3];
                setBoardStyle(updated);
            }
        }
        event->accept();
        return;
    }
    if (!interactive_ || event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    const int side = std::min(width(), height());
    const int left = (width() - side) / 2;
    const int top = (height() - side) / 2;
    const QPoint point = event->pos();
    if (point.x() < left || point.y() < top || point.x() >= left + side || point.y() >= top + side) return;
    int file = std::clamp((point.x() - left) * 8 / side, 0, 7);
    int rank = std::clamp((point.y() - top) * 8 / side, 0, 7);
    if (flipped_) { file = 7 - file; rank = 7 - rank; }
    const auto ranks = placement_.split(QLatin1Char('/'));
    int currentFile = 0;
    QChar piece;
    for (const QChar token : ranks.at(rank)) {
        if (token.isDigit()) currentFile += token.digitValue();
        else if (currentFile == file) { piece = token; break; }
        else ++currentFile;
    }
    if (piece.isNull()) {
        emit squareClicked(file, rank);
        return;
    }
    dragging_ = true;
    dragStartFile_ = file;
    dragStartRank_ = rank;
    dragPosition_ = point;
    draggedPiece_ = piece;
    grabMouse();
    update();
}

void ChessBoardWidget::mouseMoveEvent(QMouseEvent* event) {
    if (dragging_) {
        dragPosition_ = event->pos();
        update();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

void ChessBoardWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (!dragging_ || event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    releaseMouse();
    dragging_ = false;
    const int side = std::min(width(), height());
    const int left = (width() - side) / 2;
    const int top = (height() - side) / 2;
    const QPoint point = event->pos();
    const bool inside = point.x() >= left && point.y() >= top
        && point.x() < left + side && point.y() < top + side;
    const int fromFile = dragStartFile_;
    const int fromRank = dragStartRank_;
    int toFile = inside ? std::clamp((point.x() - left) * 8 / side, 0, 7) : -1;
    int toRank = inside ? std::clamp((point.y() - top) * 8 / side, 0, 7) : -1;
    if (inside && flipped_) { toFile = 7 - toFile; toRank = 7 - toRank; }
    draggedPiece_ = QChar();
    update();
    if (inside && (fromFile != toFile || fromRank != toRank))
        emit moveRequested(fromFile, fromRank, toFile, toRank);
    else if (inside)
        emit squareClicked(toFile, toRank);
}

void ChessBoardWidget::setBoardStyle(const ChessBoardStyle& style) {
    style_ = style;
    style_.pieceScale = std::clamp(style_.pieceScale, 0.60, 0.95);
    style_.coordinateFontSize = std::clamp(style_.coordinateFontSize, 7, 16);
    update();
}

void ChessBoardWidget::setFen(const std::string& fen) {
    const auto separator=fen.find(' ');
    const QString placement=QString::fromStdString(fen.substr(0,separator));
    const auto ranks=placement.split(QLatin1Char('/'));
    if(ranks.size()!=8) return;
    for(const auto& rank:ranks) {
        int files=0;
        for(const QChar token:rank) files+=token.isDigit()?token.digitValue():1;
        if(files!=8) return;
    }
    placement_=placement; update();
}
void ChessBoardWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    const int side=std::min(width(),height());
    const int left=(width()-side)/2, top=(height()-side)/2;
    const qreal cell=static_cast<qreal>(side)/8.0;
    painter.fillRect(rect(),style_.background);
    const auto ranks=placement_.split(QLatin1Char('/'));
    if(ranks.size()!=8) return;
    for(int row=0;row<8;++row)
        for(int col=0;col<8;++col) {
            const int displayCol = flipped_ ? 7 - col : col;
            const int displayRow = flipped_ ? 7 - row : row;
            const QRectF square(left+displayCol*cell,top+displayRow*cell,cell,cell);
            painter.fillRect(square,((row+col)%2)==0?style_.lightSquare:style_.darkSquare);
            if ((col == lastMoveFrom_.x() && row == lastMoveFrom_.y())
                || (col == lastMoveTo_.x() && row == lastMoveTo_.y()))
                painter.fillRect(square, QColor(246, 220, 75, 105));
            if (col == checkSquare_.x() && row == checkSquare_.y()) {
                painter.fillRect(square, QColor(220, 45, 45, 155));
                painter.setPen(QPen(QColor(150, 20, 20, 210), std::max<qreal>(2.0, cell * 0.045)));
                painter.setBrush(Qt::NoBrush);
                painter.drawRect(square.adjusted(1, 1, -1, -1));
            }
            if (col == selectedFile_ && row == selectedRank_) painter.fillRect(square, QColor(246, 230, 80, 115));
            for (const QPoint& target : legalMoveSquares_) {
                if (target.x() == col && target.y() == row) {
                    painter.setPen(Qt::NoPen);
                    painter.setBrush(QColor(25, 90, 55, 155));
                    painter.drawEllipse(square.center(), cell * 0.13, cell * 0.13);
                    break;
                }
            }
        }
    for(int row=0;row<8;++row) {
        int col=0;
        for(const QChar token:ranks[row]) {
            if(token.isDigit()) { col+=token.digitValue(); continue; }
            if(col>=8) break;
            if (dragging_ && col == dragStartFile_ && row == dragStartRank_) { ++col; continue; }
            const int displayCol = flipped_ ? 7 - col : col;
            const int displayRow = flipped_ ? 7 - row : row;
            const QRectF square(left+displayCol*cell,top+displayRow*cell,cell,cell);
            const qreal pieceSide=cell*style_.pieceScale;
            const QRectF target(square.center().x()-pieceSide/2,
                                square.center().y()-pieceSide/2,pieceSide,pieceSide);
            const auto pixmap=piecePixmap(token);
            if(!pixmap.isNull()) painter.drawPixmap(target,pixmap,pixmap.rect());
            ++col;
        }
    }
    if (dragging_ && !draggedPiece_.isNull()) {
        const qreal pieceSide = cell * style_.pieceScale;
        const QRectF target(dragPosition_.x() - pieceSide / 2, dragPosition_.y() - pieceSide / 2, pieceSide, pieceSide);
        const auto pixmap = piecePixmap(draggedPiece_);
        if (!pixmap.isNull()) painter.drawPixmap(target, pixmap, pixmap.rect());
    }
    painter.setFont(QFont(QStringLiteral("Segoe UI"),style_.coordinateFontSize,QFont::DemiBold));
    if (coordinatesVisible_) for(int row=0;row<8;++row) {
        const int boardRow = flipped_ ? 7 - row : row;
        const bool light=((boardRow+0)%2)==0;
        painter.setPen(light?style_.lightCoordinate:style_.darkCoordinate);
        const QRectF square(left,top+row*cell,cell,cell);
        painter.drawText(square.adjusted(4,2,-2,-2),Qt::AlignLeft|Qt::AlignTop,QString::number(8-boardRow));
    }
    if (coordinatesVisible_) for(int col=0;col<8;++col) {
        const int boardCol = flipped_ ? 7 - col : col;
        const bool light=((7+boardCol)%2)==0;
        painter.setPen(light ? style_.lightCoordinate : style_.darkCoordinate);
        const QRectF square(left+col*cell,top+7*cell,cell,cell);
        painter.drawText(square.adjusted(2,2,-4,-3),Qt::AlignRight|Qt::AlignBottom,
                         QString(QChar('a'+boardCol)));
    }
    painter.setPen(QPen(style_.border,1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(left+0.5,top+0.5,side-1.0,side-1.0));
}
}
