#include "Commit.hpp"

#include <algorithm>
#include <stdexcept>

git::Commit::Commit(git_commit *commit) : _commit(commit) {
    if (!_commit) {
        throw std::invalid_argument("Error! Commit pointer cannot be null.");
    }
}

git::Commit::Commit(const git::Commit &other)
    : _commit(nullptr), _parents(other._parents), _children(other._children) {
    if (git_commit_dup(&_commit, other._commit)) {
        throw std::invalid_argument("Error! Commit pointer cannot be null.");
    }
}

git::Commit::Commit(const git::Commit &&other)
    : _commit(std::move(other._commit)),
      _parents(std::move(other._parents)),
      _children(other._children) {}

git::Commit::~Commit() { git_commit_free(_commit); }

git::Commit &git::Commit::operator=(const git::Commit &other) {
    if (this == &other) { return *this; }

    Commit temp(other);
    std::swap(_commit, temp._commit);
    std::swap(_parents, temp._parents);
    std::swap(_children, temp._children);

    return *this;
}

git::Commit &git::Commit::operator=(const git::Commit &&other) {
    if (this == &other) { return *this; }

    Commit temp(std::move(other));
    std::swap(_commit, temp._commit);
    std::swap(_parents, temp._parents);
    std::swap(_children, temp._children);

    return *this;
}

std::string git::Commit::getHash() const { return getHash(_commit); }

namespace {
    struct ConstructedCommit : git::Commit {
        ConstructedCommit(git_commit *commit) : git::Commit(commit) {}
    };
}  // namespace

std::shared_ptr<git::Commit> git::Commit::create(git_commit *commit, git::Repository &repo) {
    std::string _hash = getHash(commit);
    if (repo._allCommits.find(_hash) != repo._allCommits.end()) {
        git_commit_free(commit);
        return repo._allCommits[_hash];
    }

    auto newCommit          = std::make_shared<ConstructedCommit>(commit);
    repo._allCommits[_hash] = newCommit;

    size_t parentCount = git_commit_parentcount(commit);
    for (size_t i = 0; i < parentCount; ++i) {
        git_commit *parent = nullptr;
        if (git_commit_parent(&parent, commit, i) != 0) {
            throw std::runtime_error("Failed to get parent commit");
        }

        auto parentCommit = create(parent, repo);
        newCommit->_parents.push_back(parentCommit);
        parentCommit->_children.push_back(newCommit);
    }

    if (parentCount == 0) {
        repo._initialCommit = newCommit;
    }

    return newCommit;
}

std::string git::Commit::getHash(git_commit *commit) {
    char oidStr[GIT_OID_HEXSZ + 1];
    git_oid_tostr(oidStr, sizeof(oidStr), git_commit_id(commit));

    return std::string(oidStr);
}

