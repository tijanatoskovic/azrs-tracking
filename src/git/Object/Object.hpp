#ifndef OBJECT_HPP
#define OBJECT_HPP

#include <git2.h>

namespace git {
    class Repository;
    class Branch;
    class Commit;
    class File;
    class RepositoryConfig;

    class Object {
       protected:
        Object() : _repo(nullptr), _branch(nullptr), _commit(nullptr) {}

        git_repository *_repo;
        git_reference *_branch;
        git_commit *_commit;

        friend class Repository;
        friend class Branch;
        friend class Commit;
        friend class File;
        friend class RepositoryConfig;
    };
}  // namespace git

#endif  // OBJECT_HPP
