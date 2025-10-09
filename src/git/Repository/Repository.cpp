#include "Repository.hpp"

#include <iostream>
#include <ranges>
#include <numeric>

#include "git/git.hpp"

git::Repository::Repository(const std::string &path)
    : _dir(path, this), _gitDir(path + "/.git", this), _initialCommit(nullptr), _uvLoop(nullptr) {
    check(git_repository_open(&_repo, path.c_str()), "Failed to open a repository");

    updateCommits();
    updateFileStatus();

    _config = std::make_unique<RepositoryConfig>(this);
}

void git::Repository::updateCommits() {
    _allCommits.clear();
    _branches.clear();
    _branches = Branch::getAllBranches(this);

    auto it = std::find_if(_allCommits.begin(), _allCommits.end(),
                             [](const auto& commitPair) {
                               return commitPair.second->getParents().empty();
                           });

    if (it != _allCommits.end()) {
        _initialCommit = it->second.get();
    }
}

git::Repository::~Repository() {
    stop();

    if (_uvLoop) {
        uv_loop_close(_uvLoop.get());
    }

    git_repository_free(_repo);
}

std::string git::Repository::cloneRepository(const std::string &url, const std::string &path) {
    git_repository *repo = nullptr;
    git_clone_options options;
    git_clone_options_init(&options, GIT_CLONE_OPTIONS_VERSION);
    // options.fetch_opts.follow_redirects      = GIT_REMOTE_REDIRECT_ALL;
    options.fetch_opts.callbacks.credentials = credentials;
    check(git_clone(&repo, url.c_str(), path.c_str(), &options), "Failed to clone the repository");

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

    git_commit *parent           = nullptr;
    git_reference *headReference = nullptr;
    const int head_err           = git_repository_head(&headReference, _repo);
    if (head_err != GIT_EUNBORNBRANCH) {
        check(head_err, "Error retrieving HEAD");
    }

    if (head_err == 0) {
        defer([&headReference] { git_reference_free(headReference); });

        git_object *headCommit = nullptr;
        check(git_reference_peel(&headCommit, headReference, GIT_OBJECT_COMMIT),
              "Error peeling HEAD");

        parent = reinterpret_cast<git_commit *>(headCommit);
        defer([&parent] { git_commit_free(parent); });
    }

    git_status_list *statusList;
    check(git_status_list_new(&statusList, _repo, nullptr), "Failed to get status list");
    defer([&statusList] { git_status_list_free(statusList); });

    if (git_status_list_entrycount(statusList) == 0) {
        throw std::runtime_error("No staged changes to commit.");
    }

    git_oid commitId;
    check(git_commit_create_v(&commitId, _repo, std::string("HEAD").c_str(), signature, signature,
                              nullptr, message.c_str(), tree, parent != nullptr ? 1 : 0, parent),
          "Error commiting changes");

    _branches = Branch::getAllBranches(this);
}

git::Branch *git::Repository::addBranch(const std::string &branchName) {
    Deferer defer;

    git_reference *head = nullptr;
    check(git_repository_head(&head, _repo), "Failed to retrieve HEAD");
    defer([&head] { git_reference_free(head); });

    git_object *lastObjectOnCurrentBranch = nullptr;
    check(git_reference_peel(&lastObjectOnCurrentBranch, head, GIT_OBJECT_COMMIT),
          "Error finding last commit on current branch.");

    auto *lastCommit = reinterpret_cast<git_commit *>(lastObjectOnCurrentBranch);
    defer([&lastCommit] { git_commit_free(lastCommit); });

    git_reference *branch_ref = nullptr;
    check(git_branch_create(&branch_ref, _repo, branchName.c_str(), lastCommit, 0),
          "Failed to create new branch");
    defer([&branch_ref] { git_reference_free(branch_ref); });

    _branches = Branch::getAllBranches(this);
    for (const auto &branch : _branches) {
        if (branch->getName() == branchName) {
            return branch.get();
        }
    }
    throw std::runtime_error("Cannot find branch '" + branchName + "'");
}

