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
        struct merge_options {
            std::vector<std::string> heads;
            std::vector<git_annotated_commit *> annotated;
        };

        Branch(const Branch &other)     = delete;
        Branch(Branch &&other) noexcept = delete;

        ~Branch();

        Branch &operator=(const Branch &other)     = delete;
        Branch &operator=(Branch &&other) noexcept = delete;

        [[nodiscard]] std::string getName() const;
        [[nodiscard]] Repository *getRepository() const;
        [[nodiscard]] Commit *getLastCommit() const;

        void merge(const std::string &mergingBranch, bool createCommit) const;
        void rebase(const Branch *targetBranch) const;
        void checkout() const;

        static std::vector<std::unique_ptr<Branch>> getAllBranches(Repository *repo);

       private:
        Repository *_repo;
        Commit *_lastCommit;

        Branch(git_reference *branch, Repository *repo);

        static std::unique_ptr<Branch> create(git_reference *branch, Repository *repo);
        void resolveHeads(merge_options *opts) const;
        void performFastforward(const git_oid *target_oid, int isUnborn) const;
        void createMergeCommit(git_index *index, const merge_options *opts) const;
        git_annotated_commit *resolveRefish(const char *refish) const;
    };
}  // namespace git

#endif
