#ifndef GITTREELINE_HPP
#define GITTREELINE_HPP

#include <QGraphicsItem>

class GitTreeLine : public QGraphicsPathItem {
   public:
    GitTreeLine(QPoint p1, QPoint p2, QColor color, QGraphicsItem *parent = nullptr);
    GitTreeLine(int x1, int y1, int x2, int y2, QColor color, QGraphicsItem *parent = nullptr);

   private:
    QPoint _p1;
    QPoint _p2;
};

#endif  // GITTREELINE_HPP
