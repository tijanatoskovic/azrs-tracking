#ifndef GITTREEARROW_HPP
#define GITTREEARROW_HPP

#include <QGraphicsItem>
#include <QGraphicsPolygonItem>

#include "git/Branch/Branch.hpp"

class GitTreeArrow : public QGraphicsPolygonItem {
   public:
    GitTreeArrow(git::Branch *branch, const int x, const int y, QGraphicsItem *parent = nullptr);

   private:
    git::Branch *_branch;
    int _x = 0, _y = 0;
};

#endif  // GITTREEARROW_HPP
