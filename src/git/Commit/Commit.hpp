#ifndef COMMIT_HPP
#define COMMIT_HPP

#include <git2.h>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "git/Branch/Branch.hpp"
#include "git/Repository/Repository.hpp"
#include <memory>
#include <chrono>
#include "git/Author/Author.hpp"


namespace git {
    class Branch;
    class Repository;
    class Commit {
        friend class Branch;

    public:
        Commit(const Commit &other) = delete;
        Commit(const Commit &&other) = delete;

        ~Commit();

        Commit &operator=(const Commit &other) = delete;
        Commit &operator=(const Commit &&other) = delete;
        bool operator<(const Commit &other) const;

        std::string getHash() const;
        std::vector<std::weak_ptr<Commit>> getChildren() const;
        std::vector<std::weak_ptr<Commit>> getParents() const;
        std::chrono::system_clock::time_point getTimestamp() const;
        git::Author getAuthor() const;
        std::string getMessage() const;

    private:
        git_commit *_commit;

        std::vector<std::weak_ptr<Commit>> _parents;
        std::vector<std::weak_ptr<Commit>> _children;

        Commit(git_commit *commit);

        static std::shared_ptr<Commit> create(git_commit *commit, git::Repository &repo);
        static std::string getHash(git_commit *commit);
    };
}  // namespace git

#endif
