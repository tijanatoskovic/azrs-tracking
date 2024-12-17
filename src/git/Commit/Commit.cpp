#include "Commit.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <stdexcept>

#include "git/git.hpp"
bool git::Commit::Comparator::operator()(const Commit *lhs, const Commit *rhs) const {
    return *lhs < *rhs;
}

git::Commit::Commit(git_commit *commit, Repository *repo) : _commit(commit), _repo(repo) {
    if (_commit == nullptr) {
        throw std::invalid_argument("Error! Commit pointer cannot be null.");
    }
}

bool git::Commit::operator<(const Commit &other) const {
    const std::chrono::system_clock::time_point timestamp      = getTimestamp();
    const std::chrono::system_clock::time_point otherTimestamp = other.getTimestamp();

    return timestamp < otherTimestamp;
}

git::Commit::~Commit() {
    git_commit_free(_commit);
}

std::string git::Commit::getHash() const {
    return getHash(_commit);
}

git::Commit *git::Commit::create(git_commit *commit, Repository *repo) {
    const std::string _hash = getHash(commit);
    auto &commits           = repo->getCommits();

    if (commits.contains(_hash)) {
        git_commit_free(commit);
        return commits[_hash].get();
    }

    auto *newCommit = new Commit(commit, repo);
    commits[_hash]  = std::unique_ptr<Commit>(newCommit);

    size_t parentCount = git_commit_parentcount(commit);
    for (size_t i = 0; i < parentCount; ++i) {
        git_commit *parent = nullptr;
        check(git_commit_parent(&parent, commit, i), "Failed to get parent commit");

        auto parentCommit = create(parent, repo);
        newCommit->_parents.insert(parentCommit);
        parentCommit->_children.insert(newCommit);
    }

    return newCommit;
}

std::string git::Commit::getHash(const git_commit *commit) {
    std::array<char, GIT_OID_HEXSZ + 1> oidStr{};
    git_oid_tostr(oidStr.data(), sizeof(oidStr), git_commit_id(commit));

    return {oidStr.data()};
}

git::Commit::set git::Commit::getChildren() const {
    return _children;
}

git::Commit::set git::Commit::getParents() const {
    return _parents;
}

std::chrono::system_clock::time_point git::Commit::getTimestamp() const {
    git_time_t time = git_commit_time(_commit);
    return std::chrono::system_clock::from_time_t(time);
}

git::Author git::Commit::getAuthor() const {
    const git_signature *author = git_commit_author(_commit);
    return {author->name, author->email};
}

std::string git::Commit::getMessage() const {
    return {git_commit_message(_commit)};
}

void git::Commit::amend(const Author &author, const std::string &msg) const {
    Deferer defer;

    git_signature *signature;
    check(git_signature_new(&signature, author.getName().c_str(), author.getEmail().c_str(),
                            time(nullptr), 0),
          "Error! Failed to create a new author");
    defer([&signature] { git_signature_free(signature); });

    // TODO: Kada budemo imali podesavanja, treba voditi racuna da amendovan komit mozda ima
    // novog autora

    git_oid oid;
    git_tree *tree = nullptr;
    check(git_commit_amend(&oid, _commit, "HEAD", signature, signature, "UTF-8", msg.c_str(), tree),
          "Error! Failed to amend");
    defer([&tree] { git_tree_free(tree); });
}

