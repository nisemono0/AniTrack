#pragma once

#include "base/anilist/anilist_anime.hpp"

#include "base/recognition/anime_file_parser.hpp"

#include <QString>


struct RecognizedAnime {
    int episode = AnimeFileParser::InvalidEpisode;
    QString release_group;
    AnilistAnime anime;
};
Q_DECLARE_METATYPE(RecognizedAnime);
