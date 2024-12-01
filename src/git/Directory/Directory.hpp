#ifndef DIRECTORY_HPP
#define DIRECTORY_HPP

#include <memory>
#include <string>
#include <vector>

#include "git/File/File.hpp"

namespace git {
    class Repository;
    class Directory : public File {
       public:
        Directory(const std::string& dirPath, Repository* repo);
        const std::vector<std::unique_ptr<File>>& getFiles() const;

        Status getStatus() const;

       private:
        int priority() const override {
            return 1;
        }

        std::vector<std::unique_ptr<File>> _files;
        git::File::Status combineStatus(git::File::Status current, git::File::Status previous) const;
    };
}  // namespace git

#endif
