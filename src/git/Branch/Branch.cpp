#include "Branch.hpp"

#include <cassert>
#include <cstring>
#include <iostream>
#include <stdexcept>

#include "git/git.hpp"

git::Branch::Branch(git_reference* branch, Repository* repo) : _repo(repo) {
    _branch = branch;

    git_object* commit;
    check(git_reference_peel(&commit, _branch, GIT_OBJECT_COMMIT),
          "Failed to get commit reference");

    _lastCommit = Commit::create(reinterpret_cast<git_commit*>(commit), repo);
}

git::Branch::~Branch() { git_reference_free(_branch); }

std::vector<std::unique_ptr<git::Branch>> git::Branch::getAllBranches(Repository* repo) {
    Deferer defer;

    git_branch_iterator* iterator;
    check(git_branch_iterator_new(&iterator, repo->_repo, GIT_BRANCH_ALL),
          "Failed to create branch iterator");
    defer([&iterator] { git_branch_iterator_free(iterator); });

    git_reference* branchRef;
    git_branch_t branchType = GIT_BRANCH_LOCAL;
    std::vector<std::unique_ptr<Branch>> branches;

    while (git_branch_next(&branchRef, &branchType, iterator) == 0) {
        branches.push_back(create(branchRef, repo));
    }

    return branches;
}

git::Commit* git::Branch::getLastCommit() const { return _lastCommit; }

std::unique_ptr<git::Branch> git::Branch::create(git_reference* branch, Repository* repo) {
    return std::unique_ptr<Branch>(new Branch(branch, repo));
}

git::Repository* git::Branch::getRepository() const { return _repo; }

void git::Branch::checkout() const {
    Deferer defer;
    git_checkout_options opts = GIT_CHECKOUT_OPTIONS_INIT;
    opts.checkout_strategy    = GIT_CHECKOUT_SAFE;

    // proveriti nekomitovane promene
    git_status_options status_opts = GIT_STATUS_OPTIONS_INIT;
    status_opts.show               = GIT_STATUS_SHOW_INDEX_AND_WORKDIR;
    status_opts.flags              = GIT_STATUS_OPT_INCLUDE_UNTRACKED;

    git_status_list* status_list;
    check(git_status_list_new(&status_list, _repo->_repo, &status_opts),
          "Failed to get status list");
    defer([&status_list] { git_status_list_free(status_list); });

    const size_t changes_count = git_status_list_entrycount(status_list);
    if (changes_count > 0) {
        const std::string error_message = "Cannot checkout branch: You have " +
                                          std::to_string(changes_count) +
                                          " uncommitted changes. Please commit or stash them.\n";

        throw std::runtime_error(error_message);
    }

    // izvrsiti checkout
    git_object* target_tree;
    check(git_reference_peel(&target_tree, _branch, GIT_OBJECT_TREE),
          "Failed to peel reference to tree");
    defer([&target_tree] { git_object_free(target_tree); });

    check(git_checkout_tree(_repo->_repo, target_tree, &opts), "Checkout failed");

    // azurirati head na ciljnu granu
    check(git_repository_set_head(_repo->_repo, git_reference_name(_branch)),
          "Could not update HEAD to target branch");
}

std::string git::Branch::getName() const {
    const char* branch_name;
    check(git_branch_name(&branch_name, _branch), "Failed to get branch name");

    return {branch_name};
}

git_reference* git::Branch::getBranchReference() const {
    git_reference* ref;
    const auto fullRefName = "refs/heads/" + getName();
    check(git_reference_lookup(&ref, _repo->_repo, fullRefName.c_str()),
          "Failed to get reference to branch");

    return ref;
}

static void mergeOptsInit(git::Branch::merge_options* opts) {
    memset(opts, 0, sizeof(*opts));

    opts->heads           = nullptr;
    opts->heads_count     = 0;
    opts->annotated       = nullptr;
    opts->annotated_count = 0;
}

// TODO: !?!?!?!?!?
void* xrealloc(void* oldp, size_t newsz) {
    void* p = realloc(oldp, newsz);
    if (p == nullptr) {
        throw std::bad_alloc();
    }
    return p;
}

static void optsAddRefish(git::Branch::merge_options* opts, const char* refish) {
    assert(opts != nullptr);

    size_t sz                          = ++opts->heads_count * sizeof(opts->heads[0]);
    opts->heads                        = static_cast<const char**>(xrealloc(opts->heads, sz));
    opts->heads[opts->heads_count - 1] = refish;
}

