#include "Directory.hpp"
#include "File.hpp"

#include <vector>
#include <iostream>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include <filesystem>

Directory::Directory(const std::string& dirPath) : File(dirPath) {
    try {
        for (const auto& entry : std::filesystem::directory_iterator(dirPath)) {
            if (entry.is_directory()) {
                if(entry.path().filename().string() == ".git")
                    continue;
                Directory newDir (entry.path().string());
                _files.push_back(newDir);
            } else if (entry.is_regular_file()) {
                File newFile(entry.path().string());
                _files.push_back(newFile);
            }
        }

    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Error traversing directory: " << e.what() << std::endl;
    }
}



const std::vector<File>& Directory::getFiles() const {
    return _files;
}
