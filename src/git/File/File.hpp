#ifndef FILE_HPP
#define FILE_HPP

#include <git2/status.h>

#include <filesystem>
#include <string>
#include <unordered_map>

namespace git {
    class Repository;
    class File {
       public:
        enum class Status { MODIFIED, ADDED, CURRENT, IGNORED };

        File(const std::string &path, Repository *repo);

        virtual ~File() = default;

        std::string getPath() const;
        std::string getName() const;
        std::string getParent() const;

        bool operator<(const File &other) const;

        Status getStatus() const;

        static std::unordered_map<std::string, git::File::Status> getFilesStatus(Repository * repo);

       private:
        virtual int priority() const {
            return 2;
        }

        std::filesystem::path _path;
        Repository *_repo;
    };
}  // namespace git

#endif
