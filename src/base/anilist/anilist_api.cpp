#include "base/anilist/anilist_api.hpp"
#include "base/anilist/anilist_resources.hpp"
#include "base/anilist/anilist_config.hpp"
#include "base/anilist/anilist_keys.hpp"

#include "utils/file.hpp"
#include "utils/log.hpp"
#include "utils/enums.hpp"
#include "utils/anilist.hpp"
#include "utils/date.hpp"

#include <expected>
#include <optional>
#include <chrono>

#include <QByteArray>
#include <QRestReply>
#include <QJsonObject>
#include <QJsonArray>
#include <QHttpHeaders>


namespace {
enum class QueryType {
    Viewer,
    MediaListCollection,
    MediaSearch,
    SaveMediaListEntry,
    DeleteMediaListEntry,
    MediaIdsSearch
};

// Create a QByteArray of a query_type with added variables if given
// Returns a QString with an error message on failure
std::expected<QByteArray, QString> createQuery(QueryType query_type, const QJsonObject &variables = {}) {
    QString query;
    switch (query_type) {
        case QueryType::Viewer: {
            query = FileUtils::readFile(AnilistResources::Viewer);
            break;
        }
        case QueryType::MediaListCollection: {
            QStringList fragmented_query;
            fragmented_query.append(FileUtils::readFile(AnilistResources::MediaFields));
            fragmented_query.append(FileUtils::readFile(AnilistResources::EntryFields));
            fragmented_query.append(FileUtils::readFile(AnilistResources::MediaListCollection));
            query = fragmented_query.join(QChar::LineFeed);
            break;
        }
        case QueryType::MediaSearch:{
            QStringList fragmented_query;
            fragmented_query.append(FileUtils::readFile(AnilistResources::MediaFields));
            fragmented_query.append(FileUtils::readFile(AnilistResources::MediaSearch));
            query = fragmented_query.join(QChar::LineFeed);
            break;
        }
        case QueryType::SaveMediaListEntry: {
            QStringList fragmented_query;
            fragmented_query.append(FileUtils::readFile(AnilistResources::MediaFields));
            fragmented_query.append(FileUtils::readFile(AnilistResources::EntryFields));
            fragmented_query.append(FileUtils::readFile(AnilistResources::SaveMediaListEntry));
            query = fragmented_query.join(QChar::LineFeed);
            break;
        }
        case QueryType::DeleteMediaListEntry: {
            query = FileUtils::readFile(AnilistResources::DeleteMediaListEntry);
            break;
        }
        case QueryType::MediaIdsSearch: {
            QStringList fragmented_query;
            fragmented_query.append(FileUtils::readFile(AnilistResources::MediaFields));
            fragmented_query.append(FileUtils::readFile(AnilistResources::MediaIdsSearch));
            query = fragmented_query.join(QChar::LineFeed);
            break;
        }
        default:
            return std::unexpected(
                QStringLiteral("Query type does not exist")
            );
    }

    if (query.isEmpty()) {
        return std::unexpected(
            QStringLiteral("Query is empty")
        );
    }

    QJsonObject query_json;
    query_json[QStringLiteral("query")] = query;
    query_json[QStringLiteral("variables")] = variables;

    return QJsonDocument(query_json).toJson(QJsonDocument::Compact);
}

// Read the json api response from a network_reply and return the QJsonDocument
// Returns a QString with an error message on failure
std::expected<QJsonDocument, QString> readJsonResponse(QNetworkReply *network_reply) {
    QRestReply rest_reply(network_reply);

    // Network error
    if (rest_reply.hasError()) {
        return std::unexpected(rest_reply.errorString());
    }

    QJsonParseError parse_error;
    const auto response = rest_reply.readJson(&parse_error);

    // Parse error
    if (!response) {
        return std::unexpected(parse_error.errorString());
    }

    if (!response->isObject()) {
        return std::unexpected(QStringLiteral("JSON response is not and object"));
    }

    // Response json object
    const QJsonObject response_obj = response->object();

    // Return the response QJsonDocument if response json has no api errors
    if (!response_obj.contains(AnilistKeys::Common::Errors)) {
        return response.value();
    }

    // Read the api errors and return a formatted QString with them
    QStringList api_errors;
    const QJsonArray response_errors = response_obj.value(AnilistKeys::Common::Errors).toArray();
    // Base errors
    for (const auto &error : response_errors) {
        const QJsonObject error_obj = error.toObject();
        const QString error_text = error_obj.value(AnilistKeys::Common::Message).toString();
        const QString error_status = QString::number(
            error_obj.value(AnilistKeys::Common::Status).toInt()
        );
        api_errors.append(
            QStringLiteral("%1 [%2].").arg(error_text, error_status)
        );

        // No validation errors, continue
        if (!error_obj.contains(AnilistKeys::Common::Validation)) {
            continue;
        }

        // Validation errors
        const QJsonObject validation_obj = error_obj.value(AnilistKeys::Common::Validation).toObject();
        for (const auto &[key, value] : validation_obj.asKeyValueRange()) {
            QStringList validation_errors;
            const QJsonArray json_array = value.toArray();
            for (const auto &validation_text : json_array) {
                validation_errors.append(
                    QStringLiteral(" -> %1: %2").arg(key.toString(), validation_text.toString())
                );
            }
            api_errors.append(
                validation_errors.join(QChar::LineFeed)
            );
        }
    }

    return std::unexpected(api_errors.join(QChar::LineFeed));
}

// Checks if json_object has a "data" object as root and returns it
// if it exists, otherwise return a QString error message
std::expected<QJsonObject, QString> extractDataObject(const QJsonObject &json_object) {
    const QJsonValue data_value = json_object.value(AnilistKeys::Common::Data);
    if (data_value.isUndefined()) {
        return std::unexpected(QStringLiteral("Missing JSON key: %1").arg(AnilistKeys::Common::Data));
    }

    if (!data_value.isObject()) {
        return std::unexpected(QStringLiteral("Invalid JSON type for key: %1 (not an object)").arg(AnilistKeys::Common::Data));
    }

    return data_value.toObject();
}

// Checks if the network_reply is rate limited and returns the remaining
// rate limit time in std::chrono::seconds duration
std::optional<std::chrono::seconds> processRateLimit(QNetworkReply *network_reply) {
    const auto status_code = network_reply->attribute(
        QNetworkRequest::HttpStatusCodeAttribute
    ).toInt();

    // check if TooManyRequests status code first
    if (status_code != AnilistConfig::HttpStatusCode::TooManyRequests) {
        return std::nullopt;
    }

    const auto reply_headers = network_reply->headers();

    // try to get the RetryAfter header for remaining time in seconds
    const auto retry_after_header = reply_headers.value(
        QHttpHeaders::WellKnownHeader::RetryAfter
    );

    bool ok = false;
    const int retry_seconds = retry_after_header.toInt(&ok);

    if (ok && retry_seconds > 0) {
        return std::chrono::seconds(retry_seconds);
    }

    // fallback to X-RateLimit-Reset header and calculate remaining time
    const auto rate_limit_reset_header = reply_headers.value(
        AnilistConfig::HttpHeader::XRateLimitReset
    );

    const qint64 reset_timestamp = rate_limit_reset_header.toLongLong(&ok);

    if (ok) {
        const qint64 current_timestamp = DateUtils::currentEpochTime();
        const qint64 remaining_seconds = reset_timestamp - current_timestamp;

        return std::chrono::seconds(
            qMax(0 ,remaining_seconds)
        );
    }

    // if status code was TooManyRequests but couldn't get a remaining time
    // fallback to the default 1 minute timeout mentioned in anilist api docs
    return std::chrono::seconds(60);
}

struct RateLimitInfo {
    int limit = 0;
    int remaining = 0;
};
// Return a RateLimitInfo struct with api request limit and remaining api calls
std::optional<RateLimitInfo> processRateLimitInfo(QNetworkReply *network_reply) {
    const auto reply_headers = network_reply->headers();

    bool ok_limit = false;
    bool ok_remaining = false;

    const int limit = reply_headers.value(
        AnilistConfig::HttpHeader::XRateLimitLimit
    ).toInt(&ok_limit);

    const int remaining = reply_headers.value(
        AnilistConfig::HttpHeader::XRateLimitRemaining
    ).toInt(&ok_remaining);

    if (!ok_limit || !ok_remaining) {
        return std::nullopt;
    }

    return RateLimitInfo{
        .limit = limit,
        .remaining = remaining
    };
}
} // namespace


