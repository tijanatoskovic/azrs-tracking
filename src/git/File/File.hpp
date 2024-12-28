#ifndef FILE_HPP
#define FILE_HPP

#include <filesystem>
#include <string>

namespace git {
    class Repository;

    class File {
       public:
        enum class Status { CURRENT, IGNORED, ADDED, MODIFIED, DELETED };
        enum class Type { DIRECTORY, FILE };

        File(const std::string &path, Repository *repo);

        virtual ~File() = default;

        std::string getPath() const;
        std::string getName() const;
        std::string getParent() const;

        bool operator<(const File &other) const;

        [[nodiscard]] virtual Status getStatus() const;

       private:
        virtual int priority() const {
            return 2;
        }

       protected:
        std::filesystem::path _path;
        Repository *_repo;
    };
}  // namespace git

#endif
