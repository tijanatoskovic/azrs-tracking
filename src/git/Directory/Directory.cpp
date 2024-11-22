#include "Directory.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <vector>

git::Directory::Directory(const std::string& dirPath, Repository* repo) : File(dirPath, repo) {
    for (const auto& entry : std::filesystem::directory_iterator(dirPath)) {
        if (entry.is_directory()) {
            if (entry.path().filename().string() == ".git") {
                continue;
            }

            _files.push_back(std::make_shared<Directory>(entry.path(), repo));
        } else if (entry.is_regular_file()) {
            _files.push_back(std::make_shared<File>(entry.path(), repo));
        }
    }

    std::sort(_files.begin(), _files.end(),
              [](const std::shared_ptr<git::File>& a, const std::shared_ptr<git::File>& b) {
                  return *a < *b;  // Upoređivanje preko priority()
              });
}

const std::vector<std::shared_ptr<git::File>>& git::Directory::getFiles() const {
    return _files;
}

git::File::Status git::Directory::getStatus() const {
    return Status::CURRENT;
}
