#ifndef BRANCH_HPP
#define BRANCH_HPP

#include <string>
#include <git2.h>
#include <vector>

#include "git/Commit/Commit.hpp"
#include "git/Repository/Repository.hpp"

namespace git {
class Repository;
class Branch {
    public:
        Branch(const Branch& other);
        ~Branch();
        Branch &operator=(const Branch&) = delete;
        static std::vector<Branch> getAllBranches(const Repository &repo);
        friend class Repository;

    private:
        git_reference* _branch;  
        Branch(git_reference* branch);
        git_commit* getLastCommit() const;
    };
}
#endif