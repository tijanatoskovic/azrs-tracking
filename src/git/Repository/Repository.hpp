#ifndef REPOSITORY_HPP
#define REPOSITORY_HPP

#include "../File/File.hpp"
#include "../Directory/Directory.hpp"

#include <git2.h>
#include <string>
#include <vector>

namespace git {
    class Repository {
    public:
        Repository(const std::string &path);
        Repository(const Repository&) = delete;

        ~Repository();

        Repository &operator=(const Repository&) = delete;

        std::string getPath() const;
        Directory get_all_files();

        static std::string cloneRepository(const std::string &url, const std::string &path);
        static std::string newRepository(const std::string &path);

        Directory getDirectory();
    private:
        git_repository *_repo;
        Repository(git_repository *repo);
        Directory _dir;
    };
}

#endif
