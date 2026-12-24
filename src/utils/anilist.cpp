#include "utils/anilist.hpp"

#include "utils/enums.hpp"

#include "base/anilist/anilist_keys.hpp"


QDate AnilistUtils::dateFromFuzzyDate(const QJsonObject &fuzzy_date_obj) {
    return QDate(
        fuzzy_date_obj.value(AnilistKeys::FuzzyDate::Year).toInt(),
        fuzzy_date_obj.value(AnilistKeys::FuzzyDate::Month).toInt(),
        fuzzy_date_obj.value(AnilistKeys::FuzzyDate::Day).toInt()
    );
}

QJsonObject AnilistUtils::fuzzyDateFromDate(const QDate &date) {
    QJsonObject fuzzy_date;
    fuzzy_date[QStringLiteral("day")];
    fuzzy_date[QStringLiteral("month")];
    fuzzy_date[QStringLiteral("year")];

    if (!date.isValid()) {
        return fuzzy_date;
    }

    fuzzy_date[QStringLiteral("day")] = date.day();
    fuzzy_date[QStringLiteral("month")] = date.month();
    fuzzy_date[QStringLiteral("year")] = date.year();

    return fuzzy_date;
}

QString AnilistUtils::jsonStringFromNextAiringEpisode(const AnilistMedia::NextAiringEpisode next_airing_episode) {
    if (next_airing_episode.airing_at == AnilistMedia::InvalidNextEp &&
        next_airing_episode.episode == AnilistMedia::InvalidNextEp) {

        return QString();
    }

    QJsonObject json_obj;
    json_obj[AnilistKeys::AiringSchedule::AiringAt] = next_airing_episode.airing_at;
    json_obj[AnilistKeys::AiringSchedule::Episode] = next_airing_episode.episode;

    return QString::fromUtf8(
        QJsonDocument(json_obj).toJson(QJsonDocument::Compact)
    );
}

AnilistMedia::NextAiringEpisode AnilistUtils::nextAiringEpisodeFromJsonString(const QString &json_string) {
    AnilistMedia::NextAiringEpisode next_airing_episode;

    const QJsonDocument json_doc = QJsonDocument::fromJson(json_string.toUtf8());
    if (!json_doc.isObject()) {
        return next_airing_episode;
    }

    const QJsonObject json_obj = json_doc.object();

    next_airing_episode.airing_at = json_obj.value(AnilistKeys::AiringSchedule::AiringAt).toInteger(AnilistMedia::InvalidNextEp);
    next_airing_episode.episode = json_obj.value(AnilistKeys::AiringSchedule::Episode).toInt(AnilistMedia::InvalidNextEp);

    return next_airing_episode;
}

QList<AnilistMedia::ExternalLinks> AnilistUtils::externalLinksFromJsonArray(const QJsonArray &json_array) {
    QList<AnilistMedia::ExternalLinks> external_links;

    if (json_array.isEmpty()) {
        return external_links;
    }

    for (const auto &link : json_array) {
        if (!link.isObject()) {
            continue;
        }

        const QJsonObject json_obj = link.toObject();

        AnilistMedia::ExternalLinks external_link;
        external_link.icon = json_obj.value(AnilistKeys::ExternalLinks::Icon).toString();
        external_link.is_disabled = json_obj.value(AnilistKeys::ExternalLinks::IsDisabled).toBool();
        external_link.language = EnumsUtils::enumFromString(
            json_obj.value(AnilistKeys::ExternalLinks::Language).toString(),
            AnilistMedia::ExternalLinkLanguage::Other
        );
        external_link.site = json_obj.value(AnilistKeys::ExternalLinks::Site).toString();
        external_link.type = EnumsUtils::enumFromString(
            json_obj.value(AnilistKeys::ExternalLinks::Type).toString(),
            AnilistMedia::ExternalLinkType::INVALID
        );
        external_link.url = json_obj.value(AnilistKeys::ExternalLinks::Url).toString();

        external_links.append(external_link);
    }

    return external_links;
}

