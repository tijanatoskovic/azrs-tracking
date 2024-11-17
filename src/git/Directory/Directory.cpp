#include "Directory.hpp"

#include <vector>
#include <iostream>
#include <algorithm>
#include <filesystem>

git::Directory::Directory(const std::string& dirPath) : File(dirPath) {
    for (const auto& entry : std::filesystem::directory_iterator(dirPath)) {
        if (entry.is_directory()) {
            if(entry.path().filename().string() == ".git")
                continue;

             _files.push_back(std::make_shared<Directory>(entry.path()));
        } else if (entry.is_regular_file()) {
            _files.push_back(std::make_shared<File>(entry.path()));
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