void git::Branch::merge(const std::string& mergingBranch, bool noCommit) const {
    Deferer defer;
    merge_options opts;

    mergeOptsInit(&opts);

    if (_repo->findCurrentBranch() != this) {
        throw std::runtime_error("Not checked out to the correct branch.");
    }

    if (git_repository_state(_repo->_repo) != GIT_REPOSITORY_STATE_NONE) {
        throw std::runtime_error("Git repository state not supported.");
    }

    // TODO: Napomena za UI tim, ovde treba da se ubaci
    optsAddRefish(&opts, mergingBranch.c_str());
    defer([&opts] { free(opts.heads); });
    // ukoliko mergujemo dev sa main

    resolveHeads(&opts);
    defer([&opts] { free(opts.annotated); });

    git_merge_analysis_t analysis;
    git_merge_preference_t preference;
    check(git_merge_analysis(&analysis, &preference, _repo->_repo,
                             const_cast<const git_annotated_commit**>(opts.annotated),
                             opts.annotated_count),
          "Failed merge analysis.");

    if (analysis & GIT_MERGE_ANALYSIS_UP_TO_DATE) {
        throw std::runtime_error("Nothing to do.");
    }

    if (analysis & GIT_MERGE_ANALYSIS_UNBORN ||
        (analysis & GIT_MERGE_ANALYSIS_FASTFORWARD &&
         !(preference & GIT_MERGE_PREFERENCE_NO_FASTFORWARD))) {
        const git_oid* targetOid = git_annotated_commit_id(opts.annotated[0]);
        performFastforward(targetOid, (analysis & GIT_MERGE_ANALYSIS_UNBORN));
    } else if (analysis & GIT_MERGE_ANALYSIS_NORMAL) {
        git_merge_options merge_opts       = GIT_MERGE_OPTIONS_INIT;
        git_checkout_options checkout_opts = GIT_CHECKOUT_OPTIONS_INIT;

        merge_opts.flags      = 0;
        merge_opts.file_flags = GIT_MERGE_FILE_STYLE_DIFF3;

        checkout_opts.checkout_strategy = GIT_CHECKOUT_FORCE | GIT_CHECKOUT_ALLOW_CONFLICTS;

        if (preference & GIT_MERGE_PREFERENCE_FASTFORWARD_ONLY) {
            throw std::runtime_error("Fast-forward only option already set");
        }

        check(git_merge(_repo->_repo, const_cast<const git_annotated_commit**>(opts.annotated),
                        opts.annotated_count, &merge_opts, &checkout_opts),
              "Failed merge.");

        check(git_repository_state_cleanup(_repo->_repo), "Failed cleanup.");
    }

    // ako smo stigli do ovde onda znaci da smo zapravo uradili merge

    git_index* index;
    check(git_repository_index(&index, _repo->_repo), "Failed merge index.");
    defer([&index] { git_index_free(index); });

    if (git_index_has_conflicts(index)) {
        throw std::runtime_error("There are conflicts to be resolved.");
    }

    if (noCommit) {
        createMergeCommit(index, &opts);
    }
}

void git::Branch::resolveHeads(merge_options* opts) const {
    // TODO: !?!?
    auto** annotated = static_cast<git_annotated_commit**>(
        calloc(opts->heads_count, sizeof(git_annotated_commit*)));

    for (size_t i = 0; i < opts->heads_count; i++) {
        annotated[i] = resolveRefish(opts->heads[i]);
    }

    opts->annotated       = annotated;
    opts->annotated_count = opts->heads_count;
}

void git::Branch::performFastforward(const git_oid* targetOid, const int isUnborn) const {
    Deferer defer;

    git_index* index;
    check(git_repository_index(&index, _repo->_repo), "Failed to get repository index.");
    defer([&index] { git_index_free(index); });

    if (git_index_has_conflicts(index)) {
        throw std::runtime_error("There are conflicts to be resolved.");
    }

    git_object* target;
    check(git_object_lookup(&target, _repo->_repo, targetOid, GIT_OBJECT_COMMIT),
          "Failed to get repository object.");
    defer([&target] { git_object_free(target); });

    git_checkout_options ff_checkout_options = GIT_CHECKOUT_OPTIONS_INIT;
    ff_checkout_options.checkout_strategy    = GIT_CHECKOUT_FORCE | GIT_CHECKOUT_REMOVE_UNTRACKED;

    check(git_checkout_tree(_repo->_repo, target, &ff_checkout_options), "Failed to checkout tree");

    git_reference* target_ref;
    if (isUnborn) {
        git_reference* head_ref;
        check(git_reference_lookup(&head_ref, _repo->_repo, "HEAD"),
              "Failed to get reference to HEAD");
        defer([&head_ref] { git_reference_free(head_ref); });

        const char* symbolic_ref = git_reference_symbolic_target(head_ref);

        check(git_reference_create(&target_ref, _repo->_repo, symbolic_ref, targetOid, 0, nullptr),
              "Failed to create reference to HEAD");
        defer([&target_ref] { git_reference_free(target_ref); });

    } else {
        check(git_repository_head(&target_ref, _repo->_repo), "Failed to get reference to HEAD");
        defer([&target_ref] { git_reference_free(target_ref); });
    }

    git_reference* new_target_ref;
    check(git_reference_set_target(&new_target_ref, target_ref, targetOid, nullptr),
          "Failed to set target to HEAD");
    defer([&new_target_ref] { git_reference_free(new_target_ref); });
}