const git::Directory &git::Repository::getDirectory() const {
    return this->_dir;
}

const std::vector<std::unique_ptr<git::Branch>> &git::Repository::getBranches() const {
    return _branches;
}

git::Author git::Repository::getAuthor() const {
    return {_config->get<std::string>("user.name").value(),
            _config->get<std::string>("user.email").value()};
}

git::Commit *git::Repository::getInitialCommit() const {
    return _initialCommit;
}

void git::Repository::updateFileStatus() {
    Deferer defer;

    _deletedFiles.clear();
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
            const char *path      = entry->head_to_index != nullptr
                                        ? entry->head_to_index->new_file.path
                                        : entry->index_to_workdir->new_file.path;
            const unsigned status = entry->status;

            constexpr unsigned ADDED = GIT_STATUS_INDEX_NEW | GIT_STATUS_INDEX_MODIFIED |
                                       GIT_STATUS_INDEX_RENAMED | GIT_STATUS_INDEX_TYPECHANGE;

            constexpr unsigned MODIFIED = GIT_STATUS_WT_NEW | GIT_STATUS_WT_MODIFIED |
                                          GIT_STATUS_WT_TYPECHANGE | GIT_STATUS_WT_RENAMED |
                                          GIT_STATUS_WT_UNREADABLE | GIT_STATUS_CONFLICTED;

            constexpr unsigned DELETED = GIT_STATUS_INDEX_DELETED | GIT_STATUS_WT_DELETED;

            try {
                auto canonical = std::filesystem::canonical(getDirectory().getPath() + "/" + path);

                if ((status & MODIFIED) != 0u) {
                    _statuses[canonical] = File::Status::MODIFIED;
                } else if ((status & ADDED) != 0u) {
                    _statuses[canonical] = File::Status::ADDED;
                } else if ((status & GIT_STATUS_IGNORED) != 0u) {
                    _statuses[canonical] = File::Status::IGNORED;
                } else {
                    _statuses[canonical] = File::Status::CURRENT;
                }
            } catch (const std::filesystem::filesystem_error &) {
                if ((status & DELETED) != 0u) {
                    _deletedFiles.emplace_back(path);
                } else {
                    std::cout << "[LOG] Failed to determine file status: " + std::string{path}
                              << std::endl;
                }
            }
        }
    }
}

std::vector<std::string> git::Repository::getDeletedFiles() {
    return _deletedFiles;
}

std::map<std::string, std::unique_ptr<git::Commit>> &git::Repository::getCommits() {
    return _allCommits;
}

void git::Repository::stashPop() const {
    bool hasStash       = false;
    const auto callback = [](size_t, const char *, const git_oid *, void *payload) {
        *static_cast<bool *>(payload) = true;
        return 0;
    };

    check(git_stash_foreach(_repo, callback, &hasStash), "Failed to list stash entries");

    if (!hasStash) {
        throw std::runtime_error("No stash entries found");
    }

    check(git_stash_pop(_repo, 0, nullptr), "Failed to pop stash");
}

int git::Repository::credentials(git_credential **out, const char * /* url */,
                                 const char *usernameFromUrl, const unsigned int allowedTypes,
                                 void * /* payload */) {
    try {
        if (usernameFromUrl == nullptr) {
            usernameFromUrl = "";
        }

        if ((allowedTypes & GIT_CREDENTIAL_USERPASS_PLAINTEXT) != 0u) {
            for (const auto &_callback : _credsCallbacks) {
                auto [username, password] = _callback(usernameFromUrl);
                if (!password.empty()) {
                    if (git_credential_userpass_plaintext_new(out, username.c_str(),
                                                              password.c_str()) != 0) {
                        throw std::runtime_error("Failed to create user password");
                    }
                    break;
                }
            }
        }
    } catch (const std::exception &e) {
        std::cout << e.what() << std::endl;
        return -1;
    }

    return (*out != nullptr) ? 0 : 1;
}

