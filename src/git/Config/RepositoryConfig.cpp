#include "RepositoryConfig.hpp"

#include "git/Repository/Repository.hpp"

git::RepositoryConfig::RepositoryConfig(const Repository *repo)
    : Config(getRepoConfig(repo)), _repo(repo) {
    git_strarray array;
    check(git_remote_list(&array, _repo->_repo), "Failed to retrieve remote list");

    _remotes.reserve(array.count);
    for (size_t i = 0; i < array.count; i++) {
        git_remote *remote;
        check(git_remote_lookup(&remote, _repo->_repo, array.strings[i]),
              "Error retrieving remote info");
        _remotes.push_back({remote, _repo});
    }
}

const std::vector<git::RepositoryConfig::Remote> &git::RepositoryConfig::getRemotes() const {
    return _remotes;
}

void git::RepositoryConfig::addRemote(const std::string &name, const std::string &url) {
    git_remote *remote;
    check(git_remote_create(&remote, _repo->_repo, name.c_str(), url.c_str()),
          "Error creating remote");

    _remotes.push_back({remote, _repo});
}

void git::RepositoryConfig::deleteRemote(const Remote &remote) {
    check(git_remote_delete(_repo->_repo, remote.getName().c_str()), "Error deleting remote");
    std::erase(_remotes, remote);
}

git_config *git::RepositoryConfig::getRepoConfig(const Repository *repo) {
    git_config *config;
    check(git_repository_config(&config, repo->_repo), "Error creating repository config");

    return config;
}

git::RepositoryConfig::Remote::Remote(const git_remote *remote, const Repository *repo)
    : _remote(remote), _repo(repo) {}

std::string git::RepositoryConfig::Remote::getName() const {
    return {git_remote_name(_remote)};
}

std::string git::RepositoryConfig::Remote::getUrl() const {
    return {git_remote_url(_remote)};
}

void git::RepositoryConfig::Remote::setUrl(const std::string &url) const {
    check(git_remote_set_url(_repo->_repo, getName().c_str(), url.c_str()),
          "Error setting remote url");
}

bool git::RepositoryConfig::Remote::operator==(const Remote &other) const {
    return _remote == other._remote;
}
