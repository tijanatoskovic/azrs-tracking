#ifndef REPOSITORY_HPP
#define REPOSITORY_HPP

#include <git2.h>

#include <string>
#include <unordered_map>
#include <vector>

#include "git/Branch/Branch.hpp"
#include "git/Commit/Commit.hpp"
#include "git/Directory/Directory.hpp"

namespace git {
    class Commit;
    class Branch;
    class File;
    class Repository {
       public:
        explicit Repository(const std::string &path);
        Repository(const Repository &other) = delete;
        Repository(Repository &&other) noexcept;

        ~Repository();

        Repository &operator=(const Repository &other) = delete;
        Repository &operator=(Repository &&other) noexcept;

        static std::string cloneRepository(const std::string &url, const std::string &path);
        static std::string newRepository(const std::string &path);
        void commit(const std::string &message, const Author &author);
        void addBranch(const std::string &branchName);
        const Directory &getDirectory() const;
        const std::vector<std::unique_ptr<Branch>> &getBranches() const;
        Commit *getInitialCommit() const;

        friend class Branch;

       private:
        git_repository *_repo;
        Directory _dir;
        std::vector<std::unique_ptr<Branch>> _branches;
        Commit *_initialCommit;
        std::unordered_map<std::string, std::unique_ptr<Commit>> _allCommits;

        friend class Commit;
        friend class File;
    };
}  // namespace git

#endif
