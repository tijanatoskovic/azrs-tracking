cmake_minimum_required(VERSION 3.20)

project(GitMosaic VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 QUIET REQUIRED COMPONENTS Widgets LinguistTools)

find_package(libgit2 QUIET)
if (libgit2_FOUND)
    set(libgit2_LIBRARIES git2)
else ()
    find_package(PkgConfig)
    pkg_check_modules(libgit2 REQUIRED libgit2)
endif ()

find_package(libuv QUIET)
if (libuv_FOUND)
    set(libuv_LIBRARIES uv)
else ()
    find_package(PkgConfig)
    pkg_check_modules(libuv REQUIRED libuv)
endif ()

include(GNUInstallDirs)

add_subdirectory(src)
add_subdirectory(resources)
add_subdirectory(i18n)
