#include "Branch.hpp"
#include <stdexcept>

git::Branch::Branch(git_reference* branch)
    : _branch(branch) { }

git::Branch::Branch(const Branch& other)
    : _branch(nullptr) {
    if (other._branch) {
        if (git_reference_dup(&_branch, other._branch) != 0) {
            throw std::runtime_error("Failed to duplicate git_reference");
        }
    }
}
git::Branch::~Branch() {
    if (_branch) {
        git_reference_free(_branch);
    }
}
std::vector<git::Branch> git::Branch::getAllBranches(const git::Repository &repo) {
    std::vector<git::Branch> branches;

    git_branch_iterator* iterator = nullptr;
    if (git_branch_iterator_new(&iterator, repo._repo, GIT_BRANCH_ALL) != 0) {
        throw std::runtime_error("Failed to create branch iterator.");
    }

    git_reference* branchRef = nullptr;
    git_branch_t branchType;

    while (git_branch_next(&branchRef, &branchType, iterator) == 0) {
        branches.push_back(Branch(branchRef));
    }

    git_branch_iterator_free(iterator);

    return branches;
}

git_commit* git::Branch::getLastCommit() const {
    git_object* obj = nullptr;
    if (git_reference_peel(&obj, _branch, GIT_OBJECT_COMMIT) != 0) {
        throw std::runtime_error("Failed to peel the reference to commit object.");
    }

    git_commit* commitObj = (git_commit*)obj;
    return commitObj;
}
