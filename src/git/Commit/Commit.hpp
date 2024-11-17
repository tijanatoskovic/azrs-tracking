#ifndef COMMIT_HPP
#define COMMIT_HPP

#include <git2.h>
#include <string>
#include <vector>
#include <memory>

namespace git {
    class Commit {
    public:
        Commit(const std::string &message);
        Commit(const Commit&) = delete;

        ~Commit();

        void addChild(const std::shared_ptr<Commit> &child);
        void addParent(const std::shared_ptr<Commit> &parent);
        
        Commit &operator=(const Commit&) = delete;

    private:
        std::string _message;
        std::vector<std::shared_ptr<Commit>> _parents;
        std::vector<std::shared_ptr<Commit>> _children;

        git_commit *_commit;

        Commit(git_commit *commit);
    };
}

#endif