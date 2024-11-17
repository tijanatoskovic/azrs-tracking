#include "Repository.hpp"

#include <stdexcept>

git::Repository::Repository(const std::string &path) : _dir(path) {
    if (git_repository_open(&_repo, path.c_str()) != 0) {
        throw std::runtime_error("Error! Failed to open a repository on path: " + path);
    }

    _branches = git::Branch::getAllBranches(*this);
}

git::Repository::~Repository() {
    git_repository_free(_repo);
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

const git::Directory &git::Repository::getDirectory() const { return this->_dir; }
const std::vector<std::shared_ptr<git::Branch>> &git::Repository::getBranches() const { return _branches; }
const std::shared_ptr<git::Commit> &git::Repository::getInitialCommit() const { return _initialCommit; }
