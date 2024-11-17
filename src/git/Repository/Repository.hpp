#ifndef REPOSITORY_HPP
#define REPOSITORY_HPP

#include <git2.h>
#include <string>
#include <vector>
#include <unordered_map>

#include "git/File/File.hpp"
#include "git/Directory/Directory.hpp"
#include "git/Branch/Branch.hpp"
#include "git/Commit/Commit.hpp"

namespace git {
    class Commit;
    class Repository {
    public:
        Repository(const std::string &path);
        Repository(const Repository&) = delete;

        ~Repository();

        Repository &operator=(const Repository&) = delete;

        static std::string cloneRepository(const std::string &url, const std::string &path);
        static std::string newRepository(const std::string &path);

        Directory getDirectory();
        friend class Branch;
    private:
        git_repository *_repo;
        Directory _dir;
        /*        
        std::unordered_map<std::string, std::shared_ptr<Commit>> _commits;
        std::shared_ptr<Commit> _initialCommit;
        std::string getCommitHash(const git_oid* oid) const;
        void traverseTree();
        */
    };
}

#endif
