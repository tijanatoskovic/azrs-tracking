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
        void checkout(const Branch *targetBranch) const;
        std::string getBranchName() const;
        git_reference* getBranchReference() const;

        void merge(const std::vector<std::string>& refs, bool no_commit);

       private:
        git_reference *_branch;
        Repository *_repo;
        Commit *_lastCommit;

        Branch(git_reference *branch, Repository *repo);

        static std::unique_ptr<Branch> create(git_reference *branch, Repository *repo);
        void resolveHeads(const std::vector<std::string>& refs, std::vector<const git_annotated_commit*>& annotatedCommits) const;
        void performFastforward(const git_oid* target_oid, bool isUnborn);
        void performMerge(const std::vector<const git_annotated_commit*>& annotated_commits, bool noCommit);
        void createMergeCommit(git_index* index, const std::vector<const git_annotated_commit*>& annotatedCommits);
        void outputConflicts(git_index* index);
        void checkError(int err, const std::string& msg);
    };
}  // namespace git

#endif