void git::Commit::setHead() const {
    Deferer defer;

    git_reference *current_head = nullptr;

    // oslobadjanje starog heada
    if (git_repository_head(&current_head, _repo->_repo) == GIT_OK) {
        git_reference_free(current_head);
    }

    // postavljanje novog heada
    git_oid commit_oid;
    check(git_oid_fromstr(&commit_oid, getHash(_commit).c_str()), "Invalid commit hash format");

    // provera statusa radnog direktorijuma i staging area
    git_status_options status_opts = GIT_STATUS_OPTIONS_INIT;
    status_opts.show               = GIT_STATUS_SHOW_INDEX_AND_WORKDIR;
    status_opts.flags              = GIT_STATUS_OPT_INCLUDE_UNTRACKED;

    git_status_list *status_list = nullptr;
    check(git_status_list_new(&status_list, _repo->_repo, &status_opts),
          "Failed to get status list");

    size_t changes_count = git_status_list_entrycount(status_list);

    if (changes_count > 0) {
        const std::string error_message = "Cannot set HEAD: You have " +
                                          std::to_string(changes_count) +
                                          " uncommitted changes. Please commit or stash them.\n";
        git_status_list_free(status_list);
        throw std::runtime_error(error_message);
    }

    git_status_list_free(status_list);

    check(git_repository_set_head_detached(_repo->_repo, &commit_oid),
          "Could not set HEAD target commit");

    // checkout opcije
    git_checkout_options opts = GIT_CHECKOUT_OPTIONS_INIT;
    opts.checkout_strategy =
        GIT_CHECKOUT_FORCE | GIT_CHECKOUT_REMOVE_UNTRACKED | GIT_CHECKOUT_UPDATE_SUBMODULES;

    check(git_checkout_head(_repo->_repo, &opts), "Could not checkout HEAD to target commit");

    // dodatna provera da li je head pravilno postavljen
    git_reference *new_head = nullptr;
    check(git_repository_head(&new_head, _repo->_repo), "Could not verify new HEAD");
    defer([&new_head] { git_reference_free(new_head); });
}
std::string git::Commit::getBranch() const {
    Deferer defer;
    git_reference *branch = nullptr;
    const char *foundBranch = nullptr;
    git_commit *branchCommit = nullptr;
    git_branch_iterator *iter = nullptr;
    bool found = false;
    git_branch_t branchType = GIT_BRANCH_LOCAL;

    check(git_branch_iterator_new(&iter, _repo->_repo, GIT_BRANCH_LOCAL), "Failed to create branch iterator");
    defer([&iter]() { git_branch_iterator_free(iter); });

    while (git_branch_next(&branch, &branchType, iter) == 0) {
        check(git_commit_lookup(&branchCommit, _repo->_repo, git_reference_target(branch)), "Failed to lookup commit for branch");
        while (branchCommit != nullptr) {
            if (git_commit_id(branchCommit) == git_commit_id(_commit)) {
                found = true;
                break;
            }
            git_commit *parentCommit = nullptr;
            if (git_commit_parent(&parentCommit, branchCommit, 0) == 0) {
                branchCommit = parentCommit;
            } else {
                break;
            }
        }
        if (found) {
            foundBranch = git_reference_name(branch);
            break;
        }
    }
    defer([&branchCommit] () { git_commit_free(branchCommit); });
    defer([&branch]() { git_reference_free(branch);});
    return {foundBranch};
}
void git::Commit::revert(const Author &author) const {
    Deferer defer;
    git_oid treeOid;
    git_tree* revertTree = nullptr;
    git_index *index = nullptr;
    git_signature *signature = nullptr;
    git_commit *headCommit = nullptr;
    git_commit *revertCommit = _commit;
    git_commit *parentCommit = nullptr;

    git_reference *head = nullptr;
    check(git_repository_head(&head, _repo->_repo), "Failed to retrieve HEAD");
    defer([&head]() { git_reference_free(head); });

    git_object *headObject = nullptr;
    check(git_reference_peel(&headObject, head, GIT_OBJECT_COMMIT), "Failed to peel HEAD");
    headCommit = reinterpret_cast<git_commit *>(headObject);
    defer([&headCommit]() { git_commit_free(headCommit); });

    check(git_repository_index(&index, _repo->_repo), "Failed to retrieve the index of the repository.");
    defer([&index]() { git_index_free(index); });
    // if headCommit and revertCommit aren't on the same branch but share a merge commit (their branches are merged) its ok not to checkout to the branch where commit for revert is.
    // if however branch isn't merged to the currently active branch then the checkout is needed.

    std::string revertBranchName = getBranch();
    std::string activeBranchName = git_reference_name(head);

    if (!Branch::isMerged(activeBranchName, revertBranchName, _repo)) {
        throw std::runtime_error("Error: The commit to revert is on the branch that isn't merged with the currently active branch. Please checkout the branch containing the commit first.");
    }

    unsigned int parentCount = git_commit_parentcount(revertCommit);
    unsigned int mainline = 0;
    if (parentCount > 1) {
        check(git_commit_parent(&parentCommit, revertCommit, 0), "Failed to find first parent of merge commit.");
        mainline = 1;
    }

    git_index* revertIndex = nullptr;
    check(git_revert_commit(&revertIndex, _repo->_repo, revertCommit, mainline ? parentCommit: headCommit, mainline, nullptr), "Failed to revert commit.");
    defer([&revertIndex]() { git_index_free(revertIndex); });

    check(git_index_clear(index), "Failed to clear repository index");

    size_t entryCount = git_index_entrycount(revertIndex);
    for (size_t i = 0; i < entryCount; ++i) {
        const git_index_entry *entry = git_index_get_byindex(revertIndex, i);
        check(git_index_add(index, entry), "Failed to add entry to repository index");
        check(git_index_has_conflicts(index), "Conflict detected. Could not perform revert.");
    }

    check(git_index_write(index), "Failed to write repository index");

    check(git_index_write_tree(&treeOid, index), "Failed to write tree");

    check(git_tree_lookup(&revertTree, _repo->_repo, &treeOid), "Failed to retrieve the revert tree");
    defer([&revertTree]() { git_tree_free(revertTree); });

    check(git_signature_now(&signature, author.getName().c_str(), author.getEmail().c_str()), "Failed to create signature");

    std::string commitMessage = "Revert " + getMessage();

    git_oid commitId;
    const git_commit *parents[] = { headCommit };
    check(git_commit_create(&commitId, _repo->_repo, "HEAD", signature, signature,
                            nullptr, commitMessage.c_str(), revertTree, 1, parents), "Failed to create new commit.");

    git_checkout_options checkout_opts = GIT_CHECKOUT_OPTIONS_INIT;
    checkout_opts.checkout_strategy = GIT_CHECKOUT_FORCE | GIT_CHECKOUT_RECREATE_MISSING | GIT_CHECKOUT_REMOVE_UNTRACKED;
    check(git_checkout_tree(_repo->_repo, reinterpret_cast<git_object*>(revertTree), &checkout_opts), "Failed to checkout updated tree to working directory");

}

git::Repository *git::Commit::getRepository() const {
    return _repo;
}
