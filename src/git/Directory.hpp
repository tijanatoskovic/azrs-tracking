#pragma once 

#include <vector>
#include <string>
#include "File.hpp"

class Directory : public File {
public:
    Directory(const std::string& dirPath);
    ~Directory();
    const std::vector<File>& getFiles() const;
    void addFile(const File& file);

private:
    std::vector<File> _files;
    void traverseDirectory(const std::string& path);
};
