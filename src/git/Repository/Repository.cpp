#include "Repository.hpp"

#include <stdexcept>

git::Repository::Repository(const std::string &path) : _dir(path, this) {
    if (git_repository_open(&_repo, path.c_str()) != 0) {
        throw std::runtime_error("Error! Failed to open a repository on path: " + path);
    }

    _branches = Branch::getAllBranches(this);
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
    git_index *index = nullptr;
    git_tree *tree = nullptr;
    git_signature *signature = nullptr;
    git_reference* headReference = nullptr;
    git_commit* parent = nullptr;
    git_oid treeId, commitId;

    if (git_repository_index(&index, _repo) != 0) {
        throw std::runtime_error("Error! Failed to retrieve the index of a repository");
    }

    if (git_index_write_tree(&treeId, index) != 0) {
        throw std::runtime_error("Error! Failed to write the index of the repository");
    }

    if (git_tree_lookup(&tree, _repo, &treeId) != 0) {
        throw std::runtime_error("Error! Failed to retrieve the index of a repository");
    }

    if (git_signature_new(&signature, author.getName().c_str(), author.getEmail().c_str(), time(nullptr), 0) != 0) {
        throw std::runtime_error("Error! Failed to create a new author");
    }

    int error = git_repository_head(&headReference, _repo);
    git_object* headCommit = nullptr;

    if (error == 0) {
        error = git_reference_peel(&headCommit, headReference, GIT_OBJECT_COMMIT);
        if (error != 0) {
            throw std::runtime_error("Error peeling HEAD to commit\n");
        }
        parent = reinterpret_cast<git_commit*>(headCommit);
    } else if (error == GIT_ENOTFOUND) {
        throw std::runtime_error("Creating the first commit (no parent)\n");
    } else {
        throw std::runtime_error("Error getting HEAD reference\n");

    }

    if (git_commit_create_v(&commitId,
                            _repo,
                            std::string("HEAD").c_str(),
                            signature,
                            signature,
                            nullptr,
                            message.c_str(),
                            tree,
                            parent ? 1 : 0,
                            parent) != 0) {
        throw std::runtime_error("Error creating a new commit\n");
    }

    git_index_free(index);
    git_tree_free(tree);
    git_signature_free(signature);
    git_reference_free(headReference);
    git_commit_free(parent);

    _branches = Branch::getAllBranches(this);
}

void git::Repository::addBranch(const std::string& branchName) {
    git_reference* branch = nullptr;
  
    git_object* lastObjectOnCurrentBranch = nullptr;
    git_commit* lastCommit = nullptr;

    git_reference* head = nullptr;

    if (git_repository_head(&head, _repo) != 0) {
        throw std::runtime_error("Failed to retrieve HEAD");
    }

    if (git_reference_peel(&lastObjectOnCurrentBranch, head, GIT_OBJECT_COMMIT) != 0) {
        git_reference_free(head);
        throw std::runtime_error("Error finding last commit on current branch.");
    }
    git_reference_free(head);
    
    lastCommit = reinterpret_cast<git_commit*>(lastObjectOnCurrentBranch);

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
