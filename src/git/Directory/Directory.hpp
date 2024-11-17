#ifndef DIRECTORY_HPP
#define DIRECTORY_HPP

#include <vector>
#include <string>
#include <memory>

#include "git/File/File.hpp"

namespace git {
    class Directory : public File {
    public:
        Directory(const std::string& dirPath);
        const std::vector<std::shared_ptr<File>>& getFiles() const;

    private:
        int priority() const override {
            return 1;
        }

        std::vector<std::shared_ptr<File>> _files;
    };
}

#endif
