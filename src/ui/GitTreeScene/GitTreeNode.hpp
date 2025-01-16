#ifndef GITTREENODE_HPP
#define GITTREENODE_HPP

#include <qgraphicsitem.h>

#include <git/Commit/Commit.hpp>

class GitTreeNode : public QObject, public QGraphicsEllipseItem {
    Q_OBJECT

   public:
    GitTreeNode(git::Commit *commit, float x, float y, QColor color, bool head = false,
                QGraphicsItem *parent = nullptr);
    GitTreeNode(git::Commit *commit, QPoint position, QColor color, bool head = false,
                QGraphicsItem *parent = nullptr);

    git::Commit *getCommit() const;
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;

   private slots:
    void checkout() const;
    void revert() const;
    void amendCommit() const;

   private:
    git::Commit *_commit;
    float _x = 0, _y = 0;
};

#endif  // GITTREENODE_HPP
