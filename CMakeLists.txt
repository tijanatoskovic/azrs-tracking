cmake_minimum_required(VERSION 3.16)

project(GitMosaic VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

find_package(PkgConfig)
pkg_check_modules(LIBGIT2 REQUIRED libgit2)

set(PROJECT_SOURCES
        main.cpp
)

qt_add_executable(GitMosaic
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
)

add_subdirectory(ui)
add_subdirectory(git)

target_link_libraries(GitMosaic PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${LIBGIT2_LIBRARIES})
target_include_directories(GitMosaic PRIVATE ${LIBGIT2_INCLUDE_DIRS})

include(GNUInstallDirs)
install(TARGETS GitMosaic
        BUNDLE DESTINATION .
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

qt_finalize_executable(GitMosaic)
