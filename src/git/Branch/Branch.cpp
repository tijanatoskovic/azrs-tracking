#include "Branch.hpp"

#include <cassert>
#include <cstring>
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

    // izvrsiti checkout
    git_object* target_tree = nullptr;
    check(git_reference_peel(&target_tree, _branch, GIT_OBJECT_TREE),
          "Failed to peel reference to tree");
    check(git_checkout_tree(_repo->_repo, target_tree, &opts), "Checkout failed");
    git_object_free(target_tree);

    // azurirati head na ciljnu granu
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

static void mergeOptsInit(git::Branch::merge_options* opts) {
    memset(opts, 0, sizeof(*opts));

    opts->heads           = nullptr;
    opts->heads_count     = 0;
    opts->annotated       = nullptr;
    opts->annotated_count = 0;
}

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
    merge_options opts;

    mergeOptsInit(&opts);

    int state = git_repository_state(_repo->_repo);
    if (state != GIT_REPOSITORY_STATE_NONE) {
        throw std::invalid_argument("Git repository state not supported.");
    }

    // TODO: Napomena za UI tim, ovde treba da se ubaci
    optsAddRefish(&opts, mergingBranch.c_str());
    // ukoliko mergujemo dev sa main

    resolveHeads(&opts);

    git_merge_analysis_t analysis;
    git_merge_preference_t preference;
    int err = git_merge_analysis(&analysis, &preference, _repo->_repo,
                                 const_cast<const git_annotated_commit**>(opts.annotated),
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
    } else if (analysis & GIT_MERGE_ANALYSIS_NORMAL) {
        git_merge_options merge_opts       = GIT_MERGE_OPTIONS_INIT;
        git_checkout_options checkout_opts = GIT_CHECKOUT_OPTIONS_INIT;

        merge_opts.flags      = 0;
        merge_opts.file_flags = GIT_MERGE_FILE_STYLE_DIFF3;

        checkout_opts.checkout_strategy = GIT_CHECKOUT_FORCE | GIT_CHECKOUT_ALLOW_CONFLICTS;

        if (preference & GIT_MERGE_PREFERENCE_FASTFORWARD_ONLY) {
            throw std::invalid_argument("FastForward only option already set");
        }

        err = git_merge(_repo->_repo, const_cast<const git_annotated_commit**>(opts.annotated),
                        opts.annotated_count, &merge_opts, &checkout_opts);
        checkError(err, "merge options failed");
    }

    // ako smo stigli do ovde onda znaci da smo zapravo uradili merge

    git_index* index;
    err = git_repository_index(&index, _repo->_repo);
    checkError(err, "Git repository index failed");

    if (git_index_has_conflicts(index)) {
        outputConflicts(index);
        checkError(0, "Conflicting indexes failed");
    } else if (noCommit) {
        createMergeCommit(index, &opts);
    }

    free(opts.heads);
    free(opts.annotated);
    git_index_free(index);
}

void git::Branch::resolveHeads(merge_options* opts) const {
    auto** annotated = static_cast<git_annotated_commit**>(
        calloc(opts->heads_count, sizeof(git_annotated_commit*)));
    size_t annotated_count = 0;
    int err                = 0;

    for (size_t i = 0; i < opts->heads_count; i++) {
        err = resolveRefish(&annotated[annotated_count++], opts->heads[i]);
        if (err != 0) {
            fprintf(stderr, "failed to resolve refish %s: %s\n", opts->heads[i],
                    git_error_last()->message);
            annotated_count--;
        }
    }

    if (annotated_count != opts->heads_count) {
        throw std::invalid_argument("Failed to resolve refish refish count");
    }

    opts->annotated       = annotated;
    opts->annotated_count = annotated_count;
}

