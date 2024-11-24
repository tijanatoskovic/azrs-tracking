#include "GitTreeScene.hpp"

#include <QPainter>
#include <iostream>
#include <set>

namespace {
    constexpr int offsetX = 20;
    constexpr int offsetY = 20;
    constexpr int margin  = 10;
}  // namespace

GitTreeScene::GitTreeScene(const git::Repository &repo, QObject *parent)
    : QGraphicsScene(parent), _repo(repo) {
    auto cmp = [](const std::shared_ptr<git::Commit> a, const std::shared_ptr<git::Commit> b) {
        return a->getTimestamp() < b->getTimestamp();
    };

    std::set<std::shared_ptr<git::Commit>, decltype(cmp)> queue(cmp);
    std::map<std::string, std::vector<int>> xs;
    std::map<std::string, int> node_y;
    std::set<int> returned_xs;
    int farthest = 0;

    auto initial = repo.getInitialCommit();
    queue.insert(initial);
    xs.insert({initial->getHash(), {0}});

    auto getx = [&returned_xs, &farthest](bool firstChild, int y_parent) {
        auto child_x = y_parent;
        if (!firstChild) {
            if (returned_xs.empty()) {
                child_x = ++farthest;
            } else {
                auto returned = returned_xs.begin();
                returned_xs.erase(returned);
                child_x = *returned;
            }
        }

        return child_x;
    };

    auto calcx = [](int x) { return (x * offsetX) + margin; };
    auto calcy = [](int y) { return (y * offsetY) + margin; };

    int ys = 0;
    while (!queue.empty()) {
        auto current_it = queue.begin();
        queue.erase(current_it);

        auto current      = *current_it;
        auto current_hash = current->getHash();

        auto x = xs[current_hash][0];
        auto y = node_y[current_hash];

        if (xs[current_hash].size() > 1) {
            auto current_ys = xs[current_hash];
            for (auto it = ++current_ys.begin(); it < current_ys.end(); ++it) {
                returned_xs.insert(*it);
            }
        }

        auto parent_x = calcx(x);
        auto parent_y = calcy(y);

        bool firstChild = true;
        for (auto weak_child : current->getChildren()) {
            auto child = weak_child.lock();
            if (!child) {
                throw std::runtime_error("error accessing commit child");
            }

            auto child_hash = child->getHash();
            bool added      = xs.find(child_hash) != xs.end();
            if (!added) {
                queue.insert(child);

                auto new_x = getx(firstChild, x);
                xs[child_hash].push_back(new_x);

                auto new_y = ys++;
                node_y[child_hash] = new_y;

                auto child_x = calcx(new_x);
                auto child_y = calcy(new_y);

                auto newLine =
                    std::make_shared<QGraphicsLineItem>(parent_x, parent_y, child_x, child_y);
                newLine->setPen(QPen(Qt::blue, 2, Qt::SolidLine));
                _lines.push_back(newLine);
                addItem(newLine.get());

                auto newNode = std::make_shared<GitTreeNode>(child, child_x, child_y);
                _nodes.push_back(newNode);
                addItem(newNode.get());
            }
            firstChild = false;
        }
    }
}
