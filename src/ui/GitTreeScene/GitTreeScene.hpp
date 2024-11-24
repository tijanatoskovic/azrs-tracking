#ifndef GITTREESCENE_HPP
#define GITTREESCENE_HPP

#include <QGraphicsScene>

#include "git/Repository/Repository.hpp"
#include "GitTreeNode.hpp"

class GitTreeScene : public QGraphicsScene {
   public:
    GitTreeScene(const git::Repository &repo, QObject *parent = nullptr);

   private:
    const git::Repository &_repo;
    std::vector<std::shared_ptr<GitTreeNode>> _nodes;
    std::vector<std::shared_ptr<QGraphicsLineItem>> _lines;
};

#endif  // GITTREESCENE_HPP
