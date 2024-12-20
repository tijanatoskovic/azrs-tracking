#ifndef GITTREESCENE_HPP
#define GITTREESCENE_HPP

#include <QGraphicsScene>
#include <set>

#include "GitTreeArrow.hpp"
#include "GitTreeLine.hpp"
#include "GitTreeNode.hpp"
#include "git/Repository/Repository.hpp"

class GitTreeNode;
class GitTreeScene : public QGraphicsScene {
   public:
    explicit GitTreeScene(const git::Repository *repo, QObject *parent = nullptr);
    void updateHead(GitTreeNode *node);
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event);
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;

   private:
    void addLines(const git::Commit *commit);
    int nextX(const git::Commit *parent, bool fstChild);

    const git::Repository *_repo;
    std::vector<std::unique_ptr<GitTreeNode>> _nodes;
    std::vector<std::unique_ptr<GitTreeLine>> _lines;
    std::vector<std::unique_ptr<GitTreeArrow>> _labels;
    GitTreeNode *_head          = nullptr;
    GitTreeArrow *_activeBranch = nullptr;

    git::Commit::set _queue;
    std::map<std::string, int> _nodeX;
    std::map<std::string, int> _nodeY;
    std::set<int> _returnedX;
    int _nodeNum = 0;
};

#endif  // GITTREESCENE_HPP
