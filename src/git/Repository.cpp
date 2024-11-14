#include "Repository.hpp"
#include <stdexcept>

git::Repository::Repository(const std::string &path) {
    if (git_repository_open(&_repo, path.c_str()) != 0) {
        throw std::runtime_error("Error! Failed to open a repository on path: " + path);
    }
}

git::Repository::~Repository() {
    if (_repo) {
        git_repository_free(_repo);
    }
}

std::string git::Repository::getPath() const {
    if (!_repo) {
        throw std::runtime_error("Error! Repository is not initialized.");
    }

    const char *path = git_repository_path(_repo);

    if (path == nullptr) {
        throw std::runtime_error("Error! Failed to retrieve repository path.");
    }

    return std::string(path);
}

git::Repository::Repository(git_repository *repo) : _repo(repo) {
    if (!_repo) {
        throw std::invalid_argument("Error! Repository pointer cannot be null.");
    }
}
