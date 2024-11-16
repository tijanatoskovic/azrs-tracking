#include "Repository.hpp"
#include <stdexcept>
#include <memory>
#include <iostream>

git::Repository::Repository(const std::string &path) {
    if (git_repository_open(&_repo, path.c_str()) != 0) {
        throw std::runtime_error("Error! Failed to open a repository on path: " + path);
    }
}

git::Repository::~Repository() {
    git_repository_free(_repo);
}

std::string git::Repository::getPath() const {
    const char *path = git_repository_path(_repo);

    if (path == nullptr) {
        throw std::runtime_error("Error! Failed to retrieve repository path.");
    }

    std::string p(path);
    std::size_t found = p.find(".git/");

    return p.substr(0, found);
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

git::Repository::Repository(git_repository *repo) : _repo(repo) {
    if (!_repo) {
        throw std::invalid_argument("Error! Repository pointer cannot be null.");
    }
}
