#include "Repository.hpp"

#include <cstring>
#include <iostream>
#include <ranges>
#include <stdexcept>

#include "git/git.hpp"

git::Repository::Repository(const std::string &path)
    : _dir(path, this), _gitDir(path + "/.git", this), _initialCommit(nullptr), _uvLoop(nullptr) {
    Deferer defer;
    check(git_repository_open(&_repo, path.c_str()), "Failed to open a repository");

    updateCommits();
    updateFileStatus();

    _config = std::make_unique<RepositoryConfig>(this);
}

void git::Repository::updateCommits() {
    _branches.clear();
    _branches = Branch::getAllBranches(this);

    for (const auto &commit : _allCommits | std::views::values) {
        if (commit->getParents().empty()) {
            _initialCommit = commit.get();
            break;
        }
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

git::Branch *git::Repository::addBranch(const std::string &branchName) {
    Deferer defer;

    git_reference *head = nullptr;
    check(git_repository_head(&head, _repo), "Failed to retrieve HEAD");
    defer([&head] { git_reference_free(head); });

    git_object *lastObjectOnCurrentBranch = nullptr;
    check(git_reference_peel(&lastObjectOnCurrentBranch, head, GIT_OBJECT_COMMIT),
          "Error finding last commit on current branch.");

    auto lastCommit = reinterpret_cast<git_commit *>(lastObjectOnCurrentBranch);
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

const git::Directory &git::Repository::getDirectory() const { return this->_dir; }

const std::vector<std::unique_ptr<git::Branch>> &git::Repository::getBranches() const {
    return _branches;
}

git::Author git::Repository::getAuthor() const {
    return {_config->get<std::string>("user.name").value(),
            _config->get<std::string>("user.email").value()};
}

git::Commit *git::Repository::getInitialCommit() const { return _initialCommit; }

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
            const char *path      = entry->head_to_index ? entry->head_to_index->new_file.path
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

                if (status & MODIFIED) {
                    _statuses[canonical] = File::Status::MODIFIED;
                } else if (status & ADDED) {
                    _statuses[canonical] = File::Status::ADDED;
                } else if (status & GIT_STATUS_IGNORED) {
                    _statuses[canonical] = File::Status::IGNORED;
                } else {
                    _statuses[canonical] = File::Status::CURRENT;
                }
            } catch (const std::filesystem::filesystem_error &) {
                if (status & DELETED) {
                    _deletedFiles.emplace_back(path);
                } else {
                    throw std::runtime_error("Failed to determine file status");
                }
            }
        }
    }
}

std::vector<std::string> git::Repository::getDeletedFiles() { return _deletedFiles; }

std::map<std::string, std::unique_ptr<git::Commit>> &git::Repository::getCommits() {
    return _allCommits;
}

void git::Repository::stashPop() const {
    bool hasStash       = false;
    const auto callback = [](size_t, const char *, const git_oid *, void *payload) {
        *static_cast<bool *>(payload) = true;
        return 1;
    };

    if (git_stash_foreach(_repo, callback, &hasStash) < 0) {
        throw std::runtime_error("Failed to list stash entries");
    }

    if (!hasStash) {
        throw std::runtime_error("No stash entries found");
    }

    if (git_stash_pop(_repo, 0, nullptr) != 0) {
        throw std::runtime_error("Failed to pop stash");
    }
}

int ask(std::string &output, const std::string &prompt, bool isPassword) {
    std::cout << prompt << " ";
    std::getline(std::cin, output);
    return output.empty() ? -1 : 0;
}

int cred_acquire_cb(git_credential **out, const char *, const char *usernameFromUrl,
                    unsigned int allowedTypes, void *) {
    std::string username, password, privkey, pubkey;

    if (usernameFromUrl) {
        username = usernameFromUrl;
    } else {
        if (ask(username, "Username:", false) < 0) {
            throw std::runtime_error("Failed to get username from url");
        }
    }

    if (allowedTypes & GIT_CREDENTIAL_SSH_KEY) {
        if (ask(privkey, "SSH Key:", false) < 0 || ask(password, "Password:", true) < 0) {
            throw std::runtime_error("Failed to get password from url");
        }
        pubkey = privkey + ".pub";
        if (git_credential_ssh_key_new(out, username.c_str(), pubkey.c_str(), privkey.c_str(),
                                       password.c_str()) != 0) {
            throw std::runtime_error("Failed to create ssh key");
        }

    } else if (allowedTypes & GIT_CREDENTIAL_USERPASS_PLAINTEXT) {
        if (ask(password, "Password:", true) < 0) {
            throw std::runtime_error("Failed to get password from url");
        }
        if (git_credential_userpass_plaintext_new(out, username.c_str(), password.c_str()) != 0) {
            throw std::runtime_error("Failed to create user password");
        }

    } else if (allowedTypes & GIT_CREDENTIAL_USERNAME) {
        if (git_credential_username_new(out, username.c_str()) != 0) {
            throw std::runtime_error("Failed to create username from url");
        }
    }

    return 0;
}

