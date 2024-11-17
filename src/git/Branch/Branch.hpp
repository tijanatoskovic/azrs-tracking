#ifndef BRANCH_HPP
#define BRANCH_HPP

#include "../Commit/Commit.hpp"
#include "../Repository/Repository.hpp"

#include <string>
#include <git2.h>
#include <vector>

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