#include "File.hpp"

#include "git/Repository/Repository.hpp"
#include <unordered_map>

git::File::File(const std::string& path, Repository* repo)
    : _path(canonical(std::filesystem::path(path))), _repo(repo) {}

std::string git::File::getPath() const {
    return _path;
}

std::string git::File::getName() const {
    return _path.filename();
}

std::string git::File::getParent() const {
    return _path.parent_path();
}

std::unordered_map<std::string, git::File::Status> git::File::getFilesStatus(Repository* repo) {
    std::unordered_map<std::string, Status> statuses;

    git_status_options opts = GIT_STATUS_OPTIONS_INIT;
    opts.show = GIT_STATUS_SHOW_INDEX_AND_WORKDIR;
    opts.flags = GIT_STATUS_OPT_INCLUDE_UNTRACKED;

    git_status_list* statusList;
    if (git_status_list_new(&statusList, repo->_repo, &opts) != 0) {
        throw std::runtime_error("Error initializing status list");
    }

    size_t count = git_status_list_entrycount(statusList);
    for (size_t i = 0; i < count; ++i) {
        const git_status_entry* entry = git_status_byindex(statusList, i);
        if (entry) {
            const char* path = entry->head_to_index ? entry->head_to_index->new_file.path : entry->index_to_workdir->new_file.path;
            unsigned int status = entry->status;

            constexpr unsigned ADDED = GIT_STATUS_INDEX_NEW | GIT_STATUS_INDEX_MODIFIED |
                               GIT_STATUS_INDEX_DELETED | GIT_STATUS_INDEX_RENAMED |
                               GIT_STATUS_INDEX_TYPECHANGE;

            constexpr unsigned MODIFIED = GIT_STATUS_WT_NEW | GIT_STATUS_WT_MODIFIED |
                                          GIT_STATUS_WT_DELETED | GIT_STATUS_WT_TYPECHANGE |
                                          GIT_STATUS_WT_RENAMED | GIT_STATUS_WT_UNREADABLE |
                                          GIT_STATUS_IGNORED | GIT_STATUS_CONFLICTED;

            if (status == 0) {
                statuses[path] = Status::CURRENT;
            }
            if (status & GIT_STATUS_IGNORED) {
                statuses[path] = Status::IGNORED;
            }
            if (status & MODIFIED) {
                statuses[path] = Status::MODIFIED;
            }
            if (status & ADDED) {
                statuses[path] = Status::ADDED;
            }
        }
    }

    git_status_list_free(statusList);
    return statuses;
}

git::File::Status git::File::getStatus() const {
    std::unordered_map<std::string, Status> statuses = getFilesStatus(_repo);

    for (const auto& status : statuses) {
        std::string statusPath = std::filesystem::canonical(_repo->getDirectory().getPath() + "/" + status.first).string();

        if (statusPath == _path.string()) {
            return status.second;
        }
    }
}

bool git::File::operator<(const File& other) const {
    auto f1 = std::make_pair(priority(), _path);
    auto f2 = std::make_pair(other.priority(), other._path);
    return f1 < f2;
}
