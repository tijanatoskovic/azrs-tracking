#pragma once

#include <string>

class File {
public:
    File(const std::string& path);
    ~File();

    const std::string& getPath() const;
    const std::string getName() const;
    const std::string getParent() const;

private:
    std::string _path;
    std::string _name;
    std::string _parent;
};
