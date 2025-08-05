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
    struct Node {
        git::Commit *commit;
        QPoint position;
        std::vector<int> parents;
    };

    git::Repository *_repo;
    int _nodeCount;
    std::vector<std::unique_ptr<GitTreeNode>> _nodes;
    std::vector<std::unique_ptr<GitTreeLine>> _lines;
    std::vector<std::unique_ptr<GitTreeLabel>> _labels;

    std::vector<Node> calculatePositions() const;
    QPoint toSceneCoords(const QPoint &coords) const;
    void reset();

    static QColor color(int x);
};

#endif  // GITTREESCENE_HPP