AnilistApi::AnilistApi(
    Network *network,
    AnilistAccount *anilist_account,
    QObject *parent
) : QObject(parent),
    anilist_account_(anilist_account),
    network_(network) {

    this->rate_limit_timer_ = new QTimer(this);
    this->rate_limit_timer_->setSingleShot(true);
}

void AnilistApi::fetchUser() {
    if (this->isRateLimited()) {
        const QString message = QStringLiteral("AniList rate limited. Try after: %1s").arg(
            std::chrono::ceil<std::chrono::seconds>(
                this->rate_limit_timer_->remainingTimeAsDuration()
            ).count()
        );
        Log::warning(CONTEXT_CLASS, message);
        emit userFetchFailed(message);
        return;
    }

    Log::info(
        CONTEXT_CLASS,
        QStringLiteral("Fetching anilist user...")
    );

    const auto query = createQuery(QueryType::Viewer);
    if (!query) {
        emit userFetchFailed(query.error());
        return;
    }

    QNetworkReply *network_reply = this->network_->postJson(
        AnilistConfig::ApiUrl,
        query.value(),
        this->anilist_account_->authToken()
    );
    connect(network_reply, &QNetworkReply::finished, this, [this, network_reply] {
        const auto rate_limit = processRateLimit(network_reply);
        if (rate_limit) {
            this->rate_limit_timer_->start(
                rate_limit.value()
            );

            const QString message = QStringLiteral("Anilist rate limited for %1s").arg(
                rate_limit.value().count()
            );
            Log::warning(CONTEXT_CLASS, message);
            emit userFetchFailed(message);

            network_reply->deleteLater();
            return;
        }

        const auto rate_limit_info = processRateLimitInfo(network_reply);
        if (rate_limit_info) {
            Log::info(
                CONTEXT_CLASS,
                QStringLiteral("Anilist api requests remaining: %1/%2").arg(rate_limit_info->remaining)
                                                                       .arg(rate_limit_info->limit)
            );
        }

        const auto response = readJsonResponse(network_reply);
        network_reply->deleteLater();

        if (!response) {
            emit userFetchFailed(response.error());
            return;
        }

        const auto data_object = extractDataObject(response->object());
        if (!data_object) {
            Log::error(CONTEXT_CLASS, data_object.error());
            emit userFetchFailed(data_object.error());
            return;
        }

        AnilistAccount::User user = AnilistAccount::userFromViewerJson(
            data_object->value(AnilistKeys::Query::Viewer).toObject()
        );

        Log::info(
            CONTEXT_CLASS,
            QStringLiteral("Fetched user %1 (%2)").arg(user.username).arg(user.user_id)
        );

        emit userFetchFinished(user);
    });
}

