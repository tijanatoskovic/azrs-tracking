#ifndef COMMIT_HPP
#define COMMIT_HPP

#include <git2.h>

#include <chrono>
#include <set>
#include <string>

#include "git/Author/Author.hpp"
#include "git/Repository/Repository.hpp"

namespace git {
    class Branch;
    class Repository;

    class Commit {
        friend class Branch;

       public:
        Commit(const Commit &other)  = delete;
        Commit(const Commit &&other) = delete;

        ~Commit();

        Commit &operator=(const Commit &other)  = delete;
        Commit &operator=(const Commit &&other) = delete;
        bool operator<(const Commit &other) const;

        struct Comparator {
            bool operator ()(const Commit* lhs, const Commit* rhs) const;
        };
        using set = std::set<Commit *, Comparator>;

        [[nodiscard]] std::string getHash() const;
        [[nodiscard]] set getChildren() const;
        [[nodiscard]] set getParents() const;
        [[nodiscard]] std::chrono::system_clock::time_point getTimestamp() const;
        [[nodiscard]] Author getAuthor() const;
        [[nodiscard]] std::string getMessage() const;

       private:
        git_commit *_commit;

        set _parents;
        set _children;

        explicit Commit(git_commit *commit);

        static Commit *create(git_commit *commit, Repository *repo);
        static std::string getHash(const git_commit *commit);
    };
}  // namespace git

#endif
