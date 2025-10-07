cmake_minimum_required(VERSION 3.20)
project(GitMosaic
    VERSION 0.1
    DESCRIPTION "GitMosaic project with Qt and libgit2 integration"
    LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} --coverage")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
endif()

find_package(Qt6 QUIET REQUIRED COMPONENTS Widgets LinguistTools)

find_package(libgit2 QUIET)
if(NOT libgit2_FOUND)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(libgit2 REQUIRED libgit2)
endif()
set(LIBGIT2_LIBS ${libgit2_LIBRARIES})
set(LIBGIT2_INCLUDE_DIRS ${libgit2_INCLUDE_DIRS})

find_package(libuv QUIET)
if(NOT libuv_FOUND)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(libuv REQUIRED libuv)
endif()
set(LIBUV_LIBS ${libuv_LIBRARIES})
set(LIBUV_INCLUDE_DIRS ${libuv_INCLUDE_DIRS})

include(GNUInstallDirs)

add_subdirectory(src)
add_subdirectory(resources)
add_subdirectory(i18n)

if(CMAKE_EXPORT_COMPILE_COMMANDS)
    add_custom_target(
        copy_compile_commands ALL
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_BINARY_DIR}/compile_commands.json
            ${CMAKE_SOURCE_DIR}/compile_commands.json
        DEPENDS ${CMAKE_BINARY_DIR}/compile_commands.json
        COMMENT "Copying compile_commands.json to source directory"
    )
endif()

include(CTest)
option(BUILD_TESTING "Build tests" ON)

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