void git::Repository::push() const {
    Deferer defer;

    auto *const currentBranch = findCurrentBranch();
    if (currentBranch == nullptr) {
        throw std::runtime_error("Not on a branch");
    }

    std::string refspec        = "refs/heads/" + currentBranch->getName();
    const char *refspecArray[] = {refspec.c_str()};
    git_strarray refspecs      = {const_cast<char **>(refspecArray), 1};

    git_strarray remotes;
    check(git_remote_list(&remotes, _repo), "Failed to list remotes");
    defer([&remotes] { git_strarray_free(&remotes); });
    if (remotes.count <= 0) {
        throw std::runtime_error("No remotes found in the repository");
    }

    const char *remoteName = remotes.strings[0];

    git_remote *remote = nullptr;
    check(git_remote_lookup(&remote, _repo, remoteName), "Failed to get remote handle");
    defer([&remote] { git_remote_free(remote); });

    git_remote_callbacks callbacks;
    check(git_remote_init_callbacks(&callbacks, GIT_REMOTE_CALLBACKS_VERSION),
          "Failed to initialize callbacks");

    callbacks.payload     = const_cast<void *>(static_cast<const void *>(this));
    callbacks.credentials = credentials;

    git_push_options options;
    check(git_push_options_init(&options, GIT_PUSH_OPTIONS_VERSION),
          "Failed to initialize push options");
    options.callbacks = callbacks;
    // options.follow_redirects = GIT_REMOTE_REDIRECT_ALL;

    const auto err = git_remote_push(remote, &refspecs, &options);
    if (err == GIT_EAUTH) {
        throw std::runtime_error("Authentication failed");
    }

    check(err, "Failed to push");
}

void git::Repository::pull() const {
    Deferer defer;
    git_remote *remote          = nullptr;
    const Branch *currentBranch = findCurrentBranch();

    if (currentBranch == nullptr) {
        throw std::runtime_error("Current branch not found");
    }

    const std::string branchName = currentBranch->getName();

    git_buf remote_name_buf = {};
    std::string remoteName;

    check(git_branch_upstream_remote(&remote_name_buf, _repo, ("refs/heads/" + branchName).c_str()),
          "Failed to get upstream remote name");
    defer([&remote_name_buf]() { git_buf_dispose(&remote_name_buf); });
    remoteName = remote_name_buf.ptr;

    check(git_remote_lookup(&remote, _repo, remoteName.c_str()), "Failed to get remote handle");
    defer([&remote] { git_remote_free(remote); });

    git_fetch_options opts;
    git_fetch_options_init(&opts, GIT_FETCH_OPTIONS_VERSION);
    // opts.follow_redirects      = GIT_REMOTE_REDIRECT_ALL;
    opts.callbacks.credentials = credentials;
    ;
    check(git_remote_fetch(remote, nullptr, &opts, nullptr), "Failed to fetch from remote");

    git_oid oid;
    const std::string refName = "refs/remotes/" + remoteName + "/" + branchName;
    check(git_reference_name_to_id(&oid, _repo, refName.c_str()),
          "Failed to find the remote branch");

    git_object *remoteCommit = nullptr;
    check(git_object_lookup(&remoteCommit, _repo, &oid, GIT_OBJECT_COMMIT),
          "Failed to lookup remote commit");
    defer([&remoteCommit] { git_object_free(remoteCommit); });

    git_reference *headRef = nullptr;
    check(git_repository_head(&headRef, _repo), "Failed to get repository HEAD");
    defer([headRef] { git_reference_free(headRef); });

    git_object *localCommit = nullptr;
    check(git_reference_peel(&localCommit, headRef, GIT_OBJECT_COMMIT), "Failed to peel HEAD");
    defer([&localCommit] { git_object_free(localCommit); });

    try {
        currentBranch->merge(refName, false);
    } catch (const std::exception &e) {
        throw std::runtime_error("Merge failed: " + std::string(e.what()));
    }
}

