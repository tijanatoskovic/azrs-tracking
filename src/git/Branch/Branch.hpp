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
            const char **heads;
            size_t heads_count;

            git_annotated_commit **annotated;
            size_t annotated_count;
        };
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
        void merge(const std::string& mergingBranch, bool noCommit) const;
        void rebase(Branch *targetBranch);

        [[nodiscard]] Repository *getRepository() const;
        void checkout() const;
        [[nodiscard]] std::string getBranchName() const;
        [[nodiscard]] git_reference *getBranchReference() const;

       private:
        Repository *_repo;
        Commit *_lastCommit;

        Branch(git_reference *branch, Repository *repo);

        static std::unique_ptr<Branch> create(git_reference *branch, Repository *repo);
        void resolveHeads(merge_options *opts) const;
        void performFastforward(const git_oid *target_oid, int isUnborn) const;
        void createMergeCommit(git_index *index, const merge_options *opts) const;
        static void outputConflicts(git_index *index);
        static void checkError(int err, const std::string &msg);
        int resolveRefish(git_annotated_commit **commit, const char *refish) const;
    };
}  // namespace git

#endif
