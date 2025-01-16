#include "GitTreeLine.hpp"

#include <QPen>

namespace {
    constexpr auto r = 10;
}

GitTreeLine::GitTreeLine(const QPoint p1, const QPoint p2, const QColor color,
                         QGraphicsItem *parent)
    : QGraphicsPathItem(parent), _p1(p1), _p2(p2) {
    setPen({color, 2, Qt::SolidLine});

    QPainterPath path;
    path.moveTo(p1);

    if (p1.x() < p2.x()) {
        path.lineTo(p2.x() - r, p1.y());
        path.arcTo(p2.x() - 2 * r, p1.y(), 2 * r, 2 * r, 90, -90);
    } else if (p1.x() > p2.x()) {
        path.lineTo(p1.x(), p2.y() - r);
        path.arcTo(p1.x() - 2 * r, p2.y() - 2 * r, 2 * r, 2 * r, 0, -90);
    }

    path.lineTo(p2);
    setPath(path);
}

GitTreeLine::GitTreeLine(int x1, int y1, int x2, int y2, const QColor color, QGraphicsItem *parent)
    : GitTreeLine({x1, y1}, {x2, y2}, color, parent) {}
