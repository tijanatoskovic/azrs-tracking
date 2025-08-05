#ifndef GITTREELABEL_HPP
#define GITTREELABEL_HPP

#include "GitTreeBranch.hpp"
#include "git/Commit/Commit.hpp"

class GitTreeLabel : public QGraphicsItem {
   public:
    GitTreeLabel(git::Commit *commit, int x, int y, QColor color, QGraphicsItem *parent = nullptr);
    GitTreeLabel(git::Commit *commit, QPoint position, QColor color,
                 QGraphicsItem *parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    const std::vector<std::unique_ptr<GitTreeBranch>> &getBranches() const;
    void addBranch(git::Branch *branch, bool active = false);

   private:
    git::Commit *_commit;
    QColor _color;
    QPoint _position;
    int _maxX;
    std::unique_ptr<QGraphicsRectItem> _colorIndicator;
    std::vector<std::unique_ptr<GitTreeBranch>> _branches;
    std::unique_ptr<QGraphicsTextItem> _commitMessage;
};

#endif  // GITTREELABEL_HPP
