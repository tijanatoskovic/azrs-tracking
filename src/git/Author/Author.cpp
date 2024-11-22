#include "Author.hpp"

git::Author::Author(const std::string& name, const std::string& email)
    : _name(name), _email(email) {
}

const std::string git::Author::getName() const {
    return _name;
}
const std::string git::Author::getEmail() const {
    return _email;
}
