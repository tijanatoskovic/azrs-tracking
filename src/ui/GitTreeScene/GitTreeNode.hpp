#ifndef GITTREENODE_HPP
#define GITTREENODE_HPP

#include <git/Commit/Commit.hpp>
#include <QGraphicsItem>
#include <QGraphicsEllipseItem>

class GitTreeNode : public QGraphicsEllipseItem {
   public:
    GitTreeNode(std::shared_ptr<git::Commit> commit, int x, int y, QGraphicsItem *parent = nullptr);
    GitTreeNode(GitTreeNode &other);
    GitTreeNode(GitTreeNode &&other);

    ~GitTreeNode() override = default;

    GitTreeNode &operator=(GitTreeNode &other) = default;
    GitTreeNode &operator=(GitTreeNode &&other) = default;

    std::shared_ptr<git::Commit> getCommit() const;
    int getX() const;
    int getY() const;

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

   private:
    std::shared_ptr<git::Commit> _commit;
    int _x = 0, _y = 0;
};

#endif  // GITTREENODE_HPP
