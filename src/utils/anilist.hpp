#pragma once

#include "base/anilist/anilist_media.hpp"
#include "base/anilist/anilist_entry.hpp"
#include "base/anilist/anilist_account.hpp"
#include "base/anilist/anilist_keys.hpp"

#include <QString>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDate>


namespace AnilistUtils {
// Return a QDate from an anilist FuzzyDate json_object
QDate dateFromFuzzyDate(const QJsonObject &fuzzy_date_obj);
// Returns a FuzzyDate json object from a QDate
QJsonObject fuzzyDateFromDate(const QDate &date);

// Returns a QString representing a json object from a NextAiringEpisode
QString jsonStringFromNextAiringEpisode(const AnilistMedia::NextAiringEpisode next_airing_episode);
// Returns a NextAiringEpisode from a json string
AnilistMedia::NextAiringEpisode nextAiringEpisodeFromJsonString(const QString &json_string);

// Return a QList of ExternalLinks from a ExternalLinks json array
QList<AnilistMedia::ExternalLinks> externalLinksFromJsonArray(const QJsonArray &json_array);
// Return a QList of ExternalLinks from a json array string
QList<AnilistMedia::ExternalLinks> externalLinksFromJsonString(const QString &json_string);
// Returns a QString representing a json array of objects from a QList<ExternalLinks>
QString jsonStringFromExternalLinks(const QList<AnilistMedia::ExternalLinks> &external_links);

// Return a QList of Producers from an Edges json_array
QList<AnilistMedia::Producer> producersFromJsonArray(const QJsonArray &edges_array);
// Return a QList of Studios from an Edges json_array
QList<AnilistMedia::Studio> studiosFromJsonArray(const QJsonArray &edges_array);

// Template that returns a QString represeting a json array from a QList
// of AnilistMedia studios or producers
template<typename T>
QString jsonStringFromStudiosProducers(const QList<T> &studios_producers) {
    QJsonArray json_array;

    for (const auto &item : std::as_const(studios_producers)) {
        QJsonObject json_obj;
        json_obj[AnilistKeys::Studio::Name] = item.name;
        json_obj[AnilistKeys::Studio::SiteUrl] = item.site_url;

        json_array.append(json_obj);
    }

    return QString::fromUtf8(
        QJsonDocument(json_array).toJson(QJsonDocument::Compact)
    );
}

// Template that returns a QList of AnilistMedia studios or producers from
// a json array QString
template<typename T>
QList<T> studiosProducersFromJsonString(const QString &json_string) {
    QList<T> list;

    const QJsonDocument json_doc = QJsonDocument::fromJson(json_string.toUtf8());
    if (!json_doc.isArray()) {
        return list;
    }

    const QJsonArray json_array = json_doc.array();

    for (const auto &item : json_array) {
        const QJsonObject json_obj = item.toObject();
        T type;
        type.name = json_obj.value(AnilistKeys::Studio::Name).toString();
        type.site_url = json_obj.value(AnilistKeys::Studio::SiteUrl).toString();

        list.append(type);
    }

    return list;
}

// Return formatted strings from various anime data
QString mediaFormatToPrettyString(AnilistMedia::Format format);
QString mediaSeasonToPrettyString(AnilistMedia::Season season, int season_year);
QString epochToPrettyString(qint64 entry_epoch, qint64 current_epoch);
QString dateToPrettyString(const QDate &date);
QString entryScoreToPrettyString(int score, AnilistAccount::ScoreFormat format);
QString mediaScoreToPrettyString(int score);
QString entryStatusToPrettyString(AnilistEntry::Status status);
QString rewatchToPrettyString(int rewatch);
QString mediaStatusToPrettyString(AnilistMedia::Status status);
QString animeTitleToPrettyString(const AnilistMedia::Title &title, AnilistAccount::TitleLanguage title_language);
QString mediaEpisodesToPrettyString(int episodes);
QString mediaNextAiringEpisodeToPrettyString(const AnilistMedia::NextAiringEpisode next_airing_episode);

} // namespace AnilistUtils

