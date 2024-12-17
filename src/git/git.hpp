#ifndef GIT_HPP
#define GIT_HPP

#include <functional>
#include <string>

namespace git {
    void init();
    void shutdown();
    void check(int err, const std::string &error);

    class Deferer {
       public:
        void operator()(const std::function<void()> &func);

        ~Deferer();

       private:
        std::vector<std::function<void()>> _funcs;
    };
}  // namespace git

#endif  // GIT_HPP
