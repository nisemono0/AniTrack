#pragma once

#include <anime_relations.hpp>

#include <QObject>
#include <QString>
#include <QHash>


class AnimeRedirection final : public QObject {
    Q_OBJECT;
public:
    struct Redirection {
        int media_id;
        int episode;
    };
    explicit AnimeRedirection(QObject *parent = nullptr);
    ~AnimeRedirection() = default;

    Redirection redirect(const int media_id, const int episode) const;

private:
    anime_relations::Map redirections_;

    anime_relations::Map loadAnimeRelations() const;

};

