#include "Branch.hpp"

#include <stdexcept>
#include "git/git.hpp"
#include <iostream>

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
    defer([&iterator]() { git_branch_iterator_free(iterator); });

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

// void git::Branch::checkout() const {
//     Deferer defer;
//     git_checkout_options opts = GIT_CHECKOUT_OPTIONS_INIT;
//     opts.checkout_strategy    = GIT_CHECKOUT_SAFE;
//
//     git_object *target_tree = nullptr;
//     check(git_revparse_single(&target_tree, _repo->_repo, git_reference_name(_branch)),
//           "Could not resolve branch to a tree");
//
//     // checkout na ciljni objekat
//     check(git_checkout_tree(_repo->_repo, target_tree, &opts), "Checkout failed");
//     defer([&target_tree]() { git_object_free(target_tree); });
//
//
//     // azuriranje HEAD na ciljnu granu
//     check(git_repository_set_head(_repo->_repo, git_reference_name(_branch)),
//           "Could not update HEAD to target branch");
// }



void git::Branch::checkout() const {
    git_checkout_options opts = GIT_CHECKOUT_OPTIONS_INIT;
    opts.checkout_strategy    = GIT_CHECKOUT_SAFE;

    // proveriti nekomitovane promene
    git_status_options status_opts = GIT_STATUS_OPTIONS_INIT;
    status_opts.show               = GIT_STATUS_SHOW_INDEX_AND_WORKDIR;
    status_opts.flags              = GIT_STATUS_OPT_INCLUDE_UNTRACKED;

    git_status_list *status_list = nullptr;
    check(git_status_list_new(&status_list, _repo->_repo, &status_opts), "Failed to get status list");

    size_t changes_count = git_status_list_entrycount(status_list);

    std::string error_message;
    if (changes_count > 0) {
        error_message = "Cannot checkout branch: You have " + std::to_string(changes_count) +
                                    " uncommitted changes. Please commit or stash them.\n";

        // for (size_t i = 0; i < changes_count; ++i) {
        //     const git_status_entry *entry = git_status_byindex(status_list, i);
        //
        //     std::cout << "Status for file: " << entry->head_to_index->old_file.path << " is: " << entry->status << std::endl;
        //
        //
        //     //Proveri status i pristupi odgovarajućim poljima
        //     if (entry->status & GIT_STATUS_WT_NEW) {
        //         if (entry->head_to_index != nullptr && entry->head_to_index->old_file.path != nullptr) {
        //             error_message += "[NEW] " + std::string(entry->head_to_index->old_file.path) + "\n";
        //         }
        //     } else if (entry->status & GIT_STATUS_WT_MODIFIED) {
        //         if (entry->index_to_workdir != nullptr && entry->index_to_workdir->old_file.path != nullptr) {
        //             error_message += "[MODIFIED] " + std::string(entry->index_to_workdir->old_file.path) + "\n";
        //         }
        //     } else if (entry->status & GIT_STATUS_WT_DELETED) {
        //         if (entry->index_to_workdir != nullptr && entry->index_to_workdir->old_file.path != nullptr) {
        //             error_message += "[DELETED] " + std::string(entry->index_to_workdir->old_file.path) + "\n";
        //         }
        //     } else if (entry->status & GIT_STATUS_INDEX_NEW) {
        //         if (entry->index_to_workdir != nullptr && entry->index_to_workdir->old_file.path != nullptr) {
        //             error_message += "[STAGED NEW] " + std::string(entry->index_to_workdir->old_file.path) + "\n";
        //         }
        //     } else if (entry->status & GIT_STATUS_INDEX_MODIFIED) {
        //         if (entry->index_to_workdir != nullptr && entry->index_to_workdir->old_file.path != nullptr) {
        //             error_message += "[STAGED MODIFIED] " + std::string(entry->index_to_workdir->old_file.path) + "\n";
        //         }
        //     } else if (entry->status & GIT_STATUS_INDEX_DELETED) {
        //         if (entry->index_to_workdir != nullptr && entry->index_to_workdir->old_file.path != nullptr) {
        //             error_message += "[STAGED DELETED] " + std::string(entry->index_to_workdir->old_file.path) + "\n";
        //         }
        //     }
        //
        //
        //
        //
        // }

        git_status_list_free(status_list);
        throw std::runtime_error(error_message);
    }

    git_status_list_free(status_list);

    // Izvrsiti checkout
    git_object *target_tree = nullptr;
    check(git_reference_peel(&target_tree, _branch, GIT_OBJECT_TREE), "Failed to peel reference to tree");
    check(git_checkout_tree(_repo->_repo, target_tree, &opts), "Checkout failed");
    git_object_free(target_tree);

    // azurirati HEAD na ciljnu granu
    check(git_repository_set_head(_repo->_repo, git_reference_name(_branch)), "Could not update HEAD to target branch");
}


std::string git::Branch::getBranchName() const {
    const char* branch_name = nullptr;
    check(git_branch_name(&branch_name, _branch), "Failed to get branch name");

    return {branch_name};
}
