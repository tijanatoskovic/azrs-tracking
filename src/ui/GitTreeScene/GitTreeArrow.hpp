#ifndef GITTREEARROW_HPP
#define GITTREEARROW_HPP

#include <QGraphicsPolygonItem>
#include <QMenu>
#include <QString>

#include "git/Branch/Branch.hpp"

class GitTreeArrow : public QObject, public QGraphicsPolygonItem {
    Q_OBJECT

   public:
    GitTreeArrow(git::Branch *branch, int x, int y, QGraphicsItem *parent = nullptr);
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;
    git::Branch *getBranch() const;
    void setArrowColor();
    void contextMenuDragAndDrop(const GitTreeArrow *otherArrow, const QPointF &pos);
    bool checkCollision(const GitTreeArrow *otherArrow) const;
    void restorePosition();
    int getArrowWidth() const;

   private slots:
    void checkout() const;
    void merge() const;
    void rebase() const;
    void cancel() const;

   private:
    QString _text;
    git::Branch *_branch;
    int _x = 0, _y = 0;
    QPointF _initialPos;
    void storeInitialPosition();
    void mousePressEvent(QGraphicsSceneMouseEvent *event);
    QPainterPath shape() const;
    void updateArrowShape();
    const GitTreeArrow* _targetArrow = nullptr;
};

#endif  // GITTREEARROW_HPP
