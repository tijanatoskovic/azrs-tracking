#ifndef GITTREEARROW_HPP
#define GITTREEARROW_HPP

#include <QGraphicsItem>
#include <QGraphicsPolygonItem>
#include <QString>

#include "git/Branch/Branch.hpp"

class GitTreeArrow : public QGraphicsPolygonItem {
   public:
    GitTreeArrow(git::Branch *branch, const int x, const int y, QGraphicsItem *parent = nullptr);
    void setText(const QString &text);
    void updateArrowShape();

   private:
    QString _text;
    git::Branch *_branch;
    int _x = 0, _y = 0;
};

#endif  // GITTREEARROW_HPP