void AnilistApi::fetchList() {
    if (this->isRateLimited()) {
        const QString message = QStringLiteral("AniList rate limited. Try after: %1s").arg(
            std::chrono::ceil<std::chrono::seconds>(
                this->rate_limit_timer_->remainingTimeAsDuration()
            ).count()
        );
        Log::warning(CONTEXT_CLASS, message);
        emit fetchListFailed(message);
        return;
    }

    Log::info(
        CONTEXT_CLASS,
        QStringLiteral("Fetching anilist anime list...")
    );

    QJsonObject query_variables;
    query_variables[AnilistKeys::Variables::UserId] = this->anilist_account_->user().user_id;

    const auto query = createQuery(
        QueryType::MediaListCollection,
        query_variables
    );

    if (!query) {
        emit fetchListFailed(query.error());
        return;
    }

    QNetworkReply *network_reply = this->network_->postJson(
        AnilistConfig::ApiUrl,
        query.value(),
        this->anilist_account_->authToken()
    );

    connect(network_reply, &QNetworkReply::finished, this, [this, network_reply] {
        const auto rate_limit = processRateLimit(network_reply);
        if (rate_limit) {
            this->rate_limit_timer_->start(
                rate_limit.value()
            );

            const QString message = QStringLiteral("Anilist rate limited for %1s").arg(
                rate_limit.value().count()
            );
            Log::warning(CONTEXT_CLASS, message);
            emit fetchListFailed(message);

            network_reply->deleteLater();
            return;
        }

        const auto rate_limit_info = processRateLimitInfo(network_reply);
        if (rate_limit_info) {
            Log::info(
                CONTEXT_CLASS,
                QStringLiteral("Anilist api requests remaining: %1/%2").arg(rate_limit_info->remaining)
                                                                       .arg(rate_limit_info->limit)
            );
        }

        const auto response = readJsonResponse(network_reply);
        network_reply->deleteLater();

        if (!response) {
            emit fetchListFailed(response.error());
            return;
        }

        const auto data_object = extractDataObject(response->object());
        if (!data_object) {
            Log::error(CONTEXT_CLASS, data_object.error());
            emit fetchListFailed(data_object.error());
            return;
        }

        const QJsonArray lists_array = data_object->value(AnilistKeys::Query::MediaListCollection).toObject()
                                                   .value(AnilistKeys::MediaListCollection::Lists).toArray();

        QList<AnilistAnime> anilist_anime;
        for (const auto &list : lists_array) {
            const QJsonArray entries_array = list.toObject().value(AnilistKeys::MediaListGroup::Entries).toArray();
            for (const auto &entry : entries_array) {
                AnilistAnime anime;
                anime.entry = AnilistEntry::fromResponseJson(entry.toObject());
                anime.media = AnilistMedia::fromResponseJson(
                    entry.toObject().value(AnilistKeys::MediaList::Media).toObject()
                );
                anime.media.in_list = true;

                anilist_anime.append(std::move(anime));
            }
        }

        Log::info(
            CONTEXT_CLASS,
            QStringLiteral("Fetched %1 anime entries").arg(anilist_anime.size())
        );

        emit fetchListFinished(anilist_anime);
    });
}

