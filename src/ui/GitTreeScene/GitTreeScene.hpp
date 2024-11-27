#ifndef GITTREESCENE_HPP
#define GITTREESCENE_HPP

#include <QGraphicsScene>
#include <set>

#include "git/Repository/Repository.hpp"
#include "GitTreeNode.hpp"
#include "GitTreeLine.hpp"

class GitTreeScene : public QGraphicsScene {
public:
    GitTreeScene(const git::Repository &repo, QObject *parent = nullptr);

private:
    void addLines(std::shared_ptr<git::Commit> commit);
    int nextX(std::shared_ptr<git::Commit> parent, bool fstChild);

    const git::Repository &_repo;
    std::vector<std::shared_ptr<GitTreeNode>> _nodes;
    std::vector<std::shared_ptr<GitTreeLine>> _lines;

    std::set<std::shared_ptr<git::Commit>, decltype([](const std::shared_ptr<git::Commit> &a,
                                                       const std::shared_ptr<git::Commit> &b) {
        return *a < *b;
    })> _queue;
    std::map<std::string, int> _nodeX;
    std::map<std::string, int> _nodeY;
    std::set<int> _returnedX;
    int _nodeNum = 0;
};

#endif  // GITTREESCENE_HPP
