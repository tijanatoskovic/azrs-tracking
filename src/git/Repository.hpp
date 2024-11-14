#ifndef REPOSITORY_HPP
#define REPOSITORY_HPP

#include <git2.h>
#include <string>

namespace git {
    class Repository {
    public:
        Repository(const std::string &path);
        ~Repository();
        std::string getPath() const;
        Repository(const Repository&) = delete;
        Repository &operator=(const Repository&) = delete;
    private:
        git_repository *_repo;
        Repository(git_repository *repo);
    };
}

#endif