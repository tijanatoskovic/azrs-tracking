#include "Author.hpp"

git::Author::Author() : _name(), _email() {}

git::Author::Author(std::string name, std::string email)
    : _name(std::move(name)), _email(std::move(email)) {}

std::string git::Author::getName() const {
    return _name;
}

std::string git::Author::getEmail() const {
    return _email;
}
