#include "Commit.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <stdexcept>

#include "git/git.hpp"

bool git::Commit::Comparator::operator()(const Commit *lhs, const Commit *rhs) const {
    return *lhs < *rhs;
}

git::Commit::Commit(git_commit *commit, Repository *repo) : _repo(repo) {
    _commit = commit;  //?
    if (_commit == nullptr) {
        throw std::invalid_argument("Error! Commit pointer cannot be null.");
    }
}

bool git::Commit::operator<(const git::Commit &other) const {
    const std::chrono::system_clock::time_point timestamp      = getTimestamp();
    const std::chrono::system_clock::time_point otherTimestamp = other.getTimestamp();

    return timestamp < otherTimestamp;
}

git::Commit::~Commit() {
    git_commit_free(_commit);
}

std::string git::Commit::getHash() const {
    return getHash(_commit);
}

git::Commit *git::Commit::create(git_commit *commit, Repository *repo) {
    std::string _hash = getHash(commit);
    auto &commits     = repo->getCommits();

    if (commits.contains(_hash)) {
        git_commit_free(commit);
        return commits[_hash].get();
    }

    auto *newCommit = new Commit(commit, repo);
    commits[_hash]  = std::unique_ptr<Commit>(newCommit);

    size_t parentCount = git_commit_parentcount(commit);
    for (size_t i = 0; i < parentCount; ++i) {
        git_commit *parent = nullptr;
        check(git_commit_parent(&parent, commit, i), "Failed to get parent commit");

        auto parentCommit = create(parent, repo);
        newCommit->_parents.insert(parentCommit);
        parentCommit->_children.insert(newCommit);
    }

    return newCommit;
}

std::string git::Commit::getHash(const git_commit *commit) {
    std::array<char, GIT_OID_HEXSZ + 1> oidStr{};
    git_oid_tostr(oidStr.data(), sizeof(oidStr), git_commit_id(commit));

    return {oidStr.data()};
}

git::Commit::set git::Commit::getChildren() const {
    return _children;
}

git::Commit::set git::Commit::getParents() const {
    return _parents;
}

std::chrono::system_clock::time_point git::Commit::getTimestamp() const {
    git_time_t time = git_commit_time(_commit);
    return std::chrono::system_clock::from_time_t(time);
}

git::Author git::Commit::getAuthor() const {
    const git_signature *author = git_commit_author(_commit);
    return {author->name, author->email};
}

std::string git::Commit::getMessage() const {
    const char *message = git_commit_message(_commit);

    return {message};
}

void git::Commit::amend(const Author &author, const std::string &msg) {
    git_oid oid;
    git_signature *signature;
    git_tree *tree = nullptr;

    if (git_signature_new(&signature, author.getName().c_str(), author.getEmail().c_str(),
                          time(nullptr), 0) != 0) {
        throw std::runtime_error("Error! Failed to create a new author");
    }

    // TO DO: Kada budemo imali podesavanja, treba voditi racuna da amendovan komit mozda ima novog
    // autora
    if (git_commit_amend(&oid, _commit, "HEAD", signature, signature, "UTF-8", msg.c_str(),
                         nullptr) != 0) {
        throw std::runtime_error("Error! Failed to amend");
    }

    git_tree_free(tree);
    git_signature_free(signature);
}

// void git::Commit::setHead() {
//     git_oid commit_oid;
//     check(git_oid_fromstr(&commit_oid, getHash(_commit).c_str()), "Invalid commit hash format");
//
//     check(git_repository_set_head_detached(_repo->_repo, &commit_oid), "Could not set HEAD to
//     target commit");
//
//     git_checkout_options opts = GIT_CHECKOUT_OPTIONS_INIT;
//     check(git_checkout_head(_repo->_repo, &opts), "Could not checkout HEAD to target commit");
// }

git::Repository *git::Commit::getRepository() const {
    return _repo;
}
