#ifndef FILE_HPP
#define FILE_HPP

#include <git2/status.h>

#include <filesystem>
#include <string>

namespace git {
    class Repository;
    class File {
       public:
        enum class Status { MODIFIED, ADDED, CURRENT, IGNORED };

        File(const std::string &path, Repository *repo);

        const std::string getPath() const;
        const std::string getName() const;
        const std::string getParent() const;

        bool operator<(const File &other) const;

        virtual Status getStatus() const;

       private:
        virtual int priority() const {
            return 2;
        }

        std::filesystem::path _path;
        Repository *_repo;
    };
}  // namespace git

#endif
