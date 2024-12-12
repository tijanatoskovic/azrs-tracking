#include "Repository.hpp"

#include <iostream>
#include <stdexcept>

git::Repository::Repository(const std::string &path) : _dir(path, this) {
    if (git_repository_open(&_repo, path.c_str()) != 0) {
        throw std::runtime_error("Error! Failed to open a repository on path: " + path);
    }

    _branches = Branch::getAllBranches(this);

    updateFileStatus();
}

git::Repository::Repository(Repository &&other) noexcept
    : _repo(std::move(other._repo)),
      _dir(std::move(other._dir)),
      _branches(std::move(other._branches)),
      _initialCommit(std::move(other._initialCommit)),
      _allCommits(std::move(other._allCommits)) {}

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

    if (git_clone(&repo, url.c_str(), path.c_str(), nullptr) != 0) {
        throw std::runtime_error("Error! Failed to clone a repository from URL: " + url);
    }

    git_repository_free(repo);

    return path;
}

std::string git::Repository::newRepository(const std::string &path) {
    git_repository *repo = nullptr;

    if (git_repository_init(&repo, path.c_str(), 0) != 0) {
        throw std::runtime_error("Error! Failed to initialize a repository on path: " + path);
    }

    git_repository_free(repo);

    return path;
}

void git::Repository::commit(const std::string &message, const Author &author) {
    git_index *index             = nullptr;
    git_tree *tree               = nullptr;
    git_signature *signature     = nullptr;
    git_reference *headReference = nullptr;
    git_commit *parent           = nullptr;
    git_oid treeId, commitId;

    if (git_repository_index(&index, _repo) != 0) {
        throw std::runtime_error("Error! Failed to retrieve the index of a repository.");
    }

    if (git_index_write_tree(&treeId, index) != 0) {
        throw std::runtime_error("Error! Failed to write the index of the repository.");
    }

    if (git_tree_lookup(&tree, _repo, &treeId) != 0) {
        throw std::runtime_error("Error! Failed to retrieve the index of a repository.");
    }

    if (git_signature_new(&signature, author.getName().c_str(), author.getEmail().c_str(), time(nullptr), 0) != 0) {
        throw std::runtime_error("Error! Failed to create a new author.");
    }

    int error              = git_repository_head(&headReference, _repo);
    git_object *headCommit = nullptr;

    if (error == 0) {
        error = git_reference_peel(&headCommit, headReference, GIT_OBJECT_COMMIT);
        if (error != 0) {
            throw std::runtime_error("Error peeling HEAD to commit.\n");
        }
        parent = reinterpret_cast<git_commit *>(headCommit);
    } else if (error == GIT_ENOTFOUND) {
        throw std::runtime_error("Creating the first commit (no parent).\n");
    } else {
        throw std::runtime_error("Error getting HEAD reference.\n");
    }

    // Check if there are staged changes before committing
    git_status_list *statusList;
    if (git_status_list_new(&statusList, _repo, nullptr) < 0) {
        throw std::runtime_error("Failed to get status list.");
    }

    size_t statusCount = git_status_list_entrycount(statusList);
    if (statusCount == 0) {
        throw std::runtime_error("No staged changes to commit.");
    }

    if (git_commit_create_v(&commitId, _repo, std::string("HEAD").c_str(), signature, signature,
                            nullptr, message.c_str(), tree, parent ? 1 : 0, parent) != 0) {
        throw std::runtime_error("Error commiting changes.\n");
    }

    git_status_list_free(statusList);
    git_index_free(index);
    git_tree_free(tree);
    git_signature_free(signature);
    git_reference_free(headReference);
    git_commit_free(parent);

    _branches = Branch::getAllBranches(this);
}

