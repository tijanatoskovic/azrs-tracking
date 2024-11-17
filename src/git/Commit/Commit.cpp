#include "Commit.hpp"
#include <stdexcept>

git::Commit::Commit(git_commit *commit) : _commit(commit) {
    if (!_commit) {
        throw std::invalid_argument("Error! Commit pointer cannot be null.");
    }
}

git::Commit::~Commit() {
    git_commit_free(_commit);
}

void git::Commit::addChild(const std::shared_ptr<Commit> &child) {
    _children.push_back(child);
}

void git::Commit::addParent(const std::shared_ptr<Commit> &parent) {
    _parents.push_back(parent);
}
