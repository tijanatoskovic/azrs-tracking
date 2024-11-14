#include "Commit.hpp"
#include <stdexcept>

git::Commit::Commit(git_commit *commit) : _commit(commit) {
    if (!_commit) {
        throw std::invalid_argument("Error! Commit pointer cannot be null.");
    }
}

git::Commit::~Commit() {
    if (!_commit) {
        git_commit_free(_commit);
    }
}

