#ifndef REPOSITORY_HPP
#define REPOSITORY_HPP

#include "File.hpp"
#include "Directory.hpp"

#include <git2.h>
#include <string>
#include <vector>

namespace git {
    class Repository {
    public:
        Repository(const std::string &path);
        ~Repository();
        std::string getPath() const;
        Repository(const Repository&) = delete;
        Repository &operator=(const Repository&) = delete;

        Directory get_all_files();
    private:
        git_repository *_repo;
        Repository(git_repository *repo);
    };
}

#endif