void AnilistApi::addAnime(const AnilistAnime &anime) {
    if (this->isRateLimited()) {
        const QString message = QStringLiteral("AniList rate limited. Try after: %1s").arg(
            std::chrono::ceil<std::chrono::seconds>(
                this->rate_limit_timer_->remainingTimeAsDuration()
            ).count()
        );
        Log::warning(CONTEXT_CLASS, message);
        emit addAnimeFailed(message);
        return;
    }

    Log::info(
        CONTEXT_CLASS,
        QStringLiteral("Adding anime to list...")
    );

    QJsonObject query_variables;
    query_variables[AnilistKeys::Variables::MediaId] = anime.media.id;
    query_variables[AnilistKeys::Variables::Status] = EnumsUtils::stringFromEnum(anime.entry.state().status, QStringLiteral("INVALID"));
    query_variables[AnilistKeys::Variables::ScoreRaw] = anime.entry.state().score;
    query_variables[AnilistKeys::Variables::Progress] = anime.entry.state().progress;
    query_variables[AnilistKeys::Variables::Repeat] = anime.entry.state().repeat;
    query_variables[AnilistKeys::Variables::Notes] = anime.entry.state().notes;
    query_variables[AnilistKeys::Variables::StartedAt] = AnilistUtils::fuzzyDateFromDate(anime.entry.state().started_at);
    query_variables[AnilistKeys::Variables::CompletedAt] = AnilistUtils::fuzzyDateFromDate(anime.entry.state().completed_at);

    const auto query = createQuery(
        QueryType::SaveMediaListEntry,
        query_variables
    );

    if (!query) {
        emit addAnimeFailed(query.error());
        return;
    }

    QNetworkReply *network_reply = this->network_->postJson(
        AnilistConfig::ApiUrl,
        query.value(),
        this->anilist_account_->authToken()
    );

    connect(network_reply, &QNetworkReply::finished, this, [this, network_reply, anime] {
        const auto rate_limit = processRateLimit(network_reply);
        if (rate_limit) {
            this->rate_limit_timer_->start(
                rate_limit.value()
            );

            const QString message = QStringLiteral("Anilist rate limited for %1s").arg(
                rate_limit.value().count()
            );
            Log::warning(CONTEXT_CLASS, message);
            emit addAnimeFailed(message);

            network_reply->deleteLater();
            return;
        }

        const auto rate_limit_info = processRateLimitInfo(network_reply);
        if (rate_limit_info) {
            Log::info(
                CONTEXT_CLASS,
                QStringLiteral("Anilist api requests remaining: %1/%2").arg(rate_limit_info->remaining)
                                                                       .arg(rate_limit_info->limit)
            );
        }

        const auto response = readJsonResponse(network_reply);
        network_reply->deleteLater();

        if (!response) {
            emit addAnimeFailed(response.error());
            return;
        }

        const auto data_object = extractDataObject(response->object());
        if (!data_object) {
            Log::error(CONTEXT_CLASS, data_object.error());
            emit addAnimeFailed(data_object.error());
            return;
        }

        const QJsonObject anime_obj = data_object->value(AnilistKeys::Mutation::SaveMediaListEntry).toObject();
        AnilistAnime added_anime{
            AnilistEntry::fromResponseJson(anime_obj),
            AnilistMedia::fromResponseJson(anime_obj.value(AnilistKeys::MediaList::Media).toObject())
        };

        added_anime.entry.setLocalId(anime.entry.localId());

        Log::info(
            CONTEXT_CLASS,
            QStringLiteral("Added local anime to anilist: %1").arg(added_anime.media.id)
        );

        emit addAnimeFinished(added_anime);
    });
}

