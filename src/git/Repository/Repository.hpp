#ifndef REPOSITORY_HPP
#define REPOSITORY_HPP

#include "../File/File.hpp"
#include "../Directory/Directory.hpp"
#include "../Branch/Branch.hpp"
#include "../Commit/Commit.hpp"

#include <git2.h>
#include <string>
#include <vector>
#include <unordered_map>
namespace git {
    class Commit;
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
        friend class Branch;
    private:
        git_repository *_repo;
        Repository(git_repository *repo);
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
