cmake_minimum_required(VERSION 3.25)

project(AniTrack
    VERSION 2.6.0
    LANGUAGES CXX
)

# Configurable app info
set(APP_NAME "${CMAKE_PROJECT_NAME}" CACHE STRING "Application name")
set(APP_ORG_NAME "${CMAKE_PROJECT_NAME}" CACHE STRING "Application organization name")

# Function to store git version of source_dir in output_var
function(get_git_version output_var source_dir)
    execute_process(
        COMMAND git -C "${source_dir}" describe --tags --exact-match
        OUTPUT_VARIABLE version
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )

    if (NOT version)
        execute_process(
            COMMAND git -C "${source_dir}" rev-parse --short HEAD
            OUTPUT_VARIABLE version
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
        )
    endif()

    if (NOT version)
        set(version "unknown")
    endif()

    set(${output_var} "${version}" PARENT_SCOPE)
endfunction()

# Set tabler-icons version used
set(TABLER_ICONS_VERSION "3.49.0")
# Set anitomy version
get_git_version(ANITOMY_VERSION "${CMAKE_SOURCE_DIR}/deps/anitomy")
# Set anime-relations version
get_git_version(ANIME_RELATIONS_VERSION "${CMAKE_SOURCE_DIR}/deps/anime-relations")
# Set utf8proc version
get_git_version(UTF8PROC_VERSION "${CMAKE_SOURCE_DIR}/deps/utf8proc")

# Set target name
set(APP_TARGET "${CMAKE_PROJECT_NAME}")

# Option to enable WIP features
option(ENABLE_WIP_FEATURES "Enable WIP features" OFF)

# C++ config
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build config
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Sql
    Network
    DBus
    Concurrent
)

qt_standard_project_setup()

add_subdirectory(deps)
add_subdirectory(src)
