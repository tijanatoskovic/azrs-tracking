#include "Directory.hpp"

#include <algorithm>
#include <filesystem>
#include <vector>

#include "git/Repository/Repository.hpp"

git::Directory::Directory(const std::string& dirPath, Repository* repo) : File(dirPath, repo) {
    for (const auto& entry : std::filesystem::directory_iterator(dirPath)) {
        if (entry.is_directory()) {
            if (entry.path().filename().string() == ".git") {
                continue;
            }

            _files.push_back(std::make_unique<Directory>(entry.path(), repo));
        } else if (entry.is_regular_file()) {
            _files.push_back(std::make_unique<File>(entry.path(), repo));
        }
    }

    std::ranges::sort(_files, [](const std::unique_ptr<File>& a, const std::unique_ptr<File>& b) {
        return *a < *b;
    });
}

const std::vector<std::unique_ptr<git::File>>& git::Directory::getFiles() const {
    return _files;
}

git::File::Status git::Directory::getStatus() const {
    auto statuses = _repo->getFileStatus();
    if (statuses.contains(_path)) {
        return statuses[_path];
    }

    auto combined = Status::CURRENT;
    for (const auto& file : _files) {
        combined = std::max(combined, file->getStatus());
    }

    statuses[_path] = combined;
    return combined;
}

void git::Directory::recurse(const Callback& callback) const {
    callback(Type::DIRECTORY, _path);

    for (const auto& file : _files) {
        if (const auto* dir = dynamic_cast<const Directory*>(file.get())) {
            dir->recurse(callback);
        } else {
            callback(Type::FILE, _path);
        }
    }
}
