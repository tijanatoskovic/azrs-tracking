#include "Branch.hpp"

#include <stdexcept>

git::Branch::Branch(git_reference* branch, Repository& repo) : _branch(branch), _repo(repo) {
    git_object* commit = nullptr;
    if (git_reference_peel(&commit, _branch, GIT_OBJECT_COMMIT) != 0) {
        throw std::runtime_error("Failed to peel the reference to commit object.");
    }

    _lastCommit = Commit::create(reinterpret_cast<git_commit*>(commit), repo);
}

git::Branch::Branch(const Branch& other)
    : _branch(nullptr), _repo(other._repo), _lastCommit(other._lastCommit) {
    if (git_reference_dup(&_branch, other._branch) != 0) {
        throw std::runtime_error("Failed to duplicate git_reference");
    }
}

git::Branch::Branch(const git::Branch&& other)
    : _branch(std::move(other._branch)),
      _repo((Repository&)std::move(other._repo)),
      _lastCommit(std::move(other._lastCommit)) {
}

git::Branch::Branch(const git::Branch& other, git::Repository& repo)
    : _branch(other._branch), _repo(repo), _lastCommit(other._lastCommit) {
}

git::Branch::Branch(const git::Branch&& other, git::Repository& repo)
    : _branch(std::move(other._branch)), _repo(repo), _lastCommit(std::move(other._lastCommit)) {
}

git::Branch::~Branch() {
    git_reference_free(_branch);
}

git::Branch& git::Branch::operator=(const git::Branch& other) {
    if (this == &other) {
        return *this;
    }

    Branch temp(other);
    std::swap(_branch, temp._branch);
    std::swap(_repo, temp._repo);
    std::swap(_lastCommit, temp._lastCommit);

    return *this;
}

git::Branch& git::Branch::operator=(const git::Branch&& other) {
    if (this == &other) {
        return *this;
    }

    Branch temp(std::move(other));
    std::swap(_branch, temp._branch);
    std::swap(_repo, temp._repo);
    std::swap(_lastCommit, temp._lastCommit);

    return *this;
}

std::vector<std::shared_ptr<git::Branch>> git::Branch::getAllBranches(git::Repository& repo) {
    std::vector<std::shared_ptr<git::Branch>> branches;

    git_branch_iterator* iterator = nullptr;
    if (git_branch_iterator_new(&iterator, repo._repo, GIT_BRANCH_ALL) != 0) {
        throw std::runtime_error("Failed to create branch iterator.");
    }

    git_reference* branchRef = nullptr;
    git_branch_t branchType;

    while (git_branch_next(&branchRef, &branchType, iterator) == 0) {
        branches.push_back(Branch::create(branchRef, repo));
    }

    git_branch_iterator_free(iterator);

    return branches;
}

std::shared_ptr<git::Commit> git::Branch::getLastCommit() const {
    return _lastCommit;
}

std::shared_ptr<git::Branch> git::Branch::create(git_reference* branch, Repository& repo) {
    return std::shared_ptr<Branch>(new Branch(branch, repo));
}
