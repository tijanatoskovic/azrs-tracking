#ifndef GITTREESCENE_HPP
#define GITTREESCENE_HPP

#include <QGraphicsScene>

#include "GitTreeLabel.hpp"
#include "GitTreeLine.hpp"
#include "GitTreeNode.hpp"

class GitTreeScene : public QGraphicsScene {
   public:
    explicit GitTreeScene(git::Repository *repo, QObject *parent = nullptr);
    void draw();

   private:
    void reset();

    static QColor color(int x);
    static QPoint toSceneCoords(const QPoint &coords);

    git::Repository *_repo;
    std::vector<std::unique_ptr<GitTreeNode>> _nodes;
    std::vector<std::unique_ptr<GitTreeLine>> _lines;
    std::vector<std::unique_ptr<GitTreeLabel>> _labels;
};

#endif  // GITTREESCENE_HPP
