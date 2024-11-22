#include "Commit.hpp"

#include <algorithm>
#include <chrono>
#include <stdexcept>

git::Commit::Commit(git_commit *commit) : _commit(commit) {
    if (!_commit) {
        throw std::invalid_argument("Error! Commit pointer cannot be null.");
    }
}
bool git::Commit::operator<(const git::Commit &other) const {
    std::chrono::system_clock::time_point timestamp = getTimestamp();
    std::chrono::system_clock::time_point otherTimestamp = other.getTimestamp();

    if (timestamp != otherTimestamp) {
        return timestamp < otherTimestamp;
    }

    return getHash() < getHash(other._commit);
}

git::Commit::~Commit() {
    git_commit_free(_commit);
}

std::string git::Commit::getHash() const {
    return getHash(_commit);
}

std::shared_ptr<git::Commit> git::Commit::create(git_commit *commit, git::Repository &repo) {
    std::string _hash = getHash(commit);
    if (repo._allCommits.find(_hash) != repo._allCommits.end()) {
        git_commit_free(commit);
        return repo._allCommits[_hash];
    }

    auto newCommit          = std::shared_ptr<Commit>(new Commit(commit));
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

std::vector<std::weak_ptr<git::Commit>> git::Commit::getChildren() const {
    return _children;
}

std::vector<std::weak_ptr<git::Commit>> git::Commit::getParents() const {
    return _parents;
}

std::chrono::system_clock::time_point git::Commit::getTimestamp() const {
    git_time_t time = git_commit_time(_commit);
    return std::chrono::system_clock::from_time_t(static_cast<std::time_t>(time));
}

git::Author git::Commit::getAuthor() const {
    const git_signature *author = git_commit_author(_commit);
    return git::Author(author->name, author->email);
}

std::string git::Commit::getMessage() const {
    const char *message = git_commit_message(_commit);

    return std::string(message); 
}
