#include "Branch.hpp"

#include <cassert>
#include <cstring>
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

void git::Branch::checkout(const Branch* targetBranch) const {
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

    if (git_branch_name(&branch_name, _branch) != 0) {
        throw std::runtime_error("Failed to get branch name: " +
                                 std::string(git_error_last()->message));
    }

    return {branch_name};
}
git_reference* git::Branch::getBranchReference() const {
    git_reference* ref      = nullptr;
    std::string fullRefName = "refs/heads/" + this->getBranchName();
    int err                 = git_reference_lookup(&ref, _repo->_repo, fullRefName.c_str());
    if (err != 0) {
        std::string errMsg = "Failed to get reference for branch: " + this->getBranchName();
        if (git_error_last()) {
            errMsg += ". Git error: " + std::string(git_error_last()->message);
        }
        throw std::runtime_error(errMsg);
    }
    return ref;
}

void git::Branch::merge(const std::vector<std::string>& refs, bool noCommit) {
    std::vector<const git_annotated_commit*> annotatedCommits;

    resolveHeads(refs, annotatedCommits);

    git_merge_analysis_t analysis;
    git_merge_preference_t preference;
    int err = git_merge_analysis(&analysis, &preference, _repo->_repo, annotatedCommits.data(),
                                 annotatedCommits.size());
    checkError(err, "merge analysis failed");

    if (analysis & GIT_MERGE_ANALYSIS_UP_TO_DATE) {
        std::cout << "Merge analysis up to date." << std::endl;
        return;
    }
    if (analysis & GIT_MERGE_ANALYSIS_UNBORN ||
        (analysis & GIT_MERGE_ANALYSIS_FASTFORWARD &&
         !(preference & GIT_MERGE_PREFERENCE_NO_FASTFORWARD))) {
        const git_oid* targetOid = git_annotated_commit_id(annotatedCommits[0]);
        performFastforward(targetOid, (analysis & GIT_MERGE_ANALYSIS_UNBORN));
    }
    if (analysis & GIT_MERGE_ANALYSIS_NORMAL) {
        performMerge(annotatedCommits, noCommit);
    }
}

void git::Branch::resolveHeads(const std::vector<std::string>& refs,
                               std::vector<const git_annotated_commit*>& annotatedCommits) const {
    for (const auto& ref : refs) {
        git_reference* reference = nullptr;
        int err                  = git_reference_lookup(&reference, _repo->_repo, ref.c_str());
        if (err != 0) {
            throw std::runtime_error("Failed to resolve reference: " + ref);
        }

        git_object* commitObject = nullptr;
        err                      = git_reference_peel(&commitObject, reference, GIT_OBJECT_COMMIT);
        if (err != 0) {
            git_reference_free(reference);
            throw std::runtime_error("Failed to peel reference to commit: " + ref);
        }

        git_annotated_commit* annotatedCommit = nullptr;
        err = git_annotated_commit_from_ref(&annotatedCommit, _repo->_repo, reference);
        if (err != 0) {
            git_object_free(commitObject);
            git_reference_free(reference);
            throw std::runtime_error("Failed to create annotated commit: " + ref);
        }

        annotatedCommits.push_back(annotatedCommit);

        git_object_free(commitObject);
        git_reference_free(reference);
    }
}

void git::Branch::performFastforward(const git_oid* targetOid, bool isUnborn) {
    git_checkout_options ffCheckoutOptions = GIT_CHECKOUT_OPTIONS_INIT;
    git_reference* targetRef               = nullptr;
    git_reference* newTargetRef            = nullptr;
    git_object* target                     = nullptr;

    int err = git_repository_head(&targetRef, _repo->_repo);
    checkError(err, "Failed to retrieve head");

    err = git_object_lookup(&target, _repo->_repo, targetOid, GIT_OBJECT_COMMIT);
    checkError(err, "Failed to lookup target OID");

    ffCheckoutOptions.checkout_strategy = GIT_CHECKOUT_SAFE;
    err = git_checkout_tree(_repo->_repo, target, &ffCheckoutOptions);
    checkError(err, "Failed to checkout HEAD reference");

    err = git_reference_set_target(&newTargetRef, targetRef, targetOid, nullptr);
    checkError(err, "Failed to move HEAD reference");

    git_reference_free(targetRef);
    git_reference_free(newTargetRef);
    git_object_free(target);
}

void git::Branch::performMerge(const std::vector<const git_annotated_commit*>& annotatedCommits,
                               bool noCommit) {
    git_index* index;
    int err = git_repository_index(&index, _repo->_repo);
    checkError(err, "Failed to get repository index");

    if (git_index_has_conflicts(index)) {
        outputConflicts(index);
    } else if (!noCommit) {
        createMergeCommit(index, annotatedCommits);
    }

    git_index_free(index);
}

void git::Branch::createMergeCommit(
    git_index* index, const std::vector<const git_annotated_commit*>& annotatedCommits) {
    git_oid treeOid, commitOid;
    git_tree* tree;
    git_signature* sign;
    git_reference* headRef;

    int err = git_repository_head(&headRef, _repo->_repo);
    checkError(err, "Failed to get HEAD reference");

    err = git_index_write_tree(&treeOid, index);
    checkError(err, "Failed to write merged tree");

    err = git_tree_lookup(&tree, _repo->_repo, &treeOid);
    checkError(err, "Failed to lookup tree");

    err = git_signature_now(&sign, "Me", "me@example.com");
    checkError(err, "Failed to create signature");

    git_object* headCommit = nullptr;
    std::vector<const git_commit*> commitParents;

    err = git_reference_peel(&headCommit, headRef, GIT_OBJECT_COMMIT);
    checkError(err, "Failed to peel commit");

    commitParents.push_back((git_commit*)headCommit);

    for (auto& annotatedCommit : annotatedCommits) {
        git_commit* commit;
        err = git_commit_lookup(&commit, _repo->_repo, git_annotated_commit_id(annotatedCommit));
        if (err != 0) {
            throw std::runtime_error("Failed to lookup commit");
        }
        commitParents.push_back(commit);
    }

    err = git_commit_create(&commitOid, _repo->_repo, "HEAD", sign, sign, nullptr, "Merge commit",
                            tree, commitParents.size(), commitParents.data());
    checkError(err, "Failed to create commit");

    git_reference_free(headRef);
    git_tree_free(tree);
}

void git::Branch::outputConflicts(git_index* index) {
    git_index_conflict_iterator* conflicts;
    const git_index_entry *ancestor, *our, *their;
    int err = git_index_conflict_iterator_new(&conflicts, index);
    checkError(err, "Failed to create conflict iterator");

    while ((err = git_index_conflict_next(&ancestor, &our, &their, conflicts)) == 0) {
        std::cout << "Conflict: a: " << (ancestor ? ancestor->path : "NULL")
                  << " o: " << (our ? our->path : "NULL")
                  << " t: " << (their ? their->path : "NULL") << std::endl;
    }

    if (err != GIT_ITEROVER) {
        throw std::runtime_error("Error iterating conflicts");
    }

    git_index_conflict_iterator_free(conflicts);
}

void git::Branch::checkError(int err, const std::string& msg) {
    if (err != 0) {
        throw std::runtime_error(msg + ": " + git_error_last()->message);
    }
}
