#ifndef BRANCH_HPP
#define BRANCH_HPP

#include <git2.h>

#include <memory>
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
        Branch(const Branch &other, Repository *repo);
        Branch(Branch &&other) noexcept;
        Branch(Branch &&other, Repository *repo);

        ~Branch();

        Branch &operator=(const Branch &other);
        Branch &operator=(Branch &&other) noexcept;

        [[nodiscard]] Commit *getLastCommit() const;

        static std::vector<std::unique_ptr<Branch>> getAllBranches(Repository *repo);

        Repository *getRepository() const;
        void checkout(const git::Branch *targetBranch);
        std::string getBranchName() const;

        void executeMerge(Branch* targetBranch);
        bool performFastforward(Branch* targetBranch);
        void executeMergeCommit();
        std::vector<std::string> getConflictingFiles() const;

       private:
        git_reference *_branch;
        Repository *_repo;
        Commit *_lastCommit;

        Branch(git_reference *branch, Repository *repo);

        static std::unique_ptr<Branch> create(git_reference *branch, Repository *repo);
    };
}  // namespace git

#endif