git_annotated_commit* git::Branch::resolveRefish(const char* refish) const {
    int err = 0;

    git_reference* ref;
    err = git_reference_dwim(&ref, _repo->_repo, refish);
    if (err == GIT_OK) {
        git_annotated_commit* commit;
        git_annotated_commit_from_ref(&commit, _repo->_repo, ref);
        git_reference_free(ref);
        return commit;
    }

    git_object* obj;
    err = git_revparse_single(&obj, _repo->_repo, refish);
    if (err == GIT_OK) {
        git_annotated_commit* commit;
        check(git_annotated_commit_lookup(&commit, _repo->_repo, git_object_id(obj)),
              "Failed to lookup annotated commit");
        git_object_free(obj);
        return commit;
    }

    throw std::runtime_error("Failed to resolve refish");
}

void git::Branch::createMergeCommit(git_index* index, const merge_options* opts) const {
    Deferer defer;

    git_reference* head_ref;
    check(git_repository_head(&head_ref, _repo->_repo), "Failed to retrieve HEAD");
    defer([&head_ref] { git_reference_free(head_ref); });

    git_annotated_commit* merge_commit = resolveRefish(opts->heads[0]);
    defer([&merge_commit] { git_annotated_commit_free(merge_commit); });

    git_reference* merge_ref;
    check(git_reference_dwim(&merge_ref, _repo->_repo, opts->heads[0]), "Failed to resolve HEAD");
    defer([&merge_ref] { git_reference_free(merge_ref); });

    git_signature* sign;
    const auto author = _repo->getAuthor();
    check(git_signature_now(&sign, author.getName().c_str(), author.getEmail().c_str()),
          "Failed to retrieve signature");
    defer([&sign] { git_signature_free(sign); });

    const char* msg_target;
    check(git_branch_name(&msg_target, merge_ref), "Failed to resolve HEAD");
    const auto msg = std::format("Merge branch '{}'", msg_target);

    auto parents = std::unique_ptr<git_commit*[]>(new git_commit*[opts->annotated_count + 1]);
    check(git_reference_peel(reinterpret_cast<git_object**>(&parents[0]), head_ref,
                             GIT_OBJECT_COMMIT),
          "Failed to retrieve HEAD");

    for (size_t i = 0; i < opts->annotated_count; i++) {
        if (git_commit_lookup(&parents[i + 1], _repo->_repo,
                              git_annotated_commit_id(opts->annotated[i]))) {
            throw std::runtime_error("Failed to retrieve HEAD");
        }
    }

    git_oid tree_oid;
    check(git_index_write_tree(&tree_oid, index), "Failed to write tree");

    git_tree* tree;
    check(git_tree_lookup(&tree, _repo->_repo, &tree_oid), "Failed to lookup tree");
    defer([&tree] { git_tree_free(tree); });

    git_oid commit_oid;
    check(git_commit_create(&commit_oid, _repo->_repo, git_reference_name(head_ref), sign, sign,
                            nullptr, msg.c_str(), tree, opts->annotated_count + 1,
                            const_cast<const git_commit**>(parents.get())),
          "Failed to create commit");
}

void git::Branch::rebase(const Branch* targetBranch) const {
    Deferer defer;

    git_annotated_commit* asrcCommit = resolveRefish(getLastCommit()->getHash().c_str());
    defer([&asrcCommit] { git_annotated_commit_free(asrcCommit); });

    git_annotated_commit* atargetCommit =
        resolveRefish(targetBranch->_lastCommit->getHash().c_str());
    defer([&atargetCommit] { git_annotated_commit_free(atargetCommit); });

    git_rebase_options rbOpts;
    check(git_rebase_options_init(&rbOpts, GIT_REBASE_OPTIONS_VERSION),
          "Failed initializing rebase opts");
    rbOpts.inmemory = false;

    git_rebase* rb;
    check(git_rebase_init(&rb, _repo->_repo, asrcCommit, nullptr, atargetCommit, &rbOpts),
          "Failed initializing rebase");
    defer([&rb] { git_rebase_free(rb); });

    git_signature* signature;
    const auto author = _repo->getAuthor();
    check(git_signature_now(&signature, author.getName().c_str(), author.getEmail().c_str()),
          "Failed to create signature");
    defer([&signature] { git_signature_free(signature); });

    git_oid final_commit_id;
    git_rebase_operation* op;
    while (git_rebase_next(&op, rb) == GIT_OK) {
        git_index* index;
        check(git_repository_index(&index, _repo->_repo), "Failed to get repository index");
        defer([&index] { git_index_free(index); });
        if (git_index_has_conflicts(index)) {
            throw std::runtime_error("Rebase conflicts detected");
        }

        check(git_index_write(index), "Failed to write index");
        check(git_rebase_commit(&final_commit_id, rb, nullptr, signature, nullptr, nullptr),
              "Failed to create rebase commit");
    }
    check(git_rebase_finish(rb, signature), "Failed to finish rebase");

    git_reference* branch_ref;
    const auto branch_name = "refs/heads/" + getName();
    check(git_reference_create(&branch_ref, _repo->_repo, branch_name.c_str(), &final_commit_id,
                               true, "rebase: updating branch reference"),
          "Failed to update branch reference");
    defer([&branch_ref] { git_reference_free(branch_ref); });

    check(git_repository_set_head(_repo->_repo, branch_name.c_str()), "Failed to update HEAD");
}