void git::Repository::stashPush() const {
    Deferer defer;
    git_oid stashId;

    std::vector<std::string> modifiedFiles;
    for (const auto &[filename, status] : _statuses) {
        if (status == File::Status::MODIFIED) {
            std::filesystem::path fullPath(filename);
            std::string fileName = fullPath.filename().string();

            modifiedFiles.push_back(fileName);
        }
    }

    std::string currentBranch;
    git_reference *head = nullptr;
    if (git_repository_head(&head, _repo) == 0) {
        currentBranch = git_reference_shorthand(head);
    }
    defer([&head] { git_reference_free(head); });

    std::string stashMessage = "WIP on " + currentBranch + ": " +
                               std::accumulate(modifiedFiles.begin(), modifiedFiles.end(), std::string(),
                                               [](const std::string& a, const std::string& b) {
                                                   return a + (a.empty() ? "" : " ") + b;
                                               });

    git_signature *signature = nullptr;
    check(git_signature_now(&signature, "Your Name", "your.email@example.com"),
          "Failed to create signature");
    defer([&signature] { git_signature_free(signature); });

    check(git_stash_save(&stashId, _repo, signature, stashMessage.c_str(), GIT_STASH_DEFAULT),
          "Error stashing changes");
}

std::map<std::string, git::File::Status> git::Repository::getFileStatuses() const {
    return _statuses;
}

git::Commit *git::Repository::findCommitByOid(const std::string &oid) const {
    if (const auto it = _allCommits.find(oid); it != _allCommits.end()) {
        return it->second.get();
    }

    return nullptr;
}

git::Commit *git::Repository::findCurrentHead() const {
    Deferer defer;

    if (_initialCommit == nullptr) {
        return nullptr;
    }

    git_reference *headRef = nullptr;
    check(git_repository_head(&headRef, _repo), "Failed to retrieve repository HEAD");
    defer([&headRef]() { git_reference_free(headRef); });

    git_object *headObj = nullptr;
    check(git_reference_peel(&headObj, headRef, GIT_OBJECT_COMMIT),
          "Failed to peel HEAD reference");
    defer([&headObj]() { git_object_free(headObj); });

    Commit *currentHead = nullptr;

    if (git_reference_is_branch(headRef) != 0) {
        git_commit *commit = nullptr;
        check(git_reference_peel(reinterpret_cast<git_object **>(&commit), headRef,
                                 GIT_OBJECT_COMMIT),
              "Failed to get commit from branch");
        defer([&commit]() { git_commit_free(commit); });

        const git_oid *oid = git_commit_id(commit);
        char oid_str[GIT_OID_HEXSZ + 1];
        git_oid_tostr(oid_str, sizeof(oid_str), oid);
        currentHead = findCommitByOid(std::string(oid_str));
    } else {
        const git_oid *oid = git_object_id(headObj);
        currentHead        = findCommitByOid(std::string(git_oid_tostr_s(oid)));
    }

    return currentHead;
}

git::Branch *git::Repository::findCurrentBranch() const {
    Deferer defer;

    if (_initialCommit == nullptr) {
        return nullptr;
    }

    git_reference *headRef = nullptr;
    check(git_repository_head(&headRef, _repo), "Failed to retrieve repository HEAD");
    defer([&headRef]() { git_reference_free(headRef); });

    // prvo proverimo da li je HEAD detached
    if (git_repository_head_detached(_repo) == 1) {
        return nullptr;  // Nema aktivnog branch-a
    }

    const std::string fullRefName(git_reference_name(headRef));

    // provera da li referenca počinje sa "refs/heads/"
    const std::string prefix = "refs/heads/";
    if (fullRefName.starts_with(prefix) != 0) {
        return nullptr;
    }

    std::string branchName = fullRefName.substr(prefix.length());

    for (const auto &branch : _branches) {
        if (branch->getName() == branchName) {
            return branch.get();
        }
    }

    return nullptr;
}

void git::Repository::addFileCallback(const FileCallback &callback) {
    _fileCallbacks.push_back(callback);
}

void git::Repository::addGitCallback(const GitCallback &callback) {
    _gitCallbacks.push_back(callback);
}

