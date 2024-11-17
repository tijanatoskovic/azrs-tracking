#include "File.hpp"

git::File::File(const std::string& path) : _path(canonical(std::filesystem::path(path))) {}


const std::string git::File::getPath() const {
    return _path;
}

const std::string git::File::getName() const {
    return _path.filename().string();
}

const std::string git::File::getParent() const {
    return _path.parent_path().string();
}

bool git::File::operator<(const File& other) const {
    auto f1 = std::make_pair(priority(), _path);
    auto f2 = std::make_pair(other.priority(), other._path);
    return f1 < f2;
}
