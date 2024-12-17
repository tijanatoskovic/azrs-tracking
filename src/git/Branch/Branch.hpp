#ifndef BRANCH_HPP
#define BRANCH_HPP

#include <git2.h>

#include <memory>
#include <vector>

#include "git/Commit/Commit.hpp"
#include "git/Object/Object.hpp"
#include "git/Repository/Repository.hpp"

namespace git {
    class Branch : public Object {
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
        static bool isMerged(const std::string& branch1, const std::string& branch2, Repository *repo);

        Repository *getRepository() const;
        void checkout() const;
        std::string getBranchName() const;

       private:
        Repository *_repo;
        Commit *_lastCommit;

        Branch(git_reference *branch, Repository *repo);

        static std::unique_ptr<Branch> create(git_reference *branch, Repository *repo);
    };
}  // namespace git

#endif
