qt_add_executable(${APP_TARGET}
    main.cpp
)

add_subdirectory(app)
add_subdirectory(base)
add_subdirectory(gui)
add_subdirectory(utils)

qt_add_ui(${APP_TARGET}
    INCLUDE_PREFIX "gui/dialogs"
    SOURCES
        gui/dialogs/about_dialog.ui
        gui/dialogs/anime_info_edit_dialog.ui
        gui/dialogs/logger_dialog.ui
        gui/dialogs/login_token_dialog.ui
        gui/dialogs/now_playing_popup_dialog.ui
        gui/dialogs/set_episode_dialog.ui
        gui/dialogs/set_score_dialog.ui
        gui/dialogs/settings_dialog.ui
)

qt_add_ui(${APP_TARGET}
    INCLUDE_PREFIX "gui"
    SOURCES
        gui/main_window.ui
)

qt_add_ui(${APP_TARGET}
    INCLUDE_PREFIX "gui/pages"
    SOURCES
        gui/pages/anime_list_widget.ui
        gui/pages/anime_playing_widget.ui
        gui/pages/anime_search_widget.ui
        gui/pages/recognition_idle_widget.ui
        gui/pages/recognition_no_match_widget.ui
        gui/pages/recognition_now_playing_widget.ui
        gui/pages/recognition_search_widget.ui
        gui/pages/recognition_select_anime_widget.ui
        gui/pages/statistics_widget.ui
)

target_include_directories(${APP_TARGET}
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(${APP_TARGET}
    PRIVATE
        ANIME_RELATIONS_VERSION="${ANIME_RELATIONS_VERSION}"
        ANITOMY_VERSION="${ANITOMY_VERSION}"
        APP_NAME="${APP_NAME}"
        APP_ORG_NAME="${APP_ORG_NAME}"
        APP_VERSION="${CMAKE_PROJECT_VERSION}"
        TABLER_ICONS_VERSION="${TABLER_ICONS_VERSION}"
        UTF8PROC_VERSION="${UTF8PROC_VERSION}"
)

if(ENABLE_WIP_FEATURES)
    message(STATUS "WIP features enabled")
    target_compile_definitions(${APP_TARGET} PRIVATE ENABLE_WIP_FEATURES)
endif()

qt_add_resources(APP_RESOURCES res/resources.qrc)
target_sources(${APP_TARGET}
    PRIVATE
        ${APP_RESOURCES}
)

target_link_libraries(${APP_TARGET}
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Sql
        Qt6::Network
        Qt6::DBus
        Qt6::Concurrent
        Deps::Submodules
)
