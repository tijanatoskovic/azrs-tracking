#ifndef COMMIT_HPP
#define COMMIT_HPP

#include <git2.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "git/Branch/Branch.hpp"
#include "git/Repository/Repository.hpp"

namespace git {
    class Branch;
    class Repository;
    class Commit {
        friend class Branch;

    public:
        // TODO: Rule of 5
        Commit(const Commit &)  = delete;
        Commit(const Commit &&) = delete;
        ~Commit();

        Commit &operator=(const Commit &)  = delete;
        Commit &operator=(const Commit &&) = delete;

        std::string getHash() const;

    private:
        git_commit *_commit;
        std::string _message;

        std::vector<std::weak_ptr<Commit>> _parents;
        std::vector<std::weak_ptr<Commit>> _children;

        static std::shared_ptr<Commit> create(git_commit *commit, git::Repository &repo);
        static std::string getHash(git_commit *commit);

    protected:
        Commit(git_commit *commit);
    };
}  // namespace git

#endif
