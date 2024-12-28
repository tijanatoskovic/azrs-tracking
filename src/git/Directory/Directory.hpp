#ifndef DIRECTORY_HPP
#define DIRECTORY_HPP

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "git/File/File.hpp"

namespace git {
    class Directory : public File {
       public:
        using Callback = std::function<void(Type type, const std::string&)>;

        Directory(const std::string& dirPath, Repository* repo);
        const std::vector<std::unique_ptr<File>>& getFiles() const;

        [[nodiscard]] Status getStatus() const override;

        void recurse(const Callback& callback) const;

       private:
        int priority() const override {
            return 1;
        }

        std::vector<std::unique_ptr<File>> _files;
    };
}  // namespace git

#endif
