add_library(AniTrack-deps INTERFACE)

add_subdirectory(anitomy)
add_subdirectory(anime-relations)
add_subdirectory(utf8proc)

target_link_libraries(AniTrack-deps
    INTERFACE
    anitomy
    anime-relations
    utf8proc
)
