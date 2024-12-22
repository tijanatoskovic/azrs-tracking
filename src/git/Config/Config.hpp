#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <git2.h>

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

        static Config &global();

        template <std::same_as<std::string>>
        std::string get(const std::string &conf) const {
            Deferer defer;

            git_config *snapshot;
            check(git_config_snapshot(&snapshot, _config), "Error getting config snapshot");
            defer([&snapshot] { git_config_free(snapshot); });

            const char *out = nullptr;
            check(git_config_get_string(&out, snapshot, conf.c_str()),
                  "Error getting config `" + conf + "`");
            return {out};
        }

        template <std::same_as<int>>
        int get(const std::string &conf) const {
            Deferer defer;

            git_config *snapshot;
            check(git_config_snapshot(&snapshot, _config), "Error getting config snapshot");
            defer([&snapshot] { git_config_free(snapshot); });

            int out;
            check(git_config_get_int32(&out, snapshot, conf.c_str()),
                  "Error getting config `" + conf + "`");
            return out;
        }

        void set(const std::string &conf, const std::string &value) const;
        void set(const std::string &conf, int value) const;

       protected:
        explicit Config(git_config *config);

       private:
        git_config *_config;

        static git_config *getGlobalConfig();
    };
}  // namespace git

#endif  // CONFIG_HPP
