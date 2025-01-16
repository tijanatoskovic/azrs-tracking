#ifndef GITTREEBRANCH_HPP
#define GITTREEBRANCH_HPP

#include <QGraphicsPolygonItem>

#include "git/Branch/Branch.hpp"

class GitTreeBranch : public QObject, public QGraphicsPathItem {
    Q_OBJECT

   public:
    GitTreeBranch(git::Branch *branch, int x, int y, bool active = false,
                  QGraphicsItem *parent = nullptr);
    GitTreeBranch(git::Branch *branch, QPoint position, bool active = false,
                  QGraphicsItem *parent = nullptr);

   protected:
    void dropEvent(QGraphicsSceneDragDropEvent *event) override;
    void dragEnterEvent(QGraphicsSceneDragDropEvent *event) override;
    void dragLeaveEvent(QGraphicsSceneDragDropEvent *event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;

   public:
    git::Branch *getBranch() const;

   private slots:
    void checkout() const;
    void merge(const GitTreeBranch *other) const;
    void rebase(const GitTreeBranch *other) const;

   private:
    bool _active;
    QString _text;
    QGraphicsTextItem *_textLabel;
    git::Branch *_branch;
    QPoint _position;

    void droppedBranch(const GitTreeBranch *other);
    QPixmap pixmap();
};

#endif  // GITTREEBRANCH_HPP
