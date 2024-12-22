#ifndef REPOSITORYCONFIG_HPP
#define REPOSITORYCONFIG_HPP

#include "Config.hpp"

namespace git {
    class RepositoryConfig : public Config {
       public:
        class Remote {
           public:
            std::string getName() const;
            std::string getUrl() const;

            void setUrl(const std::string &url) const;

            bool operator==(const Remote &other) const;

           private:
            const git_remote *_remote;
            const Repository *_repo;

            Remote(const git_remote *remote, const Repository *repo);

            friend class RepositoryConfig;
        };

        explicit RepositoryConfig(const Repository *repo);

        const std::vector<Remote> &getRemotes() const;
        void addRemote(const std::string &name, const std::string &url);
        void deleteRemote(const Remote &remote);

       private:
        const Repository *_repo;

        std::vector<Remote> _remotes;

        static git_config *getRepoConfig(const Repository *repo);
    };
}  // namespace git

#endif  // REPOSITORYCONFIG_HPP
