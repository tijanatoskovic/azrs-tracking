#ifndef BRANCH_HPP
#define BRANCH_HPP

#include <git2.h>

#include <string>
#include <vector>

#include "git/Commit/Commit.hpp"
#include "git/Repository/Repository.hpp"

namespace git {
    class Commit;
    class Repository;
    class Branch {
        friend class Repository;

       public:
        // TODO: Rule of 5
        Branch(const Branch &other);
        Branch(const Branch &&other) = delete;
        ~Branch();

        Branch &operator=(const Branch &)  = delete;
        Branch &operator=(const Branch &&) = delete;

        std::shared_ptr<git::Commit> getLastCommit() const;

        static std::vector<std::shared_ptr<Branch>> getAllBranches(Repository &repo);

       private:
        git_reference *_branch;
        Repository &_repo;
        std::shared_ptr<Commit> _lastCommit;

        static std::shared_ptr<Branch> create(git_reference *branch, Repository &repo);

       protected:
        Branch(git_reference *branch, Repository &repo);
    };
}  // namespace git
#endif
