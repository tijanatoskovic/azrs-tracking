#include "File.hpp"
#include "git/Repository/Repository.hpp"

git::File::File(const std::string& path, Repository *repo) : _path(canonical(std::filesystem::path(path))) , _repo(repo)
{
}

const std::string git::File::getPath() const {
    return _path;
}

const std::string git::File::getName() const {
    return _path.filename();
}

const std::string git::File::getParent() const {
    return _path.parent_path();
}

git::File::Status git::File::getStatus() const
{
    unsigned int status;
    std::string relPath = relative(_path, _repo->getDirectory().getPath()).string();
    if (git_status_file(&status, _repo->_repo, relPath.c_str()) != 0)
    {
        return Status::CURRENT;
    }
    constexpr unsigned ADDED = GIT_STATUS_INDEX_NEW | GIT_STATUS_INDEX_MODIFIED |
                               GIT_STATUS_INDEX_DELETED | GIT_STATUS_INDEX_RENAMED |
                               GIT_STATUS_INDEX_TYPECHANGE;

    constexpr unsigned MODIFIED = GIT_STATUS_WT_NEW | GIT_STATUS_WT_MODIFIED |
                                 GIT_STATUS_WT_DELETED | GIT_STATUS_WT_TYPECHANGE |
                                 GIT_STATUS_WT_RENAMED | GIT_STATUS_WT_UNREADABLE |
                                 GIT_STATUS_IGNORED | GIT_STATUS_CONFLICTED;
    if (status == 0)
    {
        return Status::CURRENT;
    }
    if (status & GIT_STATUS_IGNORED)
    {
        return Status::IGNORED;
    }
    if (status & MODIFIED)
    {
        return Status::MODIFIED;
    }
    if (status & ADDED)
    {
        return Status::ADDED;
    }

    throw std::runtime_error("Unable to determine status");
}

bool git::File::operator<(const File& other) const {
    auto f1 = std::make_pair(priority(), _path);
    auto f2 = std::make_pair(other.priority(), other._path);
    return f1 < f2;
}
