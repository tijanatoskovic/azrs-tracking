#include "Directory.hpp"

#include <algorithm>
#include <filesystem>
#include <vector>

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
    git::File::Status combinedStatus = git::File::Status::CURRENT;

    for (const auto& file : _files) {
        combinedStatus = combineStatus(combinedStatus, file->getStatus());
    }

    return combinedStatus;
}

git::File::Status git::Directory::combineStatus(git::File::Status current, git::File::Status child) const {
    if (current == Status::CURRENT && (child == Status::MODIFIED || child == Status::ADDED)) {
        return Status::MODIFIED;
    }
    if (current == git::File::Status::MODIFIED || child == git::File::Status::MODIFIED) {
        return git::File::Status::MODIFIED;
    }
    if (current == git::File::Status::ADDED || child == git::File::Status::ADDED) {
        return git::File::Status::ADDED;
    }
    if (current == git::File::Status::CURRENT && child == git::File::Status::CURRENT) {
        return git::File::Status::CURRENT;
    }

    return git::File::Status::IGNORED;
}