void AnilistApi::updateAnime(const AnilistAnime &anime) {
    if (this->isRateLimited()) {
        const QString message = QStringLiteral("AniList rate limited. Try after: %1s").arg(
            std::chrono::ceil<std::chrono::seconds>(
                this->rate_limit_timer_->remainingTimeAsDuration()
            ).count()
        );
        Log::warning(CONTEXT_CLASS, message);
        emit updateAnimeFailed(message);
        return;
    }

    Log::info(
        CONTEXT_CLASS,
        QStringLiteral("Update anime on anilist...")
    );

    QJsonObject query_variables;
    query_variables[AnilistKeys::Variables::SaveMediaListEntryId] = anime.entry.id();
    query_variables[AnilistKeys::Variables::MediaId] = anime.media.id;
    query_variables[AnilistKeys::Variables::Status] = EnumsUtils::stringFromEnum(anime.entry.state().status, QStringLiteral("INVALID"));
    query_variables[AnilistKeys::Variables::ScoreRaw] = anime.entry.state().score;
    query_variables[AnilistKeys::Variables::Progress] = anime.entry.state().progress;
    query_variables[AnilistKeys::Variables::Repeat] = anime.entry.state().repeat;
    query_variables[AnilistKeys::Variables::Notes] = anime.entry.state().notes;
    query_variables[AnilistKeys::Variables::StartedAt] = AnilistUtils::fuzzyDateFromDate(anime.entry.state().started_at);
    query_variables[AnilistKeys::Variables::CompletedAt] = AnilistUtils::fuzzyDateFromDate(anime.entry.state().completed_at);

    const auto query = createQuery(
        QueryType::SaveMediaListEntry,
        query_variables
    );

    if (!query) {
        emit updateAnimeFailed(query.error());
        return;
    }

    QNetworkReply *network_reply = this->network_->postJson(
        AnilistConfig::ApiUrl,
        query.value(),
        this->anilist_account_->authToken()
    );

    connect(network_reply, &QNetworkReply::finished, this, [this, network_reply, anime] {
        const auto rate_limit = processRateLimit(network_reply);
        if (rate_limit) {
            this->rate_limit_timer_->start(
                rate_limit.value()
            );

            const QString message = QStringLiteral("Anilist rate limited for %1s").arg(
                rate_limit.value().count()
            );
            Log::warning(CONTEXT_CLASS, message);
            emit updateAnimeFailed(message);

            network_reply->deleteLater();
            return;
        }

        const auto rate_limit_info = processRateLimitInfo(network_reply);
        if (rate_limit_info) {
            Log::info(
                CONTEXT_CLASS,
                QStringLiteral("Anilist api requests remaining: %1/%2").arg(rate_limit_info->remaining)
                                                                       .arg(rate_limit_info->limit)
            );
        }

        const auto response = readJsonResponse(network_reply);
        network_reply->deleteLater();

        if (!response) {
            emit updateAnimeFailed(response.error());
            return;
        }

        const auto data_object = extractDataObject(response->object());
        if (!data_object) {
            Log::error(CONTEXT_CLASS, data_object.error());
            emit updateAnimeFailed(data_object.error());
            return;
        }

        const QJsonObject anime_obj = data_object->value(AnilistKeys::Mutation::SaveMediaListEntry).toObject();
        AnilistAnime updated_anime{
            AnilistEntry::fromResponseJson(anime_obj),
            AnilistMedia::fromResponseJson(anime_obj.value(AnilistKeys::MediaList::Media).toObject())
        };

        updated_anime.entry.setLocalId(anime.entry.localId());

        Log::info(
            CONTEXT_CLASS,
            QStringLiteral("Updated local anime to anilist: %1").arg(updated_anime.media.id)
        );

        emit updateAnimeFinished(updated_anime);
    });
}

