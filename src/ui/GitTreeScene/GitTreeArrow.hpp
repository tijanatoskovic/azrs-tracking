#ifndef GITTREEARROW_HPP
#define GITTREEARROW_HPP

#include <QGraphicsItem>
#include <QGraphicsPolygonItem>
#include <QMenu>
#include <QString>

#include "git/Branch/Branch.hpp"

class GitTreeArrow : public QObject, public QGraphicsPolygonItem {
    Q_OBJECT

   public:
    GitTreeArrow(git::Branch *branch, const int x, const int y, QGraphicsItem *parent = nullptr);
    void updateArrowShape();
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;
    git::Branch *getBranch() const;
    void setArrowColor();

   private slots:
    void checkout();

   private:
    QString _text;
    git::Branch *_branch;
    int _x = 0, _y = 0;
};

#endif  // GITTREEARROW_HPP