void git::Repository::push() const {
    git_push_options options;
    git_remote_callbacks callbacks;
    git_remote *remote  = nullptr;
    std::string refspec = "refs/heads/";

    const auto currentBranch = findCurrentBranch();
    if (!currentBranch) {
        throw std::runtime_error("Not on a branch");
    }

    refspec += currentBranch->getName();

    const char *refspecArray[] = {refspec.c_str()};
    git_strarray refspecs      = {const_cast<char **>(refspecArray), 1};

    git_strarray remotes;
    if (git_remote_list(&remotes, _repo) != 0) {
        throw std::runtime_error("Failed to list remotes");
    }

    const char *remoteName = remotes.count > 0 ? remotes.strings[0] : nullptr;

    if (remoteName == nullptr) {
        throw std::runtime_error("No remotes found in the repository");
    }

    if (git_remote_lookup(&remote, _repo, remoteName) != 0) {
        throw std::runtime_error("Failed to get remote handle");
    }

    git_strarray_free(&remotes);

    if (git_remote_init_callbacks(&callbacks, GIT_REMOTE_CALLBACKS_VERSION) != 0) {
        throw std::runtime_error("Failed to initialize callbacks");
    }
    callbacks.credentials = cred_acquire_cb;

    if (git_push_options_init(&options, GIT_PUSH_OPTIONS_VERSION) != GIT_OK) {
        throw std::runtime_error("Failed to initialize push options");
    }
    options.callbacks = callbacks;

    if (git_remote_push(remote, &refspecs, &options) != 0) {
        throw std::runtime_error("Failed to push refspec");
    }

    git_remote_free(remote);
}

void git::Repository::pull() const {
    git_remote *remote          = nullptr;
    const Branch *currentBranch = findCurrentBranch();

    if (currentBranch == nullptr) {
        throw std::runtime_error("Current branch not found");
    }

    const std::string branchName = currentBranch->getName();

    git_buf remote_name_buf = {};
    std::string remoteName;

    if (git_branch_upstream_remote(&remote_name_buf, _repo, ("refs/heads/" + branchName).c_str()) !=
        0) {
        throw std::runtime_error("Failed to get upstream remote name");
    }
    remoteName = remote_name_buf.ptr;
    git_buf_dispose(&remote_name_buf);

    if (git_remote_lookup(&remote, _repo, remoteName.c_str()) != 0) {
        throw std::runtime_error("Failed to get remote handle");
    }

    if (git_remote_fetch(remote, nullptr, nullptr, nullptr) != 0) {
        git_remote_free(remote);
        throw std::runtime_error("Failed to fetch from remote");
    }

    git_remote_free(remote);

    git_oid oid;
    std::string refName = "refs/remotes/" + remoteName + "/" + branchName;
    if (git_reference_name_to_id(&oid, _repo, refName.c_str()) != 0) {
        throw std::runtime_error("Failed to find the remote branch");
    }

    git_object *remoteCommit = nullptr;
    if (git_object_lookup(&remoteCommit, _repo, &oid, GIT_OBJECT_COMMIT) != 0) {
        throw std::runtime_error("Failed to lookup remote commit");
    }

    git_reference *headRef = nullptr;
    if (git_repository_head(&headRef, _repo) != 0) {
        git_object_free(remoteCommit);
        throw std::runtime_error("Failed to get repository HEAD");
    }

    git_object *localCommit = nullptr;
    if (git_reference_peel(&localCommit, headRef, GIT_OBJECT_COMMIT) != 0) {
        git_object_free(remoteCommit);
        git_reference_free(headRef);
        throw std::runtime_error("Failed to peel HEAD");
    }
    git_reference_free(headRef);

    try {
        currentBranch->merge(refName, false);
    } catch (const std::exception &e) {
        git_object_free(remoteCommit);
        git_object_free(localCommit);
        throw std::runtime_error("Merge failed: " + std::string(e.what()));
    }

    git_object_free(remoteCommit);
    git_object_free(localCommit);
}

