#include "git.hpp"

#include <git2.h>

#include <ranges>
#include <stdexcept>

void git::init() {
    git_libgit2_init();
}

void git::shutdown() {
    git_libgit2_shutdown();
}

void git::check(const int err, const std::string &error) {
    if (err != GIT_OK) {
        throw std::runtime_error(error + ": " + git_error_last()->message);
    }
}

void git::Deferer::operator()(const std::function<void()> &func) {
    _funcs.push_back(func);
}

git::Deferer::~Deferer() {
    for (auto &func : std::ranges::reverse_view(_funcs)) {
        func();
    }
}
