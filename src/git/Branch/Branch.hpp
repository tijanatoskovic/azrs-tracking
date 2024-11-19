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
        Branch(const Branch &other);
        Branch(const Branch &other, Repository &repo);
        Branch(const Branch &&other);
        Branch(const Branch &&other, Repository &repo);

        ~Branch();

        Branch &operator=(const Branch &other);
        Branch &operator=(const Branch &&other);

        std::shared_ptr<git::Commit> getLastCommit() const;

        static std::vector<std::shared_ptr<Branch>> getAllBranches(Repository &repo);

       private:
        git_reference *_branch;
        Repository &_repo;
        std::shared_ptr<Commit> _lastCommit;

        Branch(git_reference *branch, Repository &repo);

        static std::shared_ptr<Branch> create(git_reference *branch, Repository &repo);
    };
}  // namespace git

#endif