QList<AnilistMedia::ExternalLinks> AnilistUtils::externalLinksFromJsonString(const QString &json_string) {
    QList<AnilistMedia::ExternalLinks> external_links;

    const QJsonDocument json_doc = QJsonDocument::fromJson(json_string.toUtf8());
    if (!json_doc.isArray()) {
        return external_links;
    }

    return AnilistUtils::externalLinksFromJsonArray(json_doc.array());
}

QString AnilistUtils::jsonStringFromExternalLinks(const QList<AnilistMedia::ExternalLinks> &external_links) {
    if (external_links.isEmpty()) {
        return QString();
    }

    QJsonArray json_array;

    for (const auto &link : external_links) {
        QJsonObject json_obj;
        json_obj[AnilistKeys::ExternalLinks::Icon] =  link.icon;
        json_obj[AnilistKeys::ExternalLinks::IsDisabled] = link.is_disabled;
        json_obj[AnilistKeys::ExternalLinks::Language] = EnumsUtils::stringFromEnum(link.language, QStringLiteral("Other"));
        json_obj[AnilistKeys::ExternalLinks::Site] = link.site;
        json_obj[AnilistKeys::ExternalLinks::Type] = EnumsUtils::stringFromEnum(link.type, QStringLiteral("INVALID"));
        json_obj[AnilistKeys::ExternalLinks::Url] = link.url;

        json_array.append(json_obj);
    }

    return QString::fromUtf8(
        QJsonDocument(json_array).toJson(QJsonDocument::Compact)
    );
}

QList<AnilistMedia::Producer> AnilistUtils::producersFromJsonArray(const QJsonArray &edges_array) {
    QList<AnilistMedia::Producer> producers;
    for (const auto &edge : edges_array) {
        const QJsonObject edge_obj = edge.toObject();
        if (!edge_obj.value(AnilistKeys::StudioEdge::IsMain).toBool()) {
            const QJsonObject studio_obj = edge_obj.value(AnilistKeys::StudioEdge::Node).toObject();
            producers.append(
                AnilistMedia::Producer{
                    studio_obj.value(AnilistKeys::Studio::Name).toString(),
                    studio_obj.value(AnilistKeys::Studio::SiteUrl).toString()
                }
            );
        }
    }
    return producers;
}

QList<AnilistMedia::Studio> AnilistUtils::studiosFromJsonArray(const QJsonArray &edges_array) {
    QList<AnilistMedia::Studio> studios;
    for (const auto &edge : edges_array) {
        const QJsonObject edge_obj = edge.toObject();
        if (edge_obj.value(AnilistKeys::StudioEdge::IsMain).toBool()) {
            const QJsonObject studio_obj = edge_obj.value(AnilistKeys::StudioEdge::Node).toObject();
            studios.append(
                AnilistMedia::Studio{
                    studio_obj.value(AnilistKeys::Studio::Name).toString(),
                    studio_obj.value(AnilistKeys::Studio::SiteUrl).toString()
                }
            );
        }
    }
    return studios;
}

QString AnilistUtils::mediaFormatToPrettyString(AnilistMedia::Format format) {
    switch (format) {
        case AnilistMedia::Format::INVALID:
            return QStringLiteral("Unknown");
        case AnilistMedia::Format::TV:
            return QStringLiteral("TV");
        case AnilistMedia::Format::TV_SHORT:
            return QStringLiteral("Short");
        case AnilistMedia::Format::MOVIE:
            return QStringLiteral("Movie");
        case AnilistMedia::Format::SPECIAL:
            return QStringLiteral("Special");
        case AnilistMedia::Format::OVA:
            return QStringLiteral("OVA");
        case AnilistMedia::Format::ONA:
            return QStringLiteral("ONA");
        case AnilistMedia::Format::MUSIC:
            return QStringLiteral("Music");
        default:
            return QStringLiteral("Error");
    }
}

