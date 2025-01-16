#include "GitTreeScene.hpp"

#include <QGraphicsSceneContextMenuEvent>
#include <ranges>

#include "GitTreeLabel.hpp"
#include "ui/palette.hpp"

namespace {
    constexpr int offsetX = 25;
    constexpr int offsetY = 30;
    constexpr int margin  = 20;
}  // namespace

GitTreeScene::GitTreeScene(git::Repository *repo, QObject *parent)
    : QGraphicsScene(parent), _repo(repo) {}

void GitTreeScene::reset() {
    _nodes.clear();
    _lines.clear();
    _labels.clear();
}

void GitTreeScene::draw() {
    reset();

    auto *initCommit = _repo->getInitialCommit();
    if (!initCommit) {
        return;
    }

    const git::Branch *activeBranch = _repo->findCurrentBranch();
    const git::Commit *head         = _repo->findCurrentHead();

    git::Commit::set queue;
    queue.insert(initCommit);

    std::map<std::string, QPoint> position;

    int maxWidth = 0;
    std::set<int> returnedX;
    std::map<std::string, int> childX;
    std::map<std::string, std::set<int>> borrowedXs;
    std::map<int, int> labelPosition;

    const auto nextX = [&childX, &maxWidth, &returnedX](const git::Commit *parent,
                                                        const bool fstChild) {
        if (fstChild) {
            return childX[parent->getHash()];
        }

        if (returnedX.empty()) {
            return ++maxWidth;
        }

        const auto currXIterator = returnedX.begin();
        returnedX.erase(currXIterator);
        return *currXIterator;
    };

    childX[initCommit->getHash()] = 0;
    borrowedXs[initCommit->getHash()].insert(0);
    int nodeCount = 0;
    while (not queue.empty()) {
        auto currIterator = queue.begin();
        queue.erase(currIterator);

        auto *currNode = *currIterator;
        auto currHash  = currNode->getHash();

        position[currHash] = QPoint(childX[currHash], nodeCount++);

        if (+borrowedXs[currHash].size() > 1) {
            for (auto it = ++borrowedXs[currHash].begin(); it != borrowedXs[currHash].end(); ++it) {
                returnedX.insert(*it);
            }
        }

        for (const auto *parent : currNode->getParents()) {
            const auto start = position[parent->getHash()];
            const auto end   = position[currHash];
            const auto maxX  = std::max(start.x(), end.x());

            for (int i = start.y(); i <= end.y(); ++i) {
                labelPosition[i] = std::max(labelPosition[i], maxX);
            }

            _lines.push_back(std::make_unique<GitTreeLine>(toSceneCoords(start), toSceneCoords(end),
                                                           color(maxX)));
        }

        bool fstChild = true;
        auto children = currNode->getChildren();

        if (children.empty()) {
            returnedX.insert(childX[currHash]);
        }

        for (auto child : std::ranges::reverse_view(children)) {
            auto childHash = child->getHash();

            if (!childX.contains(childHash)) {
                queue.insert(child);
            }

            const int currentX = nextX(currNode, fstChild);
            borrowedXs[childHash].insert(currentX);
            childX[childHash] = *borrowedXs[childHash].begin();
            fstChild          = false;
        }

        _nodes.push_back(std::make_unique<GitTreeNode>(
            currNode, toSceneCoords(position[currHash]), color(position[currHash].x()),
            activeBranch == nullptr && head != nullptr && head->getHash() == currHash));
    }

    for (const auto &line : _lines) {
        addItem(line.get());
    }

    int i = 0;
    for (const auto &node : _nodes) {
        addItem(node.get());

        const auto commit = node->getCommit();

        _labels.push_back(
            std::make_unique<GitTreeLabel>(commit, toSceneCoords({labelPosition[i], i}),
                                           color(position[node->getCommit()->getHash()].x())));

        addItem(_labels.back().get());

        ++i;
    }

    for (const auto &branch : _repo->getBranches()) {
        _labels[position[branch->getLastCommit()->getHash()].y()]->addBranch(
            branch.get(), activeBranch != nullptr && (activeBranch == branch.get()));
    }
}

QColor GitTreeScene::color(const int x) {
    return ActivePalette::get()->colors()[x % ActivePalette::get()->colors().size()];
}

QPoint GitTreeScene::toSceneCoords(const QPoint &coords) {
    return {(coords.x() * offsetX) + margin, (coords.y() * offsetY) + margin};
}
