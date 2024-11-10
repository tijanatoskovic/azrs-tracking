#include "git.hpp"

void git::init() {
    git_libgit2_init();
}

void git::shutdown() {
    git_libgit2_shutdown();
}
