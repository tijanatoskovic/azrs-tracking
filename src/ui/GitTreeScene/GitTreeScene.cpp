#include "GitTreeScene.hpp"

#include <QPainter>
#include <iostream>
#include <set>

namespace {
    constexpr int offsetX = 20;
    constexpr int offsetY = 20;
    constexpr int margin = 10;
}  // namespace

GitTreeScene::GitTreeScene(const git::Repository &repo, QObject *parent) : QGraphicsScene(parent), _repo(repo) {


    auto initCommit = _repo.getInitialCommit();
    _queue.insert(initCommit);
    _nodeX[initCommit->getHash()] = 0;
    _nodeY[initCommit->getHash()] = 0;

    auto calcx = [](int x) { return (x * offsetX) + margin; };
    auto calcy = [](int y) { return (y * offsetY) + margin - 300; };

    int countY = 0;
    while (not _queue.empty()) {
        auto currIterator = _queue.begin();
        _queue.erase(currIterator);

        auto currNode = *currIterator;
        auto currHash = currNode->getHash();

        _nodeY[currHash] = countY++;

        addLines(currNode);

        bool fstChild = true;
        for (auto weakChild: currNode->getChildren()) {
            auto child = weakChild.lock();
            if (not child) {
                throw std::runtime_error("greskicaa dete rip");
            }

            auto childHash = child->getHash();
            int childX = nextX(currNode, fstChild);

            //critical!
            if (_nodeX.find(childHash) == _nodeX.end()) {
                _nodeX[childHash] = childX;
                _queue.insert(child);
            } else {
                _nodeX[childHash] = std::min(childX, _nodeX[childHash]);
                _returnedX.insert(std::max(childX, _nodeX[childHash]));
                _returnedX.insert(_nodeX[currHash]);
            }
            //end critical
            fstChild = false;
        }

        _nodes.push_back(std::make_shared<GitTreeNode>(currNode, calcx(_nodeX[currHash]), calcy(_nodeY[currHash])));
    }

    for (const auto &line: _lines) {
        addItem(line.get());
    }

    for (const auto &node: _nodes) {
        addItem(node.get());
    }
}

void GitTreeScene::addLines(std::shared_ptr<git::Commit> commit) {
    auto calcx = [](int x) { return (x * offsetX) + margin; };
    auto calcy = [](int y) { return (y * offsetY) + margin - 300; };

    for (auto weakParent: commit->getParents()) {
        auto parent = weakParent.lock();
        if (not parent) {
            throw std::runtime_error("greskicaa roditelj rip");
        }

        auto parentHash = parent->getHash();
        _lines.push_back(std::make_shared<GitTreeLine>(calcx(_nodeX[parentHash]), calcy(_nodeY[parentHash]),
                                                       calcx(_nodeX[commit->getHash()]),
                                                       calcy(_nodeY[commit->getHash()])));
    }

}

int GitTreeScene::nextX(std::shared_ptr<git::Commit> parent, bool fstChild) {
    if (fstChild) {
        return _nodeX[parent->getHash()];
    }

    if (_returnedX.empty()) {
        return ++_nodeNum;
    }

    auto currXIterator = _returnedX.begin();
    _returnedX.erase(currXIterator);
    return *currXIterator;
}
