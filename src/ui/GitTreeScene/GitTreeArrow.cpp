#include "GitTreeArrow.hpp"

#include <QBrush>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <cmath>

namespace {
    constexpr int factor = 3;
}

GitTreeArrow::GitTreeArrow(git::Branch *branch, const int x, const int y, QGraphicsItem *parent)
    : QGraphicsPolygonItem(
          QPolygonF{QPointF(x + 5 * factor, y), QPointF(x + 8 * factor, y + 2 * factor),
                    QPointF(x + 16 * factor, y + 2 * factor),
                    QPointF(x + 16 * factor, y - 2 * factor),
                    QPointF(x + 8 * factor, y - 2 * factor)},
          parent),
      _branch(branch),
      _x(x),
      _y(y) {
    setBrush(Qt::red);
}
