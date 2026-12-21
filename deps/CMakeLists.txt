add_library(Deps INTERFACE)
add_library(Deps::Submodules ALIAS Deps)

add_subdirectory(anitomy)
add_subdirectory(anime-relations)
add_subdirectory(utf8proc)

target_link_libraries(Deps
    INTERFACE
        anitomy
        anime-relations
        utf8proc
)
