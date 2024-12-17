#include "Branch.hpp"

#include <iostream>
#include <stdexcept>

#include "git/git.hpp"

git::Branch::Branch(git_reference* branch, Repository* repo) : _repo(repo) {
    _branch = branch;

    git_object* commit = nullptr;
    check(git_reference_peel(&commit, _branch, GIT_OBJECT_COMMIT),
          "Failed to get commit reference");

    _lastCommit = Commit::create(reinterpret_cast<git_commit*>(commit), repo);
}

git::Branch::Branch(const Branch& other) : _repo(other._repo), _lastCommit(other._lastCommit) {
    _branch = other._branch;

    check(git_reference_dup(&_branch, other._branch),
          "Failed to duplicate the reference to the branch");
}

git::Branch::Branch(Branch&& other) noexcept : _repo(other._repo), _lastCommit(other._lastCommit) {
    _branch = other._branch;
}

git::Branch::Branch(const Branch& other, Repository* repo)
    : _repo(repo), _lastCommit(other._lastCommit) {
    _branch = other._branch;
}

git::Branch::Branch(Branch&& other, Repository* repo)
    : _repo(repo), _lastCommit(other._lastCommit) {
    _branch = other._branch;
}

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
    Deferer defer;

    git_branch_iterator* iterator = nullptr;
    check(git_branch_iterator_new(&iterator, repo->_repo, GIT_BRANCH_ALL),
          "Failed to create branch iterator");
    defer([&iterator] { git_branch_iterator_free(iterator); });

    git_reference* branchRef = nullptr;
    git_branch_t branchType  = GIT_BRANCH_LOCAL;
    std::vector<std::unique_ptr<Branch>> branches;

    while (git_branch_next(&branchRef, &branchType, iterator) == 0) {
        branches.push_back(create(branchRef, repo));
    }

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

void git::Branch::checkout() const {
    git_checkout_options opts = GIT_CHECKOUT_OPTIONS_INIT;
    opts.checkout_strategy    = GIT_CHECKOUT_SAFE;

    // proveriti nekomitovane promene
    git_status_options status_opts = GIT_STATUS_OPTIONS_INIT;
    status_opts.show               = GIT_STATUS_SHOW_INDEX_AND_WORKDIR;
    status_opts.flags              = GIT_STATUS_OPT_INCLUDE_UNTRACKED;

    git_status_list* status_list = nullptr;
    check(git_status_list_new(&status_list, _repo->_repo, &status_opts),
          "Failed to get status list");

    size_t changes_count = git_status_list_entrycount(status_list);

    std::string error_message;
    if (changes_count > 0) {
        error_message = "Cannot checkout branch: You have " + std::to_string(changes_count) +
                        " uncommitted changes. Please commit or stash them.\n";

        git_status_list_free(status_list);
        throw std::runtime_error(error_message);
    }

    git_status_list_free(status_list);

    // Izvrsiti checkout
    git_object* target_tree = nullptr;
    check(git_reference_peel(&target_tree, _branch, GIT_OBJECT_TREE),
          "Failed to peel reference to tree");
    check(git_checkout_tree(_repo->_repo, target_tree, &opts), "Checkout failed");
    git_object_free(target_tree);

    // azurirati HEAD na ciljnu granu
    check(git_repository_set_head(_repo->_repo, git_reference_name(_branch)),
          "Could not update HEAD to target branch");
}

std::string git::Branch::getBranchName() const {
    const char* branch_name = nullptr;
    check(git_branch_name(&branch_name, _branch), "Failed to get branch name");

    return {branch_name};
}

bool git::Branch::isMerged(const std::string& branch1, const std::string& branch2, Repository *repo) {
    Deferer defer;
    git_reference* branchRef1 = nullptr;
    git_reference* branchRef2 = nullptr;

    if (branch1 == branch2)
        return true;

    check(git_reference_lookup(&branchRef1, repo->_repo, branch1.c_str()), "Failed to lookup branch");
    defer([&branchRef1]() { git_reference_free(branchRef1); });

    check(git_reference_lookup(&branchRef2, repo->_repo, branch2.c_str()), "Failed to lookup branch");
    defer([&branchRef2]() { git_reference_free(branchRef2); });

    git_object* c1 = nullptr;
    check(git_reference_peel(&c1, branchRef1, GIT_OBJECT_COMMIT), "Failed to get commit reference");
    defer([&c1]() { git_object_free(c1);});

    git_object* c2 = nullptr;
    check(git_reference_peel(&c2, branchRef2, GIT_OBJECT_COMMIT), "Failed to get commit reference");
    defer([&c2]() { git_object_free(c2);});

    auto commit1 = reinterpret_cast<git_commit *>(c1);
    defer([&commit1] { git_commit_free(commit1); });
    auto commit2 = reinterpret_cast<git_commit *>(c2);
    defer([&commit2] { git_commit_free(commit2); });
    // if commit1 (last commit on branch1) is descendant of commit2 (last commit on branch2) that means that branch2 is merged to branch1.
    // if commit2 (last commit on branch2) is descendant of commit1(last commit on branch1) that means that branch1 is merged to branch2.
    bool merged = false;
    if (git_graph_descendant_of(repo->_repo, git_commit_id(commit2), git_commit_id(commit1)) == 1 ||
            git_graph_descendant_of(repo->_repo, git_commit_id(commit1), git_commit_id(commit2)) == 1)
        merged = true;

    return merged;
}
