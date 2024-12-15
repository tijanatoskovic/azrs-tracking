cmake_minimum_required(VERSION 3.20)

project(GitMosaic VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Widgets LinguistTools)

find_package(PkgConfig)
pkg_check_modules(LIBGIT2 REQUIRED libgit2)
pkg_check_modules(LIBUV REQUIRED libuv)

add_subdirectory(resources)
add_subdirectory(src)
add_subdirectory(i18n)
