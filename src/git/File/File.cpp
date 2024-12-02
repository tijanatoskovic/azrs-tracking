#include "File.hpp"

#include <unordered_map>

#include "git/Repository/Repository.hpp"

git::File::File(const std::string& path, Repository* repo)
    : _path(canonical(std::filesystem::path(path))), _repo(repo) {}

std::string git::File::getPath() const {
    return _path;
}

std::string git::File::getName() const {
    return _path.filename();
}

std::string git::File::getParent() const {
    return _path.parent_path();
}

git::File::Status git::File::getStatus() const {
    int isIgnored = 0;
    if (git_ignore_path_is_ignored(&isIgnored, _repo->_repo, _path.c_str()) != 0) {
        throw std::runtime_error("Error checking if file is ignored.");
    }

    if (isIgnored) {
        return Status::IGNORED;
    }

    auto statuses = _repo->getFileStatus();
    if (statuses.contains(_path)) {
        return statuses[_path];
    }

    return Status::CURRENT;
}

bool git::File::operator<(const File& other) const {
    auto f1 = std::make_pair(priority(), _path);
    auto f2 = std::make_pair(other.priority(), other._path);
    return f1 < f2;
}
