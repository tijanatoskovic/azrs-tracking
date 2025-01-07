#ifndef COMMIT_HPP
#define COMMIT_HPP

#include <git2.h>

#include <chrono>
#include <set>
#include <string>

#include "git/Author/Author.hpp"
#include "git/Branch/Branch.hpp"
#include "git/Object/Object.hpp"

namespace git {
    class Commit : public Object {
       public:
        Commit(const Commit &other)  = delete;
        Commit(const Commit &&other) = delete;

        ~Commit();

        Commit &operator=(const Commit &other)  = delete;
        Commit &operator=(const Commit &&other) = delete;
        bool operator<(const Commit &other) const;

        struct Comparator {
            bool operator()(const Commit *lhs, const Commit *rhs) const;
        };
        using set = std::set<Commit *, Comparator>;

        [[nodiscard]] std::string getHash() const;
        [[nodiscard]] set getChildren() const;
        [[nodiscard]] set getParents() const;
        [[nodiscard]] std::chrono::system_clock::time_point getTimestamp() const;
        [[nodiscard]] Author getAuthor() const;
        [[nodiscard]] std::string getMessage() const;

        void amend(const Author &author, const std::string &msg) const;
        void setHead() const;
        void revert(const Author &author, const std::string &msg) const;
        Repository *getRepository() const;

       private:
        git_commit *_commit;
        Repository *_repo;

        set _parents;
        set _children;

        Commit(git_commit *commit, Repository *repo);

        static Commit *create(git_commit *commit, Repository *repo);
        static std::string getHash(const git_commit *commit);
        static bool isMerged(const git_commit *commit1, const git_commit *commit2,
                             Repository *repo);
        friend class Branch;
    };
}  // namespace git

#endif
