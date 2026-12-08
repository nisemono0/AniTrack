#include "base/recognition/anime_redirection.hpp"

#include "base/recognition/recognition_resources.hpp"

#include "utils/log.hpp"
#include "utils/file.hpp"

#include <QFile>
#include <QTextStream>
#include <QRegularExpression>


AnimeRedirection::AnimeRedirection(
    QObject *parent
) : QObject(parent),
    redirections_(this->loadAnimeRelations()){

    Log::info(
        CONTEXT_CLASS,
        QStringLiteral("Loaded redirection rules")
    );
}

AnimeRedirection::Redirection AnimeRedirection::redirect(const int media_id, const int episode) const {
    const auto redirection = this->redirections_.find(anime_relations::Service::AniList, media_id, episode);

    if (!redirection) {
        return Redirection{
            .media_id = media_id,
            .episode = episode
        };
    }

    return Redirection{
        .media_id = redirection->id,
        .episode = redirection->episodes.last
    };
}

anime_relations::Map AnimeRedirection::loadAnimeRelations() const {
    const QString anime_relations_contents = FileUtils::readFile(RecognitionResources::AnimeRelations);
    if (anime_relations_contents.isEmpty()) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Failed to read anime-relations data: %1").arg(RecognitionResources::AnimeRelations)
        );
    }

    const auto anime_relations_doc = anime_relations::parse_document(anime_relations_contents.toStdString());
    for (const auto &error : anime_relations_doc.errors) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Failed to read anime-relations rule at line %1 (%2): %3").arg(error.line)
                                                                                     .arg(anime_relations::detail::to_string(error.kind))
                                                                                     .arg(error.text)
        );
    }

    return anime_relations::Map{anime_relations_doc};
}

