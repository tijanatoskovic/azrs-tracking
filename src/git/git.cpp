#include "git.hpp"

#include <git2.h>

void git::init() {
    git_libgit2_init();
}

void git::shutdown() {
    git_libgit2_shutdown();
}
