#include "Branch.hpp"

#include <cassert>
#include <cstring>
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

void git::Branch::checkout(const git::Branch* targetBranch) const {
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

static void mergeOptsInit(git::Branch::merge_options *opts)
{
    memset(opts, 0, sizeof(*opts));

    opts->heads = nullptr;
    opts->heads_count = 0;
    opts->annotated = nullptr;
    opts->annotated_count = 0;
}

void *xrealloc(void *oldp, size_t newsz) {
    void *p = realloc(oldp, newsz);
    if (p == nullptr) {
        throw std::bad_alloc();
    }
    return p;
}

static void optsAddRefish(git::Branch::merge_options *opts, const char *refish) {
    assert(opts != nullptr);

    size_t sz   = ++opts->heads_count * sizeof(opts->heads[0]);
    opts->heads = static_cast<const char**>(xrealloc(opts->heads, sz));
    opts->heads[opts->heads_count - 1] = refish;
}


void git::Branch::merge() const {
    merge_options opts;

    mergeOptsInit(&opts);

    int state = git_repository_state(_repo->_repo);
    if (state != GIT_REPOSITORY_STATE_NONE) {
        throw std::invalid_argument("Git repository state not supported.");
    }

    // TODO: Napomena za UI tim, ovde treba da se ubaci
    optsAddRefish(&opts, "dev");
    // ukoliko mergujemo dev sa main

    resolveHeads(&opts);

    git_merge_analysis_t analysis;
    git_merge_preference_t preference;
    int err = git_merge_analysis(&analysis, &preference, _repo->_repo, const_cast<const git_annotated_commit**>(opts.annotated),
                                 opts.annotated_count);
    checkError(err, "merge analysis failed");

    if (analysis & GIT_MERGE_ANALYSIS_UP_TO_DATE) {
        checkError(0, "Merge analysis up to date.");
        return;
    }
    if (analysis & GIT_MERGE_ANALYSIS_UNBORN ||
        (analysis & GIT_MERGE_ANALYSIS_FASTFORWARD &&
         !(preference & GIT_MERGE_PREFERENCE_NO_FASTFORWARD))) {
        const git_oid* targetOid = git_annotated_commit_id(opts.annotated[0]);
        performFastforward(targetOid, (analysis & GIT_MERGE_ANALYSIS_UNBORN));
    }
    else if (analysis & GIT_MERGE_ANALYSIS_NORMAL) {
        git_merge_options merge_opts = GIT_MERGE_OPTIONS_INIT;
        git_checkout_options checkout_opts = GIT_CHECKOUT_OPTIONS_INIT;

        merge_opts.flags = 0;
        merge_opts.file_flags = GIT_MERGE_FILE_STYLE_DIFF3;

        checkout_opts.checkout_strategy = GIT_CHECKOUT_FORCE|GIT_CHECKOUT_ALLOW_CONFLICTS;

        if (preference & GIT_MERGE_PREFERENCE_FASTFORWARD_ONLY) {
            throw std::invalid_argument("FastForward only option already set");
        }

        err = git_merge(_repo->_repo,
                        const_cast<const git_annotated_commit**>(opts.annotated), opts.annotated_count,
                        &merge_opts, &checkout_opts);
        checkError(err, "merge options failed");
    }

    // ako smo stigli do ovde onda znaci da smo zapravo uradili merge

    git_index *index;
    err = git_repository_index(&index, _repo->_repo);
    checkError(err, "Git repository index failed");

    if (git_index_has_conflicts(index)) {
        outputConflicts(index);
        checkError(0, "Conflicting indexes failed");
    } else if (!opts.no_commit) {
        createMergeCommit(index, &opts);
    }

    free(opts.heads);
    free(opts.annotated);
    git_index_free(index);

}

void git::Branch::resolveHeads(merge_options* opts) const {
    auto **annotated = static_cast<git_annotated_commit**>(calloc(opts->heads_count, sizeof(git_annotated_commit *)));
    size_t annotated_count = 0;
    int err = 0;

    for (size_t i = 0; i < opts->heads_count; i++) {
        err = resolveRefish(&annotated[annotated_count++], opts->heads[i]);
        if (err != 0) {
            fprintf(stderr, "failed to resolve refish %s: %s\n", opts->heads[i], git_error_last()->message);
            annotated_count--;
        }
    }

    if (annotated_count != opts->heads_count) {
        throw std::invalid_argument("Failed to resolve refish refish count");
    }

    opts->annotated = annotated;
    opts->annotated_count = annotated_count;
}

void git::Branch::performFastforward(const git_oid* targetOid, const int isUnborn) const {
    git_checkout_options ff_checkout_options = GIT_CHECKOUT_OPTIONS_INIT;
    git_reference *target_ref;
    git_reference *new_target_ref;
    git_object *target = nullptr;
    git_index *index = nullptr;
    int err = 0;

    err = git_repository_index(&index, _repo->_repo);
    checkError(err, "Failed to get repository index");
    if (git_index_has_conflicts(index)) {
        git_index_clear(index);
    }
    git_index_free(index);

    err = git_object_lookup(&target, _repo->_repo, targetOid, GIT_OBJECT_COMMIT);
    checkError(err, "Failed to lookup commit reference");

    ff_checkout_options.checkout_strategy = GIT_CHECKOUT_FORCE | GIT_CHECKOUT_REMOVE_UNTRACKED;

    err = git_checkout_tree(_repo->_repo, target, &ff_checkout_options);
    if (err != 0) {
        git_object_free(target);
        throw std::invalid_argument("Failed to checkout tree");
    }

    if (isUnborn) {
        git_reference *head_ref;
        err = git_reference_lookup(&head_ref, _repo->_repo, "HEAD");
        checkError(err, "Failed to lookup HEAD reference");

        const char* symbolic_ref = git_reference_symbolic_target(head_ref);
        git_reference_free(head_ref);

        err = git_reference_create(&target_ref, _repo->_repo, symbolic_ref, targetOid, 0, nullptr);
        checkError(err, "Failed to create HEAD reference");
    } else {
        err = git_repository_head(&target_ref, _repo->_repo);
        checkError(err, "Failed to retrieve HEAD");
    }

    err = git_reference_set_target(&new_target_ref, target_ref, targetOid, nullptr);
    checkError(err, "Failed to set HEAD target");

    git_reference_free(target_ref);
    git_reference_free(new_target_ref);
    git_object_free(target);
}


int git::Branch::resolveRefish(git_annotated_commit **commit, const char *refish) const
{
    git_reference *ref;
    git_object *obj;
    int err = 0;

    err = git_reference_dwim(&ref, _repo->_repo, refish);
    if (err == GIT_OK) {
        git_annotated_commit_from_ref(commit, _repo->_repo, ref);
        git_reference_free(ref);
        return 0;
    }

    err = git_revparse_single(&obj, _repo->_repo, refish);
    if (err == GIT_OK) {
        err = git_annotated_commit_lookup(commit, _repo->_repo, git_object_id(obj));
        git_object_free(obj);
    }

    return err;
}

void git::Branch::createMergeCommit(git_index *index,
                                    const merge_options *opts) const {
    git_oid tree_oid, commit_oid;
    git_tree *tree = nullptr;
    git_signature *sign = nullptr;
    git_annotated_commit *merge_commit = nullptr;
    git_reference *merge_ref = nullptr;
    git_reference *head_ref = nullptr;

    constexpr const char *MERGE_COMMIT_MSG = "Merge %s '%s'";

    auto parents = std::unique_ptr<git_commit*[]>(new git_commit*[opts->annotated_count + 1]);

    const char *msg_target = nullptr;
    size_t msglen = 0;

    int err = git_repository_head(&head_ref, _repo->_repo);
    checkError(err, "failed to get repo HEAD");

    if (resolveRefish(&merge_commit, opts->heads[0])) {
        throw std::runtime_error("Failed to resolve HEAD");
    }

    err = git_reference_dwim(&merge_ref, _repo->_repo, opts->heads[0]);
    checkError(err, "failed to DWIM reference");

    checkError(git_signature_now(&sign, "Me", "me@example.com"), "failed to create signature");

    if (merge_ref != nullptr) {
        checkError(git_branch_name(&msg_target, merge_ref), "failed to get branch name of merged ref");
    } else {
        msg_target = git_oid_tostr_s(git_annotated_commit_id(merge_commit));
    }

    msglen = snprintf(nullptr, 0, MERGE_COMMIT_MSG, (merge_ref ? "branch" : "commit"), msg_target) + 1;
    auto msg = std::unique_ptr<char[]>(new char[msglen]);
    err = snprintf(msg.get(), msglen, MERGE_COMMIT_MSG, (merge_ref ? "branch" : "commit"), msg_target);
    if (err < 0) {
        throw std::runtime_error("Failed to generate commit message");
    }

    err = git_reference_peel(reinterpret_cast<git_object**>(&parents[0]), head_ref, GIT_OBJECT_COMMIT);
    checkError(err, "failed to peel head reference");

    for (size_t i = 0; i < opts->annotated_count; i++) {
        checkError(git_commit_lookup(&parents[i + 1], _repo->_repo, git_annotated_commit_id(opts->annotated[i])),
                   "failed to lookup commit");
    }

    checkError(git_index_write_tree(&tree_oid, index), "failed to write merged tree");
    checkError(git_tree_lookup(&tree, _repo->_repo, &tree_oid), "failed to lookup tree");

    err = git_commit_create(&commit_oid, _repo->_repo, git_reference_name(head_ref),
                            sign, sign, nullptr, msg.get(), tree,
                            opts->annotated_count + 1, const_cast<const git_commit**>(parents.get()));
    checkError(err, "failed to create commit");

    git_repository_state_cleanup(_repo->_repo);

    git_tree_free(tree);
    git_signature_free(sign);
    git_reference_free(merge_ref);
    git_reference_free(head_ref);
}


void git::Branch::outputConflicts(git_index* index) {
    git_index_conflict_iterator* conflicts;
    const git_index_entry *ancestor, *our, *their;
    int err = git_index_conflict_iterator_new(&conflicts, index);
    checkError(err, "Failed to create conflict iterator");

    while ((err = git_index_conflict_next(&ancestor, &our, &their, conflicts)) == 0) {
        std::string conflictMessage =
            "Conflict: ancestor: " + std::string(ancestor ? ancestor->path : "NULL") +
            " our: " + std::string(our ? our->path : "NULL") +
            " their: " + std::string(their ? their->path : "NULL");
        checkError(0, conflictMessage);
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