QString AnilistUtils::mediaSeasonToPrettyString(AnilistMedia::Season season, int season_year) {
    QStringList season_format;
    switch (season) {
        case AnilistMedia::Season::INVALID: {
            season_format.append(QStringLiteral("Unknown"));
            break;
        }
        case AnilistMedia::Season::WINTER: {
            season_format.append(QStringLiteral("Winter"));
            break;
        }
        case AnilistMedia::Season::SPRING: {
            season_format.append(QStringLiteral("Spring"));
            break;
        }
        case AnilistMedia::Season::SUMMER: {
            season_format.append(QStringLiteral("Summer"));
            break;
        }
        case AnilistMedia::Season::FALL: {
            season_format.append(QStringLiteral("Fall"));
            break;
        }
    }

    if (season_year > 0) {
        season_format.append(QString::number(season_year));
    }

    return season_format.join(QChar::Space);
}

QString AnilistUtils::epochToPrettyString(qint64 entry_epoch, qint64 current_epoch) {
    if (entry_epoch <= 0) {
        return QStringLiteral("-");
    }

    if (entry_epoch > current_epoch) {
        return QDateTime::fromSecsSinceEpoch(entry_epoch).toString(QStringLiteral("dd-MM-yyyy"));
    }

    constexpr std::chrono::seconds minute = std::chrono::minutes(1);
    constexpr std::chrono::seconds hour = std::chrono::hours(1);
    constexpr std::chrono::seconds day = std::chrono::days(1);
    constexpr std::chrono::seconds week = std::chrono::weeks(1);
    constexpr std::chrono::seconds month = std::chrono::days(30);
    constexpr std::chrono::seconds year = std::chrono::years(1);

    const auto time_diff = std::chrono::seconds(current_epoch - entry_epoch);

    if (time_diff < minute) {
        return QStringLiteral("just now");
    }

    if (time_diff < hour) {
        return QStringLiteral("%1m ago").arg(
            std::chrono::duration_cast<std::chrono::minutes>(time_diff).count()
        );
    }

    if (time_diff < day) {
        return QStringLiteral("%1h ago").arg(
            std::chrono::duration_cast<std::chrono::hours>(time_diff).count()
        );
    }

    if (time_diff < week) {
        return QStringLiteral("%1d ago").arg(
            std::chrono::duration_cast<std::chrono::days>(time_diff).count()
        );
    }

    if (time_diff < month) {
        return QStringLiteral("%1w ago").arg(
            std::chrono::duration_cast<std::chrono::weeks>(time_diff).count()
        );
    }

    if (time_diff <= year) {
        return QStringLiteral("%1mo ago").arg(
            std::chrono::duration_cast<std::chrono::months>(time_diff).count()
        );
    }

    return QDateTime::fromSecsSinceEpoch(entry_epoch).toString(QStringLiteral("dd-MM-yyyy"));
}

QString AnilistUtils::dateToPrettyString(const QDate &date) {
    if (!date.isValid()) {
        return QStringLiteral("-");
    }
    return date.toString(QStringLiteral("dd-MM-yyyy"));
}

QString AnilistUtils::entryScoreToPrettyString(int score, AnilistAccount::ScoreFormat format) {
    if (score <= 0) {
        return QStringLiteral("-");
    }

    switch (format) {
        case AnilistAccount::ScoreFormat::INVALID:
            return QStringLiteral("Invalid");
        case AnilistAccount::ScoreFormat::POINT_100:
            return QString::number(score);
        case AnilistAccount::ScoreFormat::POINT_10_DECIMAL:
            return QString::number(score / 10.0f);
        case AnilistAccount::ScoreFormat::POINT_10:
            return QString::number(
                qRound(score / 10.0f)
            );
        case AnilistAccount::ScoreFormat::POINT_5:
            return QString::number(
                qRound(score / 20.0f)
            );
        case AnilistAccount::ScoreFormat::POINT_3: {
            if (score > 0 && score < 60) {
                return QStringLiteral(":(");
            }
            if (score >= 60 && score < 80) {
                return QStringLiteral(":|");
            }
            if (score >= 80 && score <= 100) {
                return QStringLiteral(":)");
            }
            return QStringLiteral("-");
        }
        default:
            return QStringLiteral("Error");
    }
}

