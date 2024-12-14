#ifndef GITTREENODE_HPP
#define GITTREENODE_HPP

#include <git/Commit/Commit.hpp>

#include "GitTreeScene.hpp"

class GitTreeScene;
class GitTreeNode : public QObject, public QGraphicsEllipseItem {
    Q_OBJECT

   public:
    GitTreeNode(git::Commit *commit, int x, int y, GitTreeScene *scene,
                QGraphicsItem *parent = nullptr);
    GitTreeNode(const GitTreeNode &other);
    GitTreeNode(GitTreeNode &&other) noexcept;

    ~GitTreeNode() override = default;

    GitTreeNode &operator=(GitTreeNode &other)  = delete;
    GitTreeNode &operator=(GitTreeNode &&other) = delete;

    git::Commit *getCommit() const;
    int getX() const;
    int getY() const;

    void hoverEnterEvent(QGraphicsSceneHoverEvent *event);
    void hoverLeaveEvent(QGraphicsSceneHoverEvent *event);
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;
    void setHeadColor();
    void resetHeadColor();

   private slots:
    void setHeadCallback();
    void revert();

   private:
    git::Commit *_commit;
    GitTreeScene *_scene;
    int _x = 0, _y = 0;
};

#endif  // GITTREENODE_HPP