void git::Branch::performFastforward(const git_oid* targetOid, const int isUnborn) const {
    git_checkout_options ff_checkout_options = GIT_CHECKOUT_OPTIONS_INIT;
    git_reference* target_ref;
    git_reference* new_target_ref;
    git_object* target = nullptr;
    git_index* index   = nullptr;
    int err            = 0;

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
        git_reference* head_ref;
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

int git::Branch::resolveRefish(git_annotated_commit** commit, const char* refish) const {
    git_reference* ref;
    git_object* obj;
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

void git::Branch::createMergeCommit(git_index* index,
                                    const merge_options* opts) const {
    git_oid tree_oid, commit_oid;
    git_tree* tree                     = nullptr;
    git_signature* sign                = nullptr;
    git_annotated_commit* merge_commit = nullptr;
    git_reference* merge_ref           = nullptr;
    git_reference* head_ref            = nullptr;

    constexpr const char* MERGE_COMMIT_MSG = "Merge %s '%s'";

    auto parents = std::unique_ptr<git_commit*[]>(new git_commit*[opts->annotated_count + 1]);

    const char* msg_target = nullptr;
    size_t msglen          = 0;

    int err = git_repository_head(&head_ref, _repo->_repo);
    checkError(err, "failed to get repo HEAD");

    if (resolveRefish(&merge_commit, opts->heads[0])) {
        throw std::runtime_error("Failed to resolve HEAD");
    }

    err = git_reference_dwim(&merge_ref, _repo->_repo, opts->heads[0]);
    checkError(err, "failed to DWIM reference");

    // potpis za merge commit
    git_config* config = nullptr;
    git_config_entry* entry_name = nullptr;
    git_config_entry* entry_email = nullptr;
    const char* name   = nullptr;
    const char* email  = nullptr;

    checkError(git_repository_config(&config, _repo->_repo), "failed to open repo config");

    checkError(git_config_get_entry(&entry_name, config, "user.name"), "failed to get user.name");
    name = entry_name->value;

    checkError(git_config_get_entry(&entry_email, config, "user.email"), "failed to get user.email");
    email = entry_email->value;

    checkError(git_signature_now(&sign, name, email), "failed to create signature");

    git_config_entry_free(entry_name);
    git_config_entry_free(entry_email);
    git_config_free(config);

    if (merge_ref != nullptr) {
        checkError(git_branch_name(&msg_target, merge_ref),
                   "failed to get branch name of merged ref");
    } else {
        msg_target = git_oid_tostr_s(git_annotated_commit_id(merge_commit));
    }

    msglen =
        snprintf(nullptr, 0, MERGE_COMMIT_MSG, (merge_ref ? "branch" : "commit"), msg_target) + 1;
    auto msg = std::unique_ptr<char[]>(new char[msglen]);
    err      = snprintf(msg.get(), msglen, MERGE_COMMIT_MSG, (merge_ref ? "branch" : "commit"),
                        msg_target);
    if (err < 0) {
        throw std::runtime_error("Failed to generate commit message");
    }

    err = git_reference_peel(reinterpret_cast<git_object**>(&parents[0]), head_ref,
                             GIT_OBJECT_COMMIT);
    checkError(err, "failed to peel head reference");

    for (size_t i = 0; i < opts->annotated_count; i++) {
        checkError(git_commit_lookup(&parents[i + 1], _repo->_repo,
                                     git_annotated_commit_id(opts->annotated[i])),
                   "failed to lookup commit");
    }

    checkError(git_index_write_tree(&tree_oid, index), "failed to write merged tree");
    checkError(git_tree_lookup(&tree, _repo->_repo, &tree_oid), "failed to lookup tree");

    err = git_commit_create(&commit_oid, _repo->_repo, git_reference_name(head_ref), sign, sign,
                            nullptr, msg.get(), tree, opts->annotated_count + 1,
                            const_cast<const git_commit**>(parents.get()));
    checkError(err, "failed to create commit");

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

void git::Branch::rebase(git::Branch *targetBranch) {

    Deferer defer;
    git_rebase *rb = nullptr;
    git_annotated_commit *asrcCommit = nullptr, *atargetCommit = nullptr;
    git_signature *signature = nullptr;
    git_index* index = nullptr;
    git_rebase_options rbOpts;

    git_config* config = nullptr;
    git_config_entry* entry_name = nullptr;
    git_config_entry* entry_email = nullptr;
    const char* name   = nullptr;
    const char* email  = nullptr;

    Repository *repo = getRepository();

    defer([&]() {
        if (asrcCommit) git_annotated_commit_free(asrcCommit);
        if (atargetCommit) git_annotated_commit_free(atargetCommit);
        if (signature) git_signature_free(signature);
        if (rb) git_rebase_free(rb);
        if (index) git_index_free(index);
        if (entry_name) git_config_entry_free(entry_name);
        if (entry_email) git_config_entry_free(entry_email);
        if(config) git_config_free(config);
    });

    Commit *srcCommit = getLastCommit();
    check(resolveRefish(&asrcCommit, srcCommit->getHash().c_str()), "Failed to resolve source");

    Commit *targetCommit = targetBranch->_lastCommit;
    check(resolveRefish(&atargetCommit, targetCommit->getHash().c_str()), "Failed to resolve target");

    check(git_rebase_options_init(&rbOpts, GIT_REBASE_OPTIONS_VERSION), "Failed initializing rebase opts");
    rbOpts.inmemory = false;

    int result = git_rebase_init(&rb, repo->_repo, asrcCommit, nullptr, atargetCommit, &rbOpts);
    if (result < 0) {
        throw std::runtime_error("Failed initializing rebase");
    }
    
    check(git_repository_config(&config, _repo->_repo), "Failed to open repo config");
    check(git_config_get_entry(&entry_name, config, "user.name"), "Failed to get user.name");
    name = entry_name->value;
    check(git_config_get_entry(&entry_email, config, "user.email"), "Failed to get user.email");
    email = entry_email->value;
    check(git_signature_now(&signature, name, email), "Failed to create signature");

    git_oid final_commit_id;
    git_rebase_operation *op = nullptr;
    while (git_rebase_next(&op, rb) == 0) {
        index = nullptr;
        check(git_repository_index(&index, repo->_repo),"Failed to get repository index");
        if (git_index_has_conflicts(index)) {
            git_index_free(index);
            throw std::runtime_error("Rebase conflicts detected");
        }

        check(git_index_write(index), "Failed to write index");
        check(git_rebase_commit(&final_commit_id, rb, nullptr, signature, nullptr, nullptr),"Failed to create rebase commit");
    }
    check(git_rebase_finish(rb, signature), "Failed to finish rebase");

    git_reference *branch_ref = nullptr;
    std::string branch_name = "refs/heads/" + getBranchName();
    int error = git_reference_create(&branch_ref, repo->_repo,branch_name.c_str(),&final_commit_id,true,"rebase: updating branch reference");
    if (error < 0) {
        throw std::runtime_error("Failed to update branch reference");
    }
    if (branch_ref) git_reference_free(branch_ref);


    check(git_repository_set_head(repo->_repo, branch_name.c_str()),"Failed to update HEAD");
}