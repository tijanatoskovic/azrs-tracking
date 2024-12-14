#include "Repository.hpp"

#include <iostream>
#include <ranges>
#include <stdexcept>

#include "git/git.hpp"

git::Repository::Repository(const std::string &path)
    : _dir(path, this), _initialCommit(nullptr), _author() {
    Deferer defer;
    check(git_repository_open(&_repo, path.c_str()), "Failed to open a repository");

    _branches = Branch::getAllBranches(this);

    for (const auto &commit : _allCommits | std::views::values) {
        if (commit->getParents().empty()) {
            _initialCommit = commit.get();
            break;
        }
    }

    updateFileStatus();

    git_config *config = nullptr;
    check(git_repository_config_snapshot(&config, _repo), "Failed to read repository config");
    defer([&config] { git_config_free(config); });

    const char *name;
    check(git_config_get_string(&name, config, "user.name"), "Failed to read user name");

    const char *email;
    check(git_config_get_string(&email, config, "user.email"), "Failed to read email");

    _author = Author({name}, {email});
}

git::Repository::Repository(Repository &&other) noexcept
    : _dir(std::move(other._dir)),
      _branches(std::move(other._branches)),
      _initialCommit(other._initialCommit),
      _allCommits(std::move(other._allCommits)),
      _author(std::move(other._author)) {
    _repo = other._repo;
}

git::Repository::~Repository() {
    git_repository_free(_repo);
}

git::Repository &git::Repository::operator=(Repository &&other) noexcept {
    if (this == &other) {
        return *this;
    }

    Repository temp(std::move(other));
    std::swap(_repo, temp._repo);
    std::swap(_initialCommit, temp._initialCommit);
    std::swap(_branches, temp._branches);
    std::swap(_dir, temp._dir);
    std::swap(_allCommits, temp._allCommits);

    return *this;
}

std::string git::Repository::cloneRepository(const std::string &url, const std::string &path) {
    git_repository *repo = nullptr;
    check(git_clone(&repo, url.c_str(), path.c_str(), nullptr), "Failed to clone the repository");

    git_repository_free(repo);
    return path;
}

std::string git::Repository::newRepository(const std::string &path) {
    git_repository *repo = nullptr;
    check(git_repository_init(&repo, path.c_str(), 0), "Failed to initialize a repository");

    git_repository_free(repo);
    return path;
}

void git::Repository::commit(const std::string &message, const Author &author) {
    Deferer defer;

    git_index *index = nullptr;
    check(git_repository_index(&index, _repo), "Failed to retrieve the index of a repository.");
    defer([&index] { git_index_free(index); });

    git_oid treeId;
    check(git_index_write_tree(&treeId, index), "Failed to write the index of the repository.");

    git_tree *tree = nullptr;
    check(git_tree_lookup(&tree, _repo, &treeId), "Failed to retrieve the index of a repository.");
    defer([&tree] { git_tree_free(tree); });

    git_signature *signature = nullptr;
    check(git_signature_new(&signature, author.getName().c_str(), author.getEmail().c_str(),
                            time(nullptr), 0),
          "Failed to create a signature");
    defer([&signature] { git_signature_free(signature); });

    git_reference *headReference = nullptr;
    check(git_repository_head(&headReference, _repo), "Error retrieving HEAD");
    defer([&headReference] { git_reference_free(headReference); });

    git_object *headCommit = nullptr;
    check(git_reference_peel(&headCommit, headReference, GIT_OBJECT_COMMIT), "Error peeling HEAD");

    auto parent = reinterpret_cast<git_commit *>(headCommit);
    defer([&parent] { git_commit_free(parent); });

    git_status_list *statusList;
    check(git_status_list_new(&statusList, _repo, nullptr), "Failed to get status list");
    defer([&statusList] { git_status_list_free(statusList); });

    if (git_status_list_entrycount(statusList) == 0) {
        throw std::runtime_error("No staged changes to commit.");
    }

    git_oid commitId;
    check(git_commit_create_v(&commitId, _repo, std::string("HEAD").c_str(), signature, signature,
                              nullptr, message.c_str(), tree, parent ? 1 : 0, parent),
          "Error commiting changes");

    _branches = Branch::getAllBranches(this);
}

