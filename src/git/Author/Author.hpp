#ifndef AUTHOR_HPP
#define AUTHOR_HPP

#include <string>

namespace git {
    class Author {
       public:
        Author();
        Author(std::string name, std::string email);

        std::string getName() const;
        std::string getEmail() const;

       private:
        std::string _name;
        std::string _email;
    };
}  // namespace git

#endif