void git::Repository::addBranch(const std::string &branchName) {
    git_reference *branch = nullptr;

    git_object *lastObjectOnCurrentBranch = nullptr;
    git_commit *lastCommit                = nullptr;

    git_reference *head = nullptr;

    if (git_repository_head(&head, _repo) != 0) {
        throw std::runtime_error("Failed to retrieve HEAD");
    }

    if (git_reference_peel(&lastObjectOnCurrentBranch, head, GIT_OBJECT_COMMIT) != 0) {
        git_reference_free(head);
        throw std::runtime_error("Error finding last commit on current branch.");
    }
    git_reference_free(head);

    lastCommit = reinterpret_cast<git_commit *>(lastObjectOnCurrentBranch);

    if (git_branch_create(&branch, _repo, branchName.c_str(), lastCommit, 0) != 0) {
        git_commit_free(lastCommit);
        throw std::runtime_error("Failed to create new branch");
    }

    git_commit_free(lastCommit);
    git_reference_free(branch);

    _branches = Branch::getAllBranches(this);
}

const git::Directory &git::Repository::getDirectory() const {
    return this->_dir;
}

const std::vector<std::unique_ptr<git::Branch>> &git::Repository::getBranches() const {
    return _branches;
}

git::Commit *git::Repository::getInitialCommit() const {
    return _initialCommit;
}

void git::Repository::updateFileStatus() {
    _statuses.clear();

    git_status_options opts = GIT_STATUS_OPTIONS_INIT;
    opts.show               = GIT_STATUS_SHOW_INDEX_AND_WORKDIR;
    opts.flags              = GIT_STATUS_OPT_INCLUDE_UNTRACKED;

    git_status_list *statusList;
    if (git_status_list_new(&statusList, _repo, &opts) != 0) {
        throw std::runtime_error("Error initializing status list");
    }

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
                                          GIT_STATUS_IGNORED | GIT_STATUS_CONFLICTED;

            if (status & MODIFIED) {
                _statuses[canonical] = File::Status::MODIFIED;
            } else if (status & ADDED) {
                _statuses[canonical] = File::Status::ADDED;
            } else {
                _statuses[canonical] = File::Status::CURRENT;
            }
        }
    }

    git_status_list_free(statusList);
}

int git::Repository::listStashed(size_t index, const char *message)
{
    _listStashes.push_back("stash@{" + std::to_string(index) + "}: " + message);

    return 0;
}

void git::Repository::stashPop() {
    if (git_stash_pop(_repo, 0, nullptr)) {
        throw std::runtime_error("Failed to pop stash");
    }

    if (!_listStashes.empty()) {
        _listStashes.erase(_listStashes.begin());
    }
}

int git::Repository::listStashedStatic(size_t index, const char *message, const git_oid *,
                                       void *payload) {
    auto *repo = static_cast<Repository *>(payload);
    return repo->listStashed(index, message);
}


void git::Repository::stashPush() const {

    git_signature *signature;
    git_commit *stash;
    git_oid stashid;

    const char *name = getenv("GIT_AUTHOR_NAME");
    const char *email = getenv("GIT_AUTHOR_EMAIL");

    if (!name) {
        name = "Default Name";  // Podrazumevano ime
    }

    if (!email) {
        email = "default@example.com";  // Podrazumevani email
    }

    int error = git_signature_now(&signature, name, email);
    if (error < 0) {
        throw std::runtime_error("Failed to create stash");
    }

    int err = git_stash_save(&stashid, _repo, signature, nullptr, GIT_STASH_DEFAULT);
    if (err != 0) {
        const git_error *lastError = git_error_last();
        if (lastError) {
            std::string errorMessage = "Failed to save stash: " + std::string(lastError->message);
            throw std::runtime_error(errorMessage);
        }
        throw std::runtime_error("Unknown error while saving stash");
    }

    if (git_commit_lookup(&stash, _repo, &stashid) != 0) {
        throw std::runtime_error("Failed to lookup commit");
    }

    git_signature_free(signature);
    git_commit_free(stash);

    if (git_stash_foreach(_repo, listStashedStatic, const_cast<Repository *>(this)) != 0) {
        throw std::runtime_error("Failed to list stash");
    }
}

std::map<std::string, git::File::Status> git::Repository::getFileStatus() const {
    return _statuses;
}