void git::Repository::addBranch(const std::string &branchName) {
    Deferer defer;

    git_reference *head = nullptr;
    check(git_repository_head(&head, _repo), "Failed to retrieve HEAD");
    defer([&head] { git_reference_free(head); });

    git_object *lastObjectOnCurrentBranch = nullptr;
    check(git_reference_peel(&lastObjectOnCurrentBranch, head, GIT_OBJECT_COMMIT),
          "Error finding last commit on current branch.");

    auto lastCommit = reinterpret_cast<git_commit *>(lastObjectOnCurrentBranch);
    defer([&lastCommit] { git_commit_free(lastCommit); });

    git_reference *branch = nullptr;
    check(git_branch_create(&branch, _repo, branchName.c_str(), lastCommit, 0),
          "Failed to create new branch");
    defer([&branch] { git_reference_free(branch); });

    _branches = Branch::getAllBranches(this);
}

const git::Directory &git::Repository::getDirectory() const {
    return this->_dir;
}

const std::vector<std::unique_ptr<git::Branch>> &git::Repository::getBranches() const {
    return _branches;
}

const git::Author &git::Repository::getAuthor() const {
    return _author;
}

git::Commit *git::Repository::getInitialCommit() const {
    return _initialCommit;
}

void git::Repository::updateFileStatus() {
    Deferer defer;

    _statuses.clear();

    git_status_options opts = GIT_STATUS_OPTIONS_INIT;
    opts.show               = GIT_STATUS_SHOW_INDEX_AND_WORKDIR;
    opts.flags              = GIT_STATUS_OPT_INCLUDE_UNTRACKED | GIT_STATUS_OPT_INCLUDE_IGNORED;

    git_status_list *statusList;
    check(git_status_list_new(&statusList, _repo, &opts), "Error initializing status list");
    defer([&statusList] { git_status_list_free(statusList); });

    const size_t count = git_status_list_entrycount(statusList);
    for (size_t i = 0; i < count; ++i) {
        if (const git_status_entry *entry = git_status_byindex(statusList, i)) {
            const char *path = entry->head_to_index ? entry->head_to_index->new_file.path
                                                    : entry->index_to_workdir->new_file.path;
            auto canonical   = std::filesystem::canonical(getDirectory().getPath() + "/" + path);
            const unsigned status = entry->status;

            constexpr unsigned ADDED = GIT_STATUS_INDEX_NEW | GIT_STATUS_INDEX_MODIFIED |
                                       GIT_STATUS_INDEX_DELETED | GIT_STATUS_INDEX_RENAMED |
                                       GIT_STATUS_INDEX_TYPECHANGE;

            constexpr unsigned MODIFIED = GIT_STATUS_WT_NEW | GIT_STATUS_WT_MODIFIED |
                                          GIT_STATUS_WT_DELETED | GIT_STATUS_WT_TYPECHANGE |
                                          GIT_STATUS_WT_RENAMED | GIT_STATUS_WT_UNREADABLE |
                                          GIT_STATUS_CONFLICTED;

            if (status & MODIFIED) {
                _statuses[canonical] = File::Status::MODIFIED;
            } else if (status & ADDED) {
                _statuses[canonical] = File::Status::ADDED;
            } else if (status & GIT_STATUS_IGNORED) {
                _statuses[canonical] = File::Status::IGNORED;
            } else {
                _statuses[canonical] = File::Status::CURRENT;
            }
        }
    }
}

std::map<std::string, std::unique_ptr<git::Commit>> &git::Repository::getCommits() {
    return _allCommits;
}

std::map<std::string, git::File::Status> git::Repository::getFileStatus() const {
    return _statuses;
}

git::Commit *git::Repository::findCommitByOid(const std::string &oid) const {
    if (const auto it = _allCommits.find(oid); it != _allCommits.end()) {
        return it->second.get();
    }

    return nullptr;
}

