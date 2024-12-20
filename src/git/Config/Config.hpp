#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <git2.h>
#include <qguiapplication_platform.h>

#include <stdexcept>
#include <string>

#include "git/Object/Object.hpp"
#include "git/git.hpp"

namespace git {
    class Config : Object {
       public:
        Config();
        explicit Config(const Repository *repo);
        Config(const Config &other) = delete;
        Config(Config &&other)      = delete;

        ~Config();

        Config &operator=(const Config &other) = delete;
        Config &operator=(Config &&other)      = delete;

        template <typename T>
        T get(const std::string &conf) const {
            Deferer defer;

            git_config *snapshot;
            check(git_config_snapshot(&snapshot, _config), "Error getting config snapshot");
            defer([&snapshot] { git_config_free(snapshot); });

            if constexpr (std::is_same_v<T, std::string>) {
                const char *out = nullptr;
                check(git_config_get_string(&out, snapshot, conf.c_str()),
                      "Error getting config `" + conf + "`");
                return {out};
            }

            if constexpr (std::is_same_v<T, int>) {
                int out = 0;
                check(git_config_get_int32(&out, snapshot, conf.c_str()),
                      "Error getting config `" + conf + "`");
                return out;
            }

            throw std::runtime_error("git::Config::get is not implemented for this type");
        }

        template <typename T>
        void set(const std::string &conf, T value) {
            if constexpr (std::is_same_v<T, std::string>) {
                check(git_config_set_string(_config, conf.c_str(), value.c_str()),
                      "Error setting config `" + conf + "`");
                return;
            }

            if constexpr (std::is_same_v<T, int>) {
                check(git_config_set_int32(_config, conf.c_str(), value),
                      "Error setting config `" + conf + "`");
                return;
            }

            throw std::runtime_error("git::Config::set is not implemented for this type");
        }

       private:
        git_config *_config;
    };
}  // namespace git

#endif  // CONFIG_HPP
