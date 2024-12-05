#ifndef GITTREENODE_HPP
#define GITTREENODE_HPP

#include <QGraphicsEllipseItem>
#include <git/Commit/Commit.hpp>
#include <QMenu>
#include <QObject>


class GitTreeNode : public QGraphicsEllipseItem {
   public:
    GitTreeNode(git::Commit *commit, int x, int y, QGraphicsItem *parent = nullptr);
    GitTreeNode(const GitTreeNode &other);
    GitTreeNode(GitTreeNode &&other) noexcept;

    ~GitTreeNode() override = default;

    GitTreeNode &operator=(GitTreeNode &other)  = delete;
    GitTreeNode &operator=(GitTreeNode &&other) = delete;

    git::Commit *getCommit() const;
    int getX() const;
    int getY() const;

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    void hoverEnterEvent(QGraphicsSceneHoverEvent *event);
    void hoverLeaveEvent(QGraphicsSceneHoverEvent *event);
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;

    private slots:
        void setHead();
        void revert();


   private:
    git::Commit *_commit;
    int _x = 0, _y = 0;
};

#endif  // GITTREENODE_HPP
