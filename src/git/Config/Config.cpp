#include "Config.hpp"

#include "git/Repository/Repository.hpp"

git::Config::Config() {
    check(git_config_open_default(&_config), "Error opening config file");
}

git::Config::Config(const Repository *repo) {
    git_repository_config(&_config, repo->_repo);
}

git::Config::~Config() {
    git_config_free(_config);
}

