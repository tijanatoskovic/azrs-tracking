#ifndef COMMIT_HPP
#define COMMIT_HPP

#include <git2.h>
#include <string>
#include <vector>

namespace git {
    class Commit {
    public:
        Commit(const std::string &message);
        Commit(const Commit&) = delete;

        ~Commit();

        void addChild(const Commit &child);
        void addParent(const Commit &parent);
        
        Commit &operator=(const Commit&) = delete;

    private:
        std::string _message;
        std::vector<Commit> _parents;
        std::vector<Commit> _children;

        git_commit *_commit;

        Commit(git_commit *commit);
    };
}

#endif