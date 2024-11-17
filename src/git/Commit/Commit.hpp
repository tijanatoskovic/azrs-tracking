#ifndef COMMIT_HPP
#define COMMIT_HPP

#include <git2.h>
#include <string>

namespace git {
    class Commit {
    public:
        Commit(git_commit *commit);
        ~Commit();
        Commit(const Commit&) = delete;
        Commit &operator=(const Commit&) = delete;
    private:
        git_commit *_commit;
    };
}

#endif