QString AnilistUtils::mediaScoreToPrettyString(int score) {
    if (score <= 0) {
        return QStringLiteral("-");
    }

    return QStringLiteral("%1%").arg(score);
}

QString AnilistUtils::entryStatusToPrettyString(AnilistEntry::Status status) {
    switch (status) {
        case AnilistEntry::Status::INVALID:
            return QStringLiteral("Invalid");
        case AnilistEntry::Status::CURRENT:
            return QStringLiteral("Watching");
        case AnilistEntry::Status::PLANNING:
            return QStringLiteral("Planning");
        case AnilistEntry::Status::COMPLETED:
            return QStringLiteral("Completed");
        case AnilistEntry::Status::DROPPED:
            return QStringLiteral("Dropped");
        case AnilistEntry::Status::PAUSED:
            return QStringLiteral("Paused");
        case AnilistEntry::Status::REPEATING:
            return QStringLiteral("Rewatching");
        default:
            return QStringLiteral("Error");
    }
}

QString AnilistUtils::rewatchToPrettyString(int rewatch) {
    if (rewatch <= 0) {
        return QStringLiteral("-");
    }
    return QString::number(rewatch);
}

QString AnilistUtils::mediaStatusToPrettyString(AnilistMedia::Status status) {
    switch (status) {
        case AnilistMedia::Status::INVALID:
            return QStringLiteral("Invalid");
        case AnilistMedia::Status::FINISHED:
            return QStringLiteral("Finished");
        case AnilistMedia::Status::RELEASING:
            return QStringLiteral("Releasing");
        case AnilistMedia::Status::NOT_YET_RELEASED:
            return QStringLiteral("Not released");
        case AnilistMedia::Status::CANCELLED:
            return QStringLiteral("Cancelled");
        case AnilistMedia::Status::HIATUS:
            return QStringLiteral("Hiatus");
        default:
            return QStringLiteral("Error");
    }
}

QString AnilistUtils::animeTitleToPrettyString(const AnilistMedia::Title &title, AnilistAccount::TitleLanguage title_language) {
    switch (title_language) {
        case AnilistAccount::TitleLanguage::INVALID:
            return QStringLiteral("Invalid");
        case AnilistAccount::TitleLanguage::ROMAJI:
            return title.romaji;
        case AnilistAccount::TitleLanguage::ENGLISH:
            return title.english;
        case AnilistAccount::TitleLanguage::NATIVE:
            return title.native;
        default:
            return QStringLiteral("Error");
    }
}

QString AnilistUtils::mediaEpisodesToPrettyString(int episodes) {
    if (episodes <= 0) {
        return QStringLiteral("-");
    }
    return QString::number(episodes);
}

QString AnilistUtils::mediaNextAiringEpisodeToPrettyString(const AnilistMedia::NextAiringEpisode next_airing_episode) {
    if (next_airing_episode.airing_at == AnilistMedia::InvalidNextEp &&
        next_airing_episode.episode == AnilistMedia::InvalidNextEp) {
        return QStringLiteral("-");
    }

    const auto airing_at = next_airing_episode.airing_at != AnilistMedia::InvalidNextEp ?
        QDateTime::fromSecsSinceEpoch(next_airing_episode.airing_at).toString(QStringLiteral("ddd. dd.MMM.yyyy")) :
        QStringLiteral("?");

    const auto episode = next_airing_episode.episode != AnilistMedia::InvalidNextEp ?
        QString::number(next_airing_episode.episode) :
        QStringLiteral("?");

    return QStringLiteral("Ep.%1 - %2").arg(episode, airing_at);
}

