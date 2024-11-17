#include "Directory.hpp"
#include "../File/File.hpp"

#include <vector>
#include <iostream>
#include <algorithm>
#include <sys/stat.h>
#include <filesystem>

git::Directory::Directory(const std::string& dirPath) : File(dirPath) {
    for (const auto& entry : std::filesystem::directory_iterator(dirPath)) {
        if (entry.is_directory()) {
            if(entry.path().filename().string() == ".git")
                continue;
            auto newDir = std::make_shared<Directory>(entry.path().string());
             _files.push_back(newDir);
        } else if (entry.is_regular_file()) {
            auto newFile = std::make_shared<File>(entry.path().string());
            _files.push_back(newFile);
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