void git::Repository::addCredentialsCallback(const CredentialsCallback &callback) {
    _credsCallbacks.push_back(callback);
}

void git::Repository::fileHandle(const std::string &filename) const {
    for (const auto &callback : _fileCallbacks) {
        callback(filename);
    }
}

void git::Repository::gitHandle() const {
    for (const auto &callback : _gitCallbacks) {
        callback();
    }
}

void git::Repository::loop() {
    if (!_uvEvents.empty()) {
        throw std::runtime_error("Loop already running");
    }

    _uvLoop = std::make_unique<uv_loop_t>();
    check(uv_loop_init(_uvLoop.get()), "Error initializing loop");

    auto dirCallback = [this](const File::Type type, const std::string &path) {
        if (type == File::Type::DIRECTORY) {
            _uvEvents.emplace_back(new uv_fs_event_t);
            auto *const event = _uvEvents.back().get();
            event->data       = this;

            uv_fs_event_init(_uvLoop.get(), event);
            uv_fs_event_start(
                event,
                [](uv_fs_event_t *handle, const char *filename, const int, const int) {
                    constexpr size_t maxPathLength = 1024;
                    std::array<char, maxPathLength + 1> buff{};
                    size_t pathLength = maxPathLength;
                    uv_fs_event_getpath(handle, buff.data(), &pathLength);

                    auto *const repo = static_cast<Repository *>(handle->data);
                    repo->fileHandle(std::string(buff.data()) + "/" + std::string(filename));
                },
                path.c_str(), 0);
        }
    };

    auto gitCallback = [this](const File::Type type, const std::string &path) {
        if (type == File::Type::DIRECTORY) {
            _uvEvents.emplace_back(new uv_fs_event_t);
            auto *const event = _uvEvents.back().get();
            event->data       = this;

            uv_fs_event_init(_uvLoop.get(), event);
            uv_fs_event_start(
                event,
                [](uv_fs_event_t *handle, const char *filename, const int, const int) {
                    constexpr size_t maxPathLength = 1024;
                    std::array<char, maxPathLength + 1> buff{};
                    size_t pathLength = maxPathLength;
                    uv_fs_event_getpath(handle, buff.data(), &pathLength);

                    auto *const repo = static_cast<Repository *>(handle->data);
                    repo->gitHandle();
                },
                path.c_str(), 0);
        }
    };

    _dir.recurse(dirCallback);
    _gitDir.recurse(gitCallback);

    if (uv_run(_uvLoop.get(), UV_RUN_DEFAULT) != 0) {
        throw std::runtime_error("Error running loop");
    }
}

void git::Repository::stop() {
    for (auto &event : _uvEvents) {
        uv_fs_event_stop(event.get());
    }

    _uvEvents.clear();
}

void git::Repository::updateFiles() {
    _dir = Directory(_dir.getPath(), this);
    updateFileStatus();
}

void git::Repository::add(const File *file) const {
    Deferer defer;

    git_index *index = nullptr;
    check(git_repository_index(&index, _repo), "Failed to retrieve the index of a repository.");
    defer([&index] { git_index_free(index); });

    const std::string absoluteFilePath = file->getPath();
    std::string filePath               = absoluteFilePath.substr(_dir.getPath().size());
    if (filePath[0] == '/') {
        filePath = filePath.substr(1);
    }

    if (const auto *const dir = dynamic_cast<const Directory *>(file)) {
        for (const auto &childFile : dir->getFiles()) {
            add(childFile.get());
        }
    } else {
        int ignored;
        check(git_status_should_ignore(&ignored, _repo, filePath.c_str()),
              "Failed to check if the ignore rules apply to a given file.");
        if (ignored == 0) {
            check(git_index_add_bypath(index, filePath.c_str()),
                  "Failed to add file to the staging area.");
            check(git_index_write(index), "Failed to write changes to the index.");
        }
    }
}

git::RepositoryConfig *git::Repository::getConfig() const {
    return _config.get();
}