void AnilistApi::deleteAnime(const AnilistAnime &anime) {
    if (this->isRateLimited()) {
        const QString message = QStringLiteral("AniList rate limited. Try after: %1s").arg(
            std::chrono::ceil<std::chrono::seconds>(
                this->rate_limit_timer_->remainingTimeAsDuration()
            ).count()
        );
        Log::warning(CONTEXT_CLASS, message);
        emit deleteAnimeFailed(message);
        return;
    }

    Log::info(
        CONTEXT_CLASS,
        QStringLiteral("Removing anime from anilist...")
    );

    QJsonObject query_variables;
    query_variables[AnilistKeys::Variables::DeleteMediaListEntryId] = anime.entry.id();

    const auto query = createQuery(
        QueryType::DeleteMediaListEntry,
        query_variables
    );

    if (!query) {
        emit deleteAnimeFailed(query.error());
        return;
    }

    QNetworkReply *network_reply = this->network_->postJson(
        AnilistConfig::ApiUrl,
        query.value(),
        this->anilist_account_->authToken()
    );

    connect(network_reply, &QNetworkReply::finished, this, [this, network_reply, anime] {
        const auto rate_limit = processRateLimit(network_reply);
        if (rate_limit) {
            this->rate_limit_timer_->start(
                rate_limit.value()
            );

            const QString message = QStringLiteral("Anilist rate limited for %1s").arg(
                rate_limit.value().count()
            );
            Log::warning(CONTEXT_CLASS, message);
            emit deleteAnimeFailed(message);

            network_reply->deleteLater();
            return;
        }

        const auto rate_limit_info = processRateLimitInfo(network_reply);
        if (rate_limit_info) {
            Log::info(
                CONTEXT_CLASS,
                QStringLiteral("Anilist api requests remaining: %1/%2").arg(rate_limit_info->remaining)
                                                                       .arg(rate_limit_info->limit)
            );
        }

        const auto response = readJsonResponse(network_reply);
        network_reply->deleteLater();

        if (!response) {
            emit deleteAnimeFailed(response.error());
            return;
        }


        const auto data_object = extractDataObject(response->object());
        if (!data_object) {
            Log::error(CONTEXT_CLASS, data_object.error());
            emit deleteAnimeFailed(data_object.error());
            return;
        }

        const bool is_deleted = data_object->value(AnilistKeys::Mutation::DeleteMediaListEntry).toObject()
                                            .value(AnilistKeys::DeleteMediaListEntry::Deleted).toBool();

        if (!is_deleted) {
            const QString msg = QStringLiteral("Anilist failed to remove: %1").arg(anime.entry.id());
            Log::warning(
                CONTEXT_CLASS,
                msg
            );
            emit deleteAnimeFailed(msg);
            return;
        }

        Log::info(
            CONTEXT_CLASS,
            QStringLiteral("Removed anime from anilist: %1").arg(anime.media.id)
        );

        emit deleteAnimeFinished(anime.entry.localId());
    });
}

