#ifndef FILE_HPP
#define FILE_HPP

#include <string>
#include <filesystem>

namespace git {
    class File {
    public:
        File(const std::string& path);

        const std::string getPath() const;
        const std::string getName() const;
        const std::string getParent() const;

        bool operator<(const File &other) const;

    private:
        virtual int priority() const {
            return 2;
        }

        std::filesystem::path _path;
    };
}

#endif
