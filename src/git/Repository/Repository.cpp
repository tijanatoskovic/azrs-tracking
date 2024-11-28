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

const git::Directory &git::Repository::getDirectory() const {
    return this->_dir;
}

const std::vector<std::unique_ptr<git::Branch>> &git::Repository::getBranches() const {
    return _branches;
}

git::Commit *git::Repository::getInitialCommit() const {
    return _initialCommit;
}