void AnilistApi::searchAnime(const QString &title) {
    if (this->isRateLimited()) {
        const QString message = QStringLiteral("AniList rate limited. Try after: %1s").arg(
            std::chrono::ceil<std::chrono::seconds>(
                this->rate_limit_timer_->remainingTimeAsDuration()
            ).count()
        );
        Log::warning(CONTEXT_CLASS, message);
        emit searchAnimeFailed(message);
        return;
    }

    Log::info(
        CONTEXT_CLASS,
        QStringLiteral("Searching anime...")
    );

    QJsonObject query_variables;
    query_variables[AnilistKeys::Variables::Search] = title;

    const auto query = createQuery(
        QueryType::MediaSearch,
        query_variables
    );

    if (!query) {
        emit searchAnimeFailed(query.error());
        return;
    }

    QNetworkReply *network_reply = this->network_->postJson(
        AnilistConfig::ApiUrl,
        query.value(),
        this->anilist_account_->authToken()
    );

    connect(network_reply, &QNetworkReply::finished, this, [this, network_reply, title] {
        const auto rate_limit = processRateLimit(network_reply);
        if (rate_limit) {
            this->rate_limit_timer_->start(
                rate_limit.value()
            );

            const QString message = QStringLiteral("Anilist rate limited for %1s").arg(
                rate_limit.value().count()
            );
            Log::warning(CONTEXT_CLASS, message);
            emit searchAnimeFailed(message);

            network_reply->deleteLater();
            return;
        }

        const auto rate_limit_info = processRateLimitInfo(network_reply);
        if (rate_limit_info) {
            Log::info(
                CONTEXT_CLASS,
                QStringLiteral("Anilist api requests remaining: %1/%2").arg(rate_limit_info->remaining)
                                                                       .arg(rate_limit_info->limit)
            );
        }

        const auto response = readJsonResponse(network_reply);
        network_reply->deleteLater();

        if (!response) {
            emit searchAnimeFailed(response.error());
            return;
        }

        const auto data_object = extractDataObject(response->object());
        if (!data_object) {
            Log::error(CONTEXT_CLASS, data_object.error());
            emit searchAnimeFailed(data_object.error());
            return;
        }

        const QJsonArray media_array = data_object->value(AnilistKeys::Query::Page).toObject()
                                                   .value(AnilistKeys::Page::Media).toArray();

        QList<AnilistMedia> anime_search_results;
        for (const auto &media : media_array) {
            anime_search_results.append(
                AnilistMedia::fromResponseJson(media.toObject())
            );
        }

        Log::info(
            CONTEXT_CLASS,
            QStringLiteral("Search finished for: %1 (found %2)").arg(title).arg(anime_search_results.size())
        );

        emit searchAnimeFinished(anime_search_results);
    });
}

bool AnilistApi::isRateLimited() const {
    return this->rate_limit_timer_->isActive();
}

