#include "Commit.hpp"

#include <algorithm>
#include <chrono>
#include <stdexcept>

bool git::Commit::Comparator::operator()(const Commit *lhs, const Commit *rhs) const {
    return *lhs < *rhs;
}

git::Commit::Commit(git_commit *commit) : _commit(commit) {
    if (_commit == nullptr) {
        throw std::invalid_argument("Error! Commit pointer cannot be null.");
    }
}

bool git::Commit::operator<(const git::Commit &other) const {
    const std::chrono::system_clock::time_point timestamp      = getTimestamp();
    const std::chrono::system_clock::time_point otherTimestamp = other.getTimestamp();

    return timestamp < otherTimestamp;
}

git::Commit::~Commit() {
    git_commit_free(_commit);
}

std::string git::Commit::getHash() const {
    return getHash(_commit);
}

git::Commit *git::Commit::create(git_commit *commit, Repository *repo) {
    std::string _hash = getHash(commit);
    if (repo->_allCommits.contains(_hash)) {
        git_commit_free(commit);
        return repo->_allCommits[_hash].get();
    }

    auto *newCommit          = new Commit(commit);
    repo->_allCommits[_hash] = std::unique_ptr<Commit>(newCommit);

    size_t parentCount = git_commit_parentcount(commit);
    for (size_t i = 0; i < parentCount; ++i) {
        git_commit *parent = nullptr;
        if (git_commit_parent(&parent, commit, i) != 0) {
            throw std::runtime_error("Failed to get parent commit");
        }

        auto parentCommit = create(parent, repo);
        newCommit->_parents.insert(parentCommit);
        parentCommit->_children.insert(newCommit);
    }

    if (parentCount == 0) {
        repo->_initialCommit = newCommit;
    }

    return newCommit;
}

std::string git::Commit::getHash(const git_commit *commit) {
    std::array<char, GIT_OID_HEXSZ + 1> oidStr;
    git_oid_tostr(oidStr.data(), sizeof(oidStr), git_commit_id(commit));

    return {oidStr.data()};
}

git::Commit::set git::Commit::getChildren() const {
    return _children;
}

git::Commit::set git::Commit::getParents() const {
    return _parents;
}

std::chrono::system_clock::time_point git::Commit::getTimestamp() const {
    git_time_t time = git_commit_time(_commit);
    return std::chrono::system_clock::from_time_t(time);
}

git::Author git::Commit::getAuthor() const {
    const git_signature *author = git_commit_author(_commit);
    return {author->name, author->email};
}

std::string git::Commit::getMessage() const {
    const char *message = git_commit_message(_commit);

    return {message};
}
