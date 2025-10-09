#include "GitTreeScene.hpp"

#include <ranges>

#include "GitTreeLabel.hpp"
#include "ui/palette.hpp"

namespace {
    constexpr int offsetX = 25;
    constexpr int offsetY = 30;
    constexpr int margin  = 20;
}  // namespace

GitTreeScene::GitTreeScene(git::Repository *repo, QObject *parent)
    : QGraphicsScene(parent), _repo(repo), _nodeCount(0) {}

void GitTreeScene::reset() {
    _nodes.clear();
    _lines.clear();
    _labels.clear();
}

std::vector<GitTreeScene::Node> GitTreeScene::calculatePositions() const {
    auto *initCommit = _repo->getInitialCommit();
    if (initCommit == nullptr) {
        return {};
    }

    git::Commit::set queue;
    queue.insert(initCommit);

    std::map<std::string, QPoint> position;

    int maxWidth = 0;
    std::set<int> returnedX;
    std::map<std::string, int> childX;
    std::map<std::string, std::set<int>> borrowedXs;
    std::map<int, int> labelPosition;

    std::vector<Node> nodes;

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

        std::vector<int> parents;
        parents.reserve(parents.size());
        std::transform(currNode->getParents().begin(), currNode->getParents().end(),
                       std::back_inserter(parents),
                       [&position](const auto& parent) {
                           return position[parent->getHash()].y();
                       });

        nodes.push_back({.commit = currNode, .position = position[currHash], .parents = parents});
    }

    return nodes;
}

void GitTreeScene::draw() {
    reset();

    const git::Branch *activeBranch = _repo->findCurrentBranch();
    const git::Commit *head         = _repo->findCurrentHead();

    const auto nodes = calculatePositions();
    _nodeCount       = nodes.size();

    std::map<int, int> labelPosition;
    std::map<std::string, std::vector<git::Branch *>> pointedByBranch;

    for (const auto &branch : _repo->getBranches()) {
        pointedByBranch[branch->getLastCommit()->getHash()].push_back(branch.get());
    }

    for (const auto &[_, position, parents] : nodes) {
        for (const auto parent : parents) {
            const auto parentPosition = nodes[parent].position;
            const auto maxX           = std::max(parentPosition.x(), position.x());

            for (int i = parentPosition.y(); i <= position.y(); ++i) {
                labelPosition[i] = std::max(labelPosition[i], maxX);
            }

            auto line = std::make_unique<GitTreeLine>(toSceneCoords(position),
                                                      toSceneCoords(parentPosition), color(maxX));
            addItem(line.get());
            _lines.push_back(std::move(line));
        }
    }

    for (const auto &[commit, position, parents] : nodes) {
        auto node = std::make_unique<GitTreeNode>(
            commit, toSceneCoords(position), color(position.x()),
            activeBranch == nullptr && head != nullptr && head->getHash() == commit->getHash());
        addItem(node.get());
        _nodes.push_back(std::move(node));

        auto label = std::make_unique<GitTreeLabel>(
            commit, toSceneCoords({labelPosition[position.y()], position.y()}),
            color(position.x()));
        addItem(label.get());
        _labels.push_back(std::move(label));

        for (auto *const branch : pointedByBranch[commit->getHash()]) {
            _labels[position.y()]->addBranch(branch,
                                             activeBranch != nullptr && (activeBranch == branch));
        }
    }
}

QColor GitTreeScene::color(const int x) {
    return ActivePalette::get()->colors()[x % ActivePalette::get()->colors().size()];
}

QPoint GitTreeScene::toSceneCoords(const QPoint &coords) const {
    return {(coords.x() * offsetX) + margin, ((_nodeCount - coords.y() - 1) * offsetY) + margin};
}
