#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <git2.h>

#include <optional>
#include <string>

#include "git/Object/Object.hpp"
#include "git/git.hpp"

namespace git {
    class Config : Object {
       public:
        Config(const Config &other) = delete;
        Config(Config &&other)      = delete;

        ~Config();

        Config &operator=(const Config &other) = delete;
        Config &operator=(Config &&other)      = delete;

        template <std::same_as<std::string>>
        std::optional<std::string> getThis(const std::string &conf) const {
            Deferer defer;

            git_config *snapshot;
            check(git_config_snapshot(&snapshot, _config), "Error getting config snapshot");
            defer([&snapshot] { git_config_free(snapshot); });

            const char *out = nullptr;
            if (git_config_get_string(&out, snapshot, conf.c_str()) != GIT_OK) {
                return std::nullopt;
            }
            return {out};
        }

        template <std::same_as<int>>
        std::optional<int> getThis(const std::string &conf) const {
            Deferer defer;

            git_config *snapshot;
            check(git_config_snapshot(&snapshot, _config), "Error getting config snapshot");
            defer([&snapshot] { git_config_free(snapshot); });

            int out;
            if (git_config_get_int32(&out, snapshot, conf.c_str()) != GIT_OK) {
                return std::nullopt;
            }
            return out;
        }

        template <typename T>
        std::optional<T> get(const std::string &conf) const {
            if (const auto value = getThis<T>(conf); value.has_value()) {
                return value;
            }

            return global()->getThis<T>(conf);
        }

        void set(const std::string &conf, const std::string &value) const;
        void set(const std::string &conf, int value) const;

        static Config *global();

       protected:
        explicit Config(git_config *config);

       private:
        git_config *_config;

        static git_config *getGlobalConfig();
    };
}  // namespace git

#endif  // CONFIG_HPP
