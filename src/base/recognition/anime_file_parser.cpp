#include "base/recognition/anime_file_parser.hpp"

#include <charconv>
#include <algorithm>
#include <string>
#include <vector>

#include <anitomy.hpp>


std::expected<AnimeFileParser::AnimeFileInfo, QString> AnimeFileParser::parse(const QString &filename) {
    if (filename.isEmpty()) {
        return std::unexpected(QStringLiteral("No anime filename given"));
    }

    const std::string utf8_filename = filename.normalized(QString::NormalizationForm_KC).toUtf8().toStdString();
    std::vector<anitomy::Element> elements = anitomy::parse(utf8_filename);

    AnimeFileParser::AnimeFileInfo parsed_anime_file;

    // Get the parsed anime title
    const auto title_element = std::ranges::find_if(elements, [] (const anitomy::Element &element) {
        return element.kind == anitomy::ElementKind::Title;
    });
    if (title_element != elements.end()) {
        parsed_anime_file.title = QString::fromStdString(title_element->value);
    } else {
        return std::unexpected(QStringLiteral("Failed to retrieve filename title: %1").arg(filename));
    }

    // Get the parsed episode number
    const auto episode_element = std::ranges::find_if(elements, [] (const anitomy::Element &element) {
        return element.kind == anitomy::ElementKind::Episode;
    });
    if (episode_element != elements.end()) {
        const auto result = std::from_chars(
            episode_element->value.data(),
            episode_element->value.data() + episode_element->value.size(),
            parsed_anime_file.episode,
            10
        );

        // If parsing fails or the parsed episode <= 0, use DefaultEpisode
        if (result.ec != std::errc{} || parsed_anime_file.episode <= 0) {
            parsed_anime_file.episode = DefaultEpisode;
        }
    }

    // Get the parsed season text and append it to the title
    const auto season_element = std::ranges::find_if(elements, [] (const anitomy::Element &element) {
        return element.kind == anitomy::ElementKind::Season;
    });
    if (season_element != elements.end()) {
        const auto first_non_zero = season_element->value.find_first_not_of('0');

        if (first_non_zero == std::string::npos) {
            season_element->value = "0";
        } else {
            season_element->value.erase(0, first_non_zero);
        }

        parsed_anime_file.title.append(
            QStringLiteral(" S%1").arg(season_element->value)
        );
    }

    // Get the parsed release group
    const auto release_group_element = std::ranges::find_if(elements, [] (const anitomy::Element &element) {
        return element.kind == anitomy::ElementKind::ReleaseGroup;
    });
    if (release_group_element != elements.end()) {
        parsed_anime_file.release_group = QString::fromStdString(release_group_element->value);
    }

    return parsed_anime_file;
}

