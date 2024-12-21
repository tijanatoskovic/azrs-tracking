set(PROJECT_SOURCES
        main.cpp
)

qt_add_executable(GitMosaic ${PROJECT_SOURCES})

add_subdirectory(ui)
add_subdirectory(git)

target_link_libraries(GitMosaic PRIVATE
        Qt6::Widgets
        ${libgit2_LIBRARIES}
        ${libuv_LIBRARIES}
)

target_include_directories(GitMosaic PRIVATE
        ${libgit2_INCLUDE_DIRS}
        ${libuv_INCLUDE_DIRS}
        ${CMAKE_CURRENT_SOURCE_DIR}
)

include(GNUInstallDirs)
install(TARGETS GitMosaic
        BUNDLE DESTINATION .
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