// git::Commit *git::Repository::findCurrentHead() {
//     // Deferer defer;
//     //  Get the current HEAD reference
//     git_reference *headRef;
//     if (_repo != nullptr) {
//         // check(git_repository_head(&headRef, _repo), "Failed to get repository HEAD");
//         int err = git_repository_head(&headRef, _repo);
//         if (err != 0) {
//             std::cout << "sve uzs";
//         }
//         // defer([&headRef]() { git_reference_free(headRef); });
//         //  git_reference_free(headRef);
//     }
//
//     // Determine if HEAD points to a branch or a specific commit
//     git_object *headObj;
//     // check(git_reference_peel(&headObj, headRef, GIT_OBJECT_COMMIT), "Failed to peel HEAD
//     // reference");
//     int err = git_reference_peel(&headObj, headRef, GIT_OBJECT_COMMIT);
//     if (err != 0) {
//         std::cout << "sve uzs";
//     }
//     // defer([&headObj]() { git_object_free(headObj); });
//     git_object_free(headObj);
//     Commit *currentHead = nullptr;
//
//     // If HEAD points to a branch
//     if (git_reference_is_branch(headRef)) {
//         // Get the commit pointed to by the branch
//         git_commit *commit;
//         // check(git_reference_peel((git_object**)&commit, headRef, GIT_OBJECT_COMMIT), "Failed
//         to
//         // get commit from branch");
//         int err = git_reference_peel((git_object **)&commit, headRef, GIT_OBJECT_COMMIT);
//         if (err != 0) {
//             std::cout << "sve uzs";
//         }
//         // defer([&commit]() { git_commit_free(commit); });
//         git_commit_free(_commit);
//
//         // Find the corresponding Commit object
//
//         const git_oid *oid = git_commit_id(commit);
//         if (err != 0) {
//             std::cout << "sve uzs";
//         }
//         char oid_str[41];
//
//         git_oid_tostr(oid_str, sizeof(oid_str), oid);
//
//         // Sada koristi oid_str kao std::string
//         std::cout << oid_str << " ";
//
//         std::string oidString(oid_str);
//         std::cout << oidString << " ";
//
//         currentHead = findCommitByOid(oidString);
//         git_reference_free(headRef);
//     }
//     // If HEAD points to a specific commit
//     else {
//         // Find the corresponding Commit object
//         currentHead = findCommitByOid(git_oid_tostr_s(git_object_id(headObj)));
//     }
//
//     return currentHead;
// }

git::Commit *git::Repository::findCurrentHead() const {
    if (_repo == nullptr) {
        std::cerr << "Repository is null" << std::endl;
        return nullptr;
    }

    git_reference *headRef = nullptr;
    if (git_repository_head(&headRef, _repo) != 0) {
        const git_error *error = git_error_last();
        std::cerr << "Failed to get repository HEAD: " << (error ? error->message : "Unknown error")
                  << std::endl;
        return nullptr;
    }

    git_object *headObj = nullptr;
    if (git_reference_peel(&headObj, headRef, GIT_OBJECT_COMMIT) != 0) {
        const git_error *error = git_error_last();
        std::cerr << "Failed to peel HEAD reference: " << (error ? error->message : "Unknown error")
                  << std::endl;
        git_reference_free(headRef);
        return nullptr;
    }

    Commit *currentHead = nullptr;

    if (git_reference_is_branch(headRef)) {
        git_commit *commit = nullptr;
        if (git_reference_peel(reinterpret_cast<git_object **>(&commit), headRef,
                               GIT_OBJECT_COMMIT) != 0) {
            const git_error *error = git_error_last();
            std::cerr << "Failed to get commit from branch: "
                      << (error ? error->message : "Unknown error") << std::endl;
        } else {
            const git_oid *oid = git_commit_id(commit);
            char oid_str[GIT_OID_HEXSZ + 1];
            git_oid_tostr(oid_str, sizeof(oid_str), oid);
            currentHead = findCommitByOid(std::string(oid_str));
            git_commit_free(commit);
        }
    } else {
        const git_oid *oid = git_object_id(headObj);
        currentHead        = findCommitByOid(std::string(git_oid_tostr_s(oid)));
    }

    git_object_free(headObj);
    git_reference_free(headRef);

    return currentHead;
}