void git::Repository::stashPush() const {
    git_oid stashId;

    std::vector<std::string> modifiedFiles;
    for (const auto &file : _statuses) {
        if (file.second == File::Status::MODIFIED) {
            std::filesystem::path fullPath(file.first);
            std::string fileName = fullPath.filename().string();

            modifiedFiles.push_back(fileName);
        }
    }

    std::string currentBranch;
    git_reference *head = nullptr;
    if (git_repository_head(&head, _repo) == 0) {
        currentBranch = git_reference_shorthand(head);
        git_reference_free(head);
    }

    std::string stashMessage = "WIP on " + currentBranch + ": ";
    for (const auto &file : modifiedFiles) {
        stashMessage += file + " ";
    }

    git_signature *signature = nullptr;
    if (git_signature_now(&signature, "Your Name", "your.email@example.com") != 0) {
        throw std::runtime_error("Failed to create signature");
    }

    if (git_stash_save(&stashId, _repo, signature, stashMessage.c_str(), GIT_STASH_DEFAULT) != 0) {
        const git_error *err = git_error_last();
        throw std::runtime_error("Error stashing changes: " +
                                 std::string(err ? err->message : "Unknown error"));
    }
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

    if (git_reference_is_branch(headRef)) {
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

    const char *refName = git_reference_name(headRef);
    std::string fullRefName(refName);

    // provera da li referenca počinje sa "refs/heads/"
    const std::string prefix = "refs/heads/";
    if (fullRefName.find(prefix) != 0) {
        return nullptr;  // Nije branch referenca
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

void git::Repository::fileHandle(const std::string &filename) const {
    for (auto &callback : _fileCallbacks) {
        callback(filename);
    }
}

void git::Repository::gitHandle() const {
    for (auto &callback : _gitCallbacks) {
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
            const auto event = _uvEvents.back().get();
            event->data      = this;

            uv_fs_event_init(_uvLoop.get(), event);
            uv_fs_event_start(
                event,
                [](uv_fs_event_t *handle, const char *filename, const int, const int) {
                    constexpr size_t maxPathLength = 1024;
                    std::array<char, maxPathLength + 1> buff{};
                    size_t pathLength = maxPathLength;
                    uv_fs_event_getpath(handle, buff.data(), &pathLength);

                    const auto repo = static_cast<Repository *>(handle->data);
                    repo->fileHandle(std::string(buff.data()) + "/" + std::string(filename));
                },
                path.c_str(), 0);
        }
    };

    auto gitCallback = [this](const File::Type type, const std::string &path) {
        if (type == File::Type::DIRECTORY) {
            _uvEvents.emplace_back(new uv_fs_event_t);
            const auto event = _uvEvents.back().get();
            event->data      = this;

            uv_fs_event_init(_uvLoop.get(), event);
            uv_fs_event_start(
                event,
                [](uv_fs_event_t *handle, const char *filename, const int, const int) {
                    constexpr size_t maxPathLength = 1024;
                    std::array<char, maxPathLength + 1> buff{};
                    size_t pathLength = maxPathLength;
                    uv_fs_event_getpath(handle, buff.data(), &pathLength);

                    const auto repo = static_cast<Repository *>(handle->data);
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

    if (const auto dir = dynamic_cast<const Directory *>(file)) {
        for (const auto &childFile : dir->getFiles()) {
            add(childFile.get());
        }
    } else {
        int ignored;
        check(git_status_should_ignore(&ignored, _repo, filePath.c_str()),
              "Failed to check if the ignore rules apply to a given file.");
        if (!ignored) {
            check(git_index_add_bypath(index, filePath.c_str()),
                  "Failed to add file to the staging area.");
            check(git_index_write(index), "Failed to write changes to the index.");
        }
    }
}

git::RepositoryConfig *git::Repository::getConfig() const { return _config.get(); }
