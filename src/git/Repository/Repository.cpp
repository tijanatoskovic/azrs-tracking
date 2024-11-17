#include "Repository.hpp"
#include <stdexcept>
#include <memory>
#include <iostream>

git::Repository::Repository(const std::string &path) : _dir(path) {
    if (git_repository_open(&_repo, path.c_str()) != 0) {
        throw std::runtime_error("Error! Failed to open a repository on path: " + path);
    }
    //traverseTree();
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

git::Directory git::Repository::getDirectory() {
    return this->_dir;
}
/*
std::string git::Repository::getCommitHash(const git_oid* oid) const {
    char oidStr[GIT_OID_HEXSZ + 1];
    git_oid_tostr(oidStr, sizeof(oidStr), oid);
    return std::string(oidStr);
}
void git::Repository::traverseTree() {
    std::vector<git::Branch> branches = git::Branch::getAllBranches(*this);

    for (const auto& branch : branches) {
        git_commit* commit = branch.getLastCommit();
        if (!commit) {
            continue;
        }
        while (commit) {
            std::string hash = getCommitHash(git_commit_id(commit));

            if (_commits.find(hash) != _commits.end()) {
                break;
            }
            _commits[hash] = std::make_shared<git::Commit>(commit);
            size_t parentCount = git_commit_parentcount(commit);
            if (parentCount > 0) {
                for(size_t i = 0; i < parentCount; ++i) {
                    git_commit* parent = nullptr;
                    if (git_commit_parent(&parent, commit, i) != 0) {
                        throw std::runtime_error("Failed to get parent commit");
                    }
                    _commits[hash]->addParent(_commits[getCommitHash(git_commit_id(parent))]);
                    _commits[getCommitHash(git_commit_id(parent))]->addChild(_commits[hash]);

                    git_commit_free(parent);
                }
                if (git_commit_parent(&commit, commit, 0) != 0) {
                    break;
                } 
            } else {
                _initialCommit = _commits[hash];
                break;
            }

        }
        git_commit_free(commit);   
    }

}
*/