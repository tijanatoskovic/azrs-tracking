qt_add_resources(GitMosaic "icons"
    FILES
    icons/pop_b.svg
    icons/pop_w.svg
    icons/stash_b.svg
    icons/stash_w.svg
    icons/pull_w.png
    icons/pull_b.png
    icons/push_w.png
    icons/push_b.png
)

set("APP_NAME" GitMosaic)
set("APP_ID" rs.ac.bg.matf.GitMosaic)
set("APP_EXECUTABLE" GitMosaic)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/${APP_ID}.desktop.in
    ${CMAKE_CURRENT_BINARY_DIR}/${APP_ID}.desktop
    @ONLY
)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${APP_ID}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

install(FILES "icons/${APP_ID}.svg" DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps")
