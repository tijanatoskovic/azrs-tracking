#include "File.hpp"

#include "git/Repository/Repository.hpp"
#include "git/git.hpp"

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
    if (auto statuses = _repo->getFileStatus(); statuses.contains(_path)) {
        return statuses[_path];
    }

    return Status::CURRENT;
}

bool git::File::operator<(const File& other) const {
    const auto f1 = std::make_pair(priority(), _path);
    const auto f2 = std::make_pair(other.priority(), other._path);
    return f1 < f2;
}
