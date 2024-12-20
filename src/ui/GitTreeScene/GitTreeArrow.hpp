#ifndef GITTREEARROW_HPP
#define GITTREEARROW_HPP

#include <QGraphicsPolygonItem>
#include <QMenu>
#include <QString>

#include "git/Branch/Branch.hpp"

class GitTreeArrow : public QObject, public QGraphicsPolygonItem {
    Q_OBJECT
    // U GitTreeArrow.hpp
    enum { Type = UserType + 1 };
    int type() const override { return Type; }

   public:
    GitTreeArrow(git::Branch *branch, int x, int y, QGraphicsItem *parent = nullptr);
    void updateArrowShape();
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;
    git::Branch *getBranch() const;
    void setArrowColor();
    void contextMenuDragAndDrop(const GitTreeArrow* otherArrow, const QPointF& pos);
    QPainterPath shape() const ;
    bool checkCollision(const GitTreeArrow* otherArrow) const;

   private slots:
    void checkout() const;
    void merge() const;
    void rebase() const;
    void cancel() const;

   private:
    QString _text;
    git::Branch *_branch;
    int _x = 0, _y = 0;
};

#endif  // GITTREEARROW_HPP
