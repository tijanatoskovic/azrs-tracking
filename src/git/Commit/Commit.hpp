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
        Commit(const Commit &other);
        Commit(const Commit &&other);

        ~Commit();

        Commit &operator=(const Commit &other);
        Commit &operator=(const Commit &&other);

        std::string getHash() const;

    private:
        git_commit *_commit;

        std::vector<std::weak_ptr<Commit>> _parents;
        std::vector<std::weak_ptr<Commit>> _children;

        static std::shared_ptr<Commit> create(git_commit *commit, git::Repository &repo);
        static std::string getHash(git_commit *commit);

    protected:
        Commit(git_commit *commit);
    };
}  // namespace git

#endif
