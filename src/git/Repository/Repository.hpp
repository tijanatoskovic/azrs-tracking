#ifndef REPOSITORY_HPP
#define REPOSITORY_HPP

#include <uv.h>

#include <functional>
#include <map>
#include <string>
#include <vector>

#include "git/Branch/Branch.hpp"
#include "git/Commit/Commit.hpp"
#include "git/Config/RepositoryConfig.hpp"
#include "git/Directory/Directory.hpp"
#include "git/Object/Object.hpp"

namespace git {
    class Repository : public Object {
        using FileCallback = std::function<void(const std::string &filename)>;
        using GitCallback  = std::function<void()>;
        using CredentialsCallback =
            std::function<std::pair<std::string, std::string>(std::string fromUrl)>;

       public:
        explicit Repository(const std::string &path);
        Repository(const Repository &other) = delete;
        Repository(Repository &&other)      = delete;

        ~Repository();

        Repository &operator=(const Repository &other) = delete;
        Repository &operator=(Repository &&other)      = delete;

        const Directory &getDirectory() const;
        [[nodiscard]] std::map<std::string, File::Status> getFileStatuses() const;
        std::vector<std::string> getDeletedFiles();

        const std::vector<std::unique_ptr<Branch>> &getBranches() const;

        Commit *getInitialCommit() const;
        [[nodiscard]] std::map<std::string, std::unique_ptr<Commit>> &getCommits();

        Author getAuthor() const;
        RepositoryConfig *getConfig() const;

        Commit *findCommitByOid(const std::string &oid) const;
        Commit *findCurrentHead() const;
        Branch *findCurrentBranch() const;

        Branch *addBranch(const std::string &branchName);

        void add(const File *file) const;
        void commit(const std::string &message, const Author &author);

        void push() const;
        void pull() const;

        void stashPush() const;
        void stashPop() const;

        void updateFiles();
        void updateCommits();
        void updateFileStatus();

        void addFileCallback(const FileCallback &callback);
        void addGitCallback(const GitCallback &callback);
        static void addCredentialsCallback(const CredentialsCallback &callback);

        void loop();
        void stop();

        static std::string cloneRepository(const std::string &url, const std::string &path);
        static std::string newRepository(const std::string &path);

       private:
        Directory _dir;
        Directory _gitDir;
        std::vector<std::unique_ptr<Branch>> _branches;
        Commit *_initialCommit;
        std::map<std::string, std::unique_ptr<Commit>> _allCommits;
        std::map<std::string, File::Status> _statuses;
        std::vector<FileCallback> _fileCallbacks;
        std::vector<GitCallback> _gitCallbacks;
        inline static std::vector<CredentialsCallback> _credsCallbacks;
        std::vector<std::string> _deletedFiles;
        std::unique_ptr<RepositoryConfig> _config;

        std::vector<std::unique_ptr<uv_fs_event_t>> _uvEvents;
        std::unique_ptr<uv_loop_t> _uvLoop;

        void fileHandle(const std::string &filename) const;
        void gitHandle() const;

        static int credentials(git_credential **out, const char * /* url */,
                               const char *usernameFromUrl, unsigned int allowedTypes,
                               void *payload);
    };
}  // namespace git

#endif
