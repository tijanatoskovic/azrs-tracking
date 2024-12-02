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

        [[nodiscard]] Status getStatus() const override;

       private:
        int priority() const override {
            return 1;
        }

        std::vector<std::unique_ptr<File>> _files;
    };
}  // namespace git

#endif
