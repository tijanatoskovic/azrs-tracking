#include "Config.hpp"

git::Config::Config(git_config *config) : _config(config) {}

git::Config::~Config() {
    git_config_free(_config);
}

git_config *git::Config::getGlobalConfig() {
    git_config *conf;
    check(git_config_open_default(&conf), "Error opening config file");
    return conf;
}

git::Config *git::Config::global() {
    static Config config(getGlobalConfig());
    return &config;
}

void git::Config::set(const std::string &conf, const std::string &value) const {
    check(git_config_set_string(_config, conf.c_str(), value.c_str()),
          "Error setting config `" + conf + "`");
}

void git::Config::set(const std::string &conf, const int value) const {
    check(git_config_set_int32(_config, conf.c_str(), value),
          "Error setting config `" + conf + "`");
}
