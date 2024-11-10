#ifndef GIT_HPP
#define GIT_HPP

#include <git2.h>

namespace git
{
    void init();
    void shutdown();
}  // namespace git

#endif  // GIT_HPP
