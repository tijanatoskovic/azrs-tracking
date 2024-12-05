#include "Branch.hpp"

#include <iostream>
#include <stdexcept>

git::Branch::Branch(git_reference* branch, Repository* repo) : _branch(branch), _repo(repo) {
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

git::Branch::Branch(Branch&& other) noexcept
    : _branch(other._branch), _repo(other._repo), _lastCommit(other._lastCommit) {}

git::Branch::Branch(const Branch& other, Repository* repo)
    : _branch(other._branch), _repo(repo), _lastCommit(other._lastCommit) {}

git::Branch::Branch(Branch&& other, Repository* repo)
    : _branch(other._branch), _repo(repo), _lastCommit(other._lastCommit) {}

git::Branch::~Branch() {
    git_reference_free(_branch);
}

git::Branch& git::Branch::operator=(const Branch& other) {
    if (this == &other) {
        return *this;
    }

    Branch temp(other);
    std::swap(_branch, temp._branch);
    std::swap(_repo, temp._repo);
    std::swap(_lastCommit, temp._lastCommit);

    return *this;
}

git::Branch& git::Branch::operator=(Branch&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    Branch temp(std::move(other));
    std::swap(_branch, temp._branch);
    std::swap(_repo, temp._repo);
    std::swap(_lastCommit, temp._lastCommit);

    return *this;
}

std::vector<std::unique_ptr<git::Branch>> git::Branch::getAllBranches(Repository* repo) {
    std::vector<std::unique_ptr<Branch>> branches;

    git_branch_iterator* iterator = nullptr;
    if (git_branch_iterator_new(&iterator, repo->_repo, GIT_BRANCH_ALL) != 0) {
        throw std::runtime_error("Failed to create branch iterator.");
    }

    git_reference* branchRef = nullptr;
    git_branch_t branchType  = GIT_BRANCH_LOCAL;

    while (git_branch_next(&branchRef, &branchType, iterator) == 0) {
        branches.push_back(create(branchRef, repo));
    }

    git_branch_iterator_free(iterator);

    return branches;
}

git::Commit* git::Branch::getLastCommit() const {
    return _lastCommit;
}

std::unique_ptr<git::Branch> git::Branch::create(git_reference* branch, Repository* repo) {
    return std::unique_ptr<Branch>(new Branch(branch, repo));
}

git::Repository* git::Branch::getRepository() const {
    return _repo;
}

void git::Branch::checkout(const git::Branch* targetBranch) {
    if (!targetBranch) {
        throw std::invalid_argument("Target branch is null.");
    }

    git_reference* branchRef = targetBranch->_branch;
    if (!branchRef) {
        throw std::invalid_argument("Target branch reference is null.");
    }

    // azuriranje HEAD na novu granu
    int error =
        git_repository_set_head(this->getRepository()->_repo, git_reference_name(branchRef));
    if (error != 0) {
        throw std::runtime_error("Could not update HEAD to target branch: " +
                                 std::string(git_error_last()->message));
    }

    git_checkout_options opts = GIT_CHECKOUT_OPTIONS_INIT;
    opts.checkout_strategy    = GIT_CHECKOUT_SAFE;

    // prebacivanje radnog direktorijuma
    error = git_checkout_head(this->getRepository()->_repo, &opts);
    if (error != 0) {
        throw std::runtime_error("Checkout failed: " + std::string(git_error_last()->message));
    }
}
std::string git::Branch::getBranchName() const {
    const char* branch_name = nullptr;

    // Koristi git_branch_name da dobije ime grane
    if (git_branch_name(&branch_name, _branch) != 0) {
        throw std::runtime_error("Failed to get branch name: " +
                                 std::string(git_error_last()->message));
    }

    return std::string(branch_name);
}
