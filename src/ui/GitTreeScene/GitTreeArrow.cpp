#include "GitTreeArrow.hpp"

#include <QBrush>
#include <QFontMetrics>
#include <QGraphicsTextItem>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <cmath>

namespace {
    constexpr int factor = 3;
}

// GitTreeArrow::GitTreeArrow(git::Branch *branch, const QString &branchName, const int x, const int
// y, QGraphicsItem *parent)
//     : QGraphicsPolygonItem(
//           QPolygonF{QPointF(x + 5 * factor, y), QPointF(x + 8 * factor, y + 2 * factor),
//                     QPointF(x + 16 * factor, y + 2 * factor),
//                     QPointF(x + 16 * factor, y - 2 * factor),
//                     QPointF(x + 8 * factor, y - 2 * factor)},
//           parent),
//       _branch(branch),
//       _x(x),
//       _y(y) {
//     setBrush(Qt::red);
// }

void GitTreeArrow::updateArrowShape() {
    QFont font("Arial", 12);
    QFontMetrics fm(font);
    int textWidth  = fm.horizontalAdvance(_text);
    int textHeight = fm.height();

    int arrowWidth  = std::max(16 * factor, textWidth + 10 * factor);
    int arrowHeight = std::max(4 * factor, textHeight + 2 * factor);
    int rectWidth   = std::max(16 * factor, textWidth + 10 * factor) -
                    3 * factor;  // sirina pravougaonog dela strelice (3 je visina spica)

    setPolygon(QPolygonF{QPointF(_x + 5 * factor, _y),
                         QPointF(_x + 8 * factor, _y + arrowHeight / 2),
                         QPointF(_x + arrowWidth, _y + arrowHeight / 2),
                         QPointF(_x + arrowWidth, _y - arrowHeight / 2),
                         QPointF(_x + 8 * factor, _y - arrowHeight / 2)});

    // vertikalno i horizontalno centriranje teksta
    if (auto *textItem = dynamic_cast<QGraphicsTextItem *>(childItems().first())) {
        textItem->setPlainText(_text);
        textItem->setFont(font);

        QRectF textRect = textItem->boundingRect();

        // int textX = _x + (arrowWidth - textRect.width()) / 2 ;
        int textX = _x + 5 * factor + (rectWidth - textRect.width()) / 2;
        int textY = _y - textRect.height() / 2;

        textItem->setPos(textX, textY);
    }
}

GitTreeArrow::GitTreeArrow(git::Branch *branch, const int x, const int y, QGraphicsItem *parent)
    : QGraphicsPolygonItem(parent),
      _branch(branch),
      _text(QString::fromStdString(branch->getBranchName())),
      _x(x),
      _y(y) {
    setBrush(Qt::red);

    new QGraphicsTextItem(_text, this);

    updateArrowShape();
}

void GitTreeArrow::setText(const QString &text) {
    _text = text;
    updateArrowShape();
}
