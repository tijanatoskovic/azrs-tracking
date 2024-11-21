#ifndef AUTHOR_HPP
#define AUTHOR_HPP

#include <git2.h>
#include <string>

namespace git{
    class Author{
        public:
            Author(const std::string& name, const std::string& email);

            const std::string getName() const;
            const std::string getEmail() const;

        private:
            std::string _name;
            std::string _email;
    };
}

#endif
