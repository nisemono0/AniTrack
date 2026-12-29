#pragma once

#include "base/anilist/anilist_anime.hpp"

#include <QString>


struct RecognizedAnime {
    int episode;
    QString release_group;
    AnilistAnime anime;
};
Q_DECLARE_METATYPE(RecognizedAnime);
