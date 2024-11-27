#include "GitTreeLine.hpp"
#include <QPen>

GitTreeLine::GitTreeLine(QPoint p1, QPoint p2, QGraphicsItem *parent) : QGraphicsPathItem(parent), _p1(p1), _p2(p2) {
    setPen(QPen(Qt::blue, 2, Qt::SolidLine));

    QPainterPath path;
    path.moveTo(p1);

    if(p1.x() < p2.x()){
        path.lineTo(p2.x(), p1.y());
    }
    else{
        path.lineTo(p1.x(), p2.y());
    }
    path.lineTo(p2);
    setPath(path);
}

GitTreeLine::GitTreeLine(int x1, int y1, int x2, int y2, QGraphicsItem *parent) : GitTreeLine({x1, y1}, {x2, y2},
                                                                                              parent) {}
