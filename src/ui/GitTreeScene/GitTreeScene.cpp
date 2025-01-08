#include "GitTreeScene.hpp"

#include <QGraphicsSceneContextMenuEvent>
#include <QPainter>
#include <iostream>
#include <ranges>
#include <set>

namespace {
    constexpr int offsetX = 20;
    constexpr int offsetY = 20;
    constexpr int margin  = 20;
}  // namespace

GitTreeScene::GitTreeScene(git::Repository *repo, QObject *parent)
: QGraphicsScene(parent), _repo(repo), _colors({QColor("darkOrange"), QColor("darkMagenta"),
                  QColor("darkGreen"), QColor("magenta"),
                  QColor("darkBlue"), QColor("yellow"),
                  QColor("blue")}){
    draw();
}

void GitTreeScene::reset() {
    _queue.clear();
    _nodes.clear();
    _nodeX.clear();
    _nodeY.clear();
    _lines.clear();
    _labels.clear();

    _queue.clear();
    _returnedX.clear();

    _head         = nullptr;
    _activeBranch = nullptr;

    _nodeNum = 0;
}

void GitTreeScene::draw() {
    auto *initCommit = _repo->getInitialCommit();
    if (!initCommit) {
        return;
    }
    _queue.insert(initCommit);
    _nodeX[initCommit->getHash()] = 0;
    _nodeY[initCommit->getHash()] = 0;

    auto calcx = [](int x) { return (x * offsetX) + margin; };
    auto calcy = [](int y) { return (y * offsetY) + margin; };

    int countY = 0;
    while (not _queue.empty()) {
        auto currIterator = _queue.begin();
        _queue.erase(currIterator);

        auto *currNode = *currIterator;
        auto currHash  = currNode->getHash();

        _nodeY[currHash] = countY++;

        addLines(currNode);

        bool fstChild = true;
        auto children = currNode->getChildren();

        if (children.empty()) {
            _returnedX.insert(_nodeX[currHash]);
        }

        for (auto child : std::ranges::reverse_view(children)) {
            auto childHash   = child->getHash();
            const int childX = nextX(currNode, fstChild);

            if (!_nodeX.contains(childHash)) {
                _nodeX[childHash] = childX;
                _queue.insert(child);
            } else {
                if (childX != _nodeX[childHash]) {
                    _returnedX.insert(std::max(childX, _nodeX[childHash]));
                }

                _nodeX[childHash] = std::min(childX, _nodeX[childHash]);
            }
            fstChild = false;
        }

        _nodes.push_back(std::make_unique<GitTreeNode>(currNode, calcx(_nodeX[currHash]),
                                                       calcy(_nodeY[currHash]), _colors[_nodeX[currHash] % _colors.size()], this));
    }

    for (const auto &line : _lines) {
        addItem(line.get());
    }

    std::map<std::pair<int, int>, std::vector<git::Branch *>> groups;

    for (const auto &branch : _repo->getBranches()) {
        auto hash = branch->getLastCommit()->getHash();
        groups[{_nodeX[hash], _nodeY[hash]}].push_back(branch.get());
    }

    for (const auto &[pos, branches] : groups) {
        int baseX  = calcx(pos.first);
        int baseY  = calcy(pos.second);
        int offset = 0;

        for (auto *branch : branches) {
            auto label = std::make_unique<GitTreeArrow>(branch, baseX + offset, baseY);
            offset += label->getArrowWidth();
            _labels.push_back(std::move(label));
        }
    }

    const git::Branch *activeBranch = _repo->findCurrentBranch();
    for (const auto &label : _labels) {
        git::Branch *tmp = label->getBranch();
        if (activeBranch != nullptr && (activeBranch == tmp)) {
            _activeBranch = label.get();
        }
        addItem(label.get());
    }
    if (_activeBranch != nullptr) {
        _activeBranch->setArrowColor();
    }

    const git::Commit *head = _repo->findCurrentHead();
    for (const auto &node : _nodes) {
        const git::Commit *tmp = node->getCommit();
        if (head != nullptr && head->getHash() == tmp->getHash()) {
            _head = node.get();
        }

        addItem(node.get());
    }
    if (_activeBranch == nullptr) {
        _head->setHeadColor();
    }
}

void GitTreeScene::redraw() {
    reset();
    draw();
}

void GitTreeScene::addLines(const git::Commit *commit) {
    auto calcx = [](int x) { return (x * offsetX) + margin; };
    auto calcy = [](int y) { return (y * offsetY) + margin; };

    for (const auto *parent : commit->getParents()) {
        auto parentHash = parent->getHash();
        _lines.push_back(std::make_unique<GitTreeLine>(
            calcx(_nodeX[parentHash]), calcy(_nodeY[parentHash]), calcx(_nodeX[commit->getHash()]),
            calcy(_nodeY[commit->getHash()]),  _nodeX[parentHash] > _nodeX[commit->getHash()] ? _colors[_nodeX[parentHash] % _colors.size()]
            : _colors[_nodeX[commit->getHash()] % _colors.size()]));
    }
}

int GitTreeScene::nextX(const git::Commit *parent, const bool fstChild) {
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

void GitTreeScene::updateHead(GitTreeNode *node) {
    _head->resetHeadColor();
    _head = node;
    _head->setHeadColor();
}

void GitTreeScene::mouseReleaseEvent(QGraphicsSceneMouseEvent *event) {
    QGraphicsItem *item = itemAt(event->scenePos(), QTransform());

    if (item) {
        if (auto *textItem = dynamic_cast<QGraphicsTextItem *>(item)) {
            item = textItem->parentItem();
        }

        if (auto *arrow = dynamic_cast<GitTreeArrow *>(item)) {
            bool hasCollision = false;
            for (const auto &otherLabel : _labels) {
                auto *otherArrow = otherLabel.get();
                if (arrow != otherArrow) {
                    if (arrow->checkCollision(otherArrow)) {
                        arrow->contextMenuDragAndDrop(otherArrow, event->scenePos());
                        hasCollision = true;
                        break;
                    }
                }
            }
            if (!hasCollision) {
                arrow->restorePosition();
            }
        }
    }

    QGraphicsScene::mouseReleaseEvent(event);
}
