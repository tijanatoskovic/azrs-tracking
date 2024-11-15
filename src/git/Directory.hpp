#pragma once 

#include <vector>
#include <string>
#include "File.hpp"

class Directory : public File {
public:
    Directory(const std::string& dirPath);
    const std::vector<File>& getFiles() const;

private:
    std::vector<File> _files;
};
