#include "Directory.hpp"
#include "File.hpp"

#include <vector>
#include <iostream>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include <filesystem>

Directory::Directory(const std::string& dirPath) : File(dirPath) {
    traverseDirectory(dirPath);
}

Directory::~Directory() {
    _files.clear();
}

void Directory::addFile(const File& file) {
    _files.push_back(file);
}

void Directory::traverseDirectory(const std::string& path) {
    try {
        bool isEmpty = false;
        for (const auto& entry : std::filesystem::directory_iterator(path)) {
            if (entry.is_directory()) {
                traverseDirectory(entry.path().string());
            } else if (entry.is_regular_file()) {
                File newFile(entry.path().string());
                addFile(newFile);
            }
        }

        if(isEmpty) {
            std::cout << "Directory is empty: " << path << std::endl;
        }
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Error traversing directory: " << e.what() << std::endl;
    }
}

const std::vector<File>& Directory::getFiles() const {
    return _files;
}
