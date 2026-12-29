#pragma once

#include <expected>

#include <QString>


namespace AnimeFileParser {
inline constexpr int DefaultEpisode = 1;
struct AnimeFileInfo {
    QString title;
    QString release_group = QStringLiteral("Unknown");
    int episode = DefaultEpisode;
};

std::expected<AnimeFileInfo, QString> parse(const QString &filename);
} // namespace AnimeFileParser

