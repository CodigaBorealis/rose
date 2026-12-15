#include "roseplayer/Database/Database.hpp"
#include "roseplayer/Database/SqliteHelpers.hpp"
#include "roseplayer/Core/Types.hpp"
#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>
#include <sqlite3.h>
#include <stdexcept>
#include <vector>
#include <iostream>
namespace Rose{

    struct Database::Impl{

        using SQLitePtr = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>;

        explicit Impl(std::filesystem::path databaseFile)
            :
            file(std::move(databaseFile)),
            db(nullptr, &sqlite3_close){

                sqlite3* connection = nullptr;

                const int result = sqlite3_open(file.c_str(), &connection);

                if(result != SQLITE_OK){

                    std::string errorMessage = "Error opening database: " + std::string{sqlite3_errmsg(connection)};

                    if(connection) sqlite3_close(connection);

                    throw std::runtime_error(errorMessage);
                }

                db.reset(connection);

                SQL::execute(db.get(), SQL::InitDBQuery);

            }

        SQLitePtr db{nullptr, &sqlite3_close};
        std::filesystem::path file{};
    };

    namespace{

        std::int64_t nowTimestamp(){

            return duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        }

        std::int64_t lastInsertID(sqlite3* db){

            return sqlite3_last_insert_rowid(db);
        }

        bool exists(sqlite3* db, const char* query, std::int64_t id){

            Rose::SQL::Statement statement(db, query);
            statement.bind(1, id);

            return statement.step();
        }

    }

    Database::Database(std::filesystem::path sqlFile)
        :
        impl(std::make_unique<Impl>(std::move(sqlFile)))
        {}

    Database::~Database() = default;

    SongID Database::addSong(std::filesystem::path filepath){

        auto normalized = std::filesystem::weakly_canonical(filepath);

        if(!std::filesystem::exists(normalized)) throw std::runtime_error("Audio file does not exist");

        std::error_code ec{};

        SQL::Transaction transaction(impl->db.get());

        const auto now = nowTimestamp();

        SongID id{};

        {
            SQL::Statement statement(impl->db.get(), "INSERT INTO Songs (title, date_added) VALUES (?, ?);");

            const std::string title = normalized.stem().string();

            statement.bind(1, title);
            statement.bind(2, now);
            statement.execute();

            id.id = lastInsertID(impl->db.get());
        }

        {

            SQL::Statement statement(impl->db.get(), "INSERT INTO AudioFiles (song_id, path, file_size) " "VALUES (?, ?, ?);");

            std::error_code ec{};

            const auto fileSize = std::filesystem::file_size(normalized, ec);

            statement.bind(1, static_cast<std::int64_t>(id.id));
            statement.bind(2, normalized.string());
            statement.bind(3, static_cast<std::int64_t>(ec ? 0 : fileSize));

            statement.execute();
        }

        {

            SQL::Statement statement(impl->db.get(), "INSERT INTO PlaybackStatistics (song_id) VALUES (?);");

            statement.bind(1, static_cast<std::int64_t>(id.id));
            statement.execute();
        }

        transaction.commit();

        return id;
    }

    bool Database::removeSong(SongID id){

        SQL::Statement statement(impl->db.get(), "DELETE FROM Songs WHERE id = ?;");

        statement.bind(1, static_cast<std::int64_t>(id.id));
        statement.execute();

        return sqlite3_changes(impl->db.get()) > 0;
    }

    bool Database::updateSong(const Song& song){

        SQL::Transaction transaction(impl->db.get());

        {
            SQL::Statement statement(impl->db.get(), R"SQL(
                UPDATE Songs
                SET title = ?,
                    album_id = ?,
                    duration = ?,
                    release_date = ?,
                    track_number = ?,
                    disc_number = ?
                WHERE id = ?;
            )SQL");

        statement.bind(1, song.title);

        if(song.album){
            
            statement.bind(2, static_cast<std::int64_t>(song.album->id));

        }else{

            statement.bindNull(2);
        }

        statement.bind(3, static_cast<std::int64_t>(song.duration.count()));
        statement.bindNull(4);
        statement.bind(5, song.trackNumber);
        statement.bind(6, song.discNumber);
        statement.bind(7, static_cast<std::int64_t>(song.id.id));

        statement.execute();

        if(sqlite3_changes(impl->db.get()) == 0) return false;
    }

    {
        SQL::Statement remove(impl->db.get(), "DELETE FROM SongArtists WHERE song_id = ?;");

        remove.bind(1, static_cast<std::int64_t>(song.id.id));
        remove.execute();

        for(const auto& credit : song.artists){

                SQL::Statement insert(impl->db.get(),R"SQL(
                        INSERT INTO SongArtists
                        (song_id, artist_id, role, position)
                        VALUES (?, ?, ?, ?);
                    )SQL");

                insert.bind(1, static_cast<std::int64_t>(song.id.id));
                insert.bind(2, static_cast<std::int64_t>(credit.artist.id));
                insert.bind(3, static_cast<std::int64_t>(credit.role));
                insert.bind(4, credit.position);

                insert.execute();
            }
        }
        
        transaction.commit();

        return true;
    }

    PlaylistID Database::createPlaylist(std::string_view name){

        SQL::Statement statement(impl->db.get(), R"SQL(
                    INSERT INTO Playlists
                    (name, creation_date, last_update_date)
                    VALUES (?, ?, ?);
                )SQL");

            const auto now = nowTimestamp();

            statement.bind(1, name);
            statement.bind(2, now);
            statement.bind(3, now);

            statement.execute();

            return PlaylistID{static_cast<std::uint64_t>(lastInsertID(impl->db.get()))};
    }

    bool Database::removePlaylist(PlaylistID id){

        SQL::Statement statement(impl->db.get(), "DELETE FROM Playlists WHERE id = ?;");

        statement.bind(1, static_cast<std::int64_t>(id.id));
        statement.execute();

        return sqlite3_changes(impl->db.get()) > 0;
        
    }

    bool Database::updatePlaylist(const Playlist& playlist){

        SQL::Statement statement(impl->db.get(), R"SQL(
                    UPDATE Playlists
                    SET name = ?,
                        artwork_id = ?,
                        last_update_date = ?
                    WHERE id = ?;
                )SQL");

        statement.bind(1, playlist.name);

        if(playlist.artwork){

                statement.bind(2, static_cast<std::int64_t>(playlist.artwork->id));
        
        }else{

                statement.bindNull(2);
        }
        
        statement.bind(3, nowTimestamp());
        statement.bind(4, static_cast<std::int64_t>(playlist.id.id));

        statement.execute();

        return sqlite3_changes(impl->db.get()) > 0;
    }

    bool Database::addSongToPlaylist(SongID song, PlaylistID playlist, std::size_t position){

        SQL::Transaction transaction(impl->db.get());

        {
            SQL::Statement statement(impl->db.get(), R"SQL(
                    UPDATE PlaylistEntries
                    SET position = -position - 1
                    WHERE playlist_id = ? AND position >= ?;
                )SQL");

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.bind(2, static_cast<std::int64_t>(position));
            statement.execute();
        }

        {
            SQL::Statement statement(impl->db.get(), R"SQL(
                    UPDATE PlaylistEntries
                    SET position = -position
                    WHERE playlist_id = ? AND position < 0;
                )SQL");

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.execute();
        }

        {
            SQL::Statement statement(impl->db.get(), R"SQL(
                    INSERT INTO PlaylistEntries
                    (playlist_id, song_id, position, date_added)
                    VALUES (?, ?, ?, ?);
                )SQL");

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.bind(2, static_cast<std::int64_t>(song.id));
            statement.bind(3, static_cast<std::int64_t>(position));
            statement.bind(4, nowTimestamp());

            statement.execute();
        }

        {
            SQL::Statement statement(impl->db.get(), "UPDATE Playlists SET last_update_date = ? WHERE id = ?;"
            );

            statement.bind(1, nowTimestamp());
            statement.bind(2, static_cast<std::int64_t>(playlist.id));
            statement.execute();
        }

        transaction.commit();

        return true;
    }

    bool Database::moveSongInPlaylist(SongID song, PlaylistID playlist, std::size_t newPosition){

        return true;
    }

    bool Database::removeSongFromPlaylist(SongID song, PlaylistID playlist){

        SQL::Transaction transaction(impl->db.get());

        std::int64_t removedPosition = -1;

        {
            SQL::Statement statement(impl->db.get(), R"SQL(
                    SELECT position FROM PlaylistEntries
                    WHERE playlist_id = ? AND song_id = ?
                    ORDER BY position LIMIT 1;
                )SQL"
            );

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.bind(2, static_cast<std::int64_t>(song.id));

            if(!statement.step()) return false;

            removedPosition = statement.integer(0);
        }

        {
            SQL::Statement statement(impl->db.get(), R"SQL(
                    DELETE FROM PlaylistEntries
                    WHERE playlist_id = ? AND song_id = ? AND position = ?;
                )SQL"
            );

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.bind(2, static_cast<std::int64_t>(song.id));
            statement.bind(3, removedPosition);
            statement.execute();
        }

        {
            SQL::Statement statement(impl->db.get(), R"SQL(
                    UPDATE PlaylistEntries
                    SET position = -position - 1
                    WHERE playlist_id = ? AND position > ?;
                )SQL"
            );

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.bind(2, removedPosition);
            statement.execute();
        }

        {
            SQL::Statement statement(impl->db.get(), R"SQL(
                    UPDATE PlaylistEntries
                    SET position = -position - 2
                    WHERE playlist_id = ? AND position < 0;
                )SQL"
            );

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.execute();
        }

        {
            SQL::Statement statement(impl->db.get(), "UPDATE Playlists SET last_update_date = ? WHERE id = ?;");

            statement.bind(1, nowTimestamp());
            statement.bind(2, static_cast<std::int64_t>(playlist.id));
            statement.execute();
        }

        transaction.commit();

        return true;
        
    }

    AlbumID Database::addAlbum(const Album& album){

        SQL::Transaction transaction(impl->db.get());

        AlbumID id{};

        {
            SQL::Statement statement(impl->db.get(),R"SQL(
                    INSERT INTO Albums (
                        title,
                        artwork_id,
                        label,
                        catalog_number,
                        total_tracks,
                        total_discs,
                        is_compilation
                    )
                    VALUES (?, ?, ?, ?, ?, ?, ?);
                )SQL");

            statement.bind(1, album.title);

            if(album.artwork){

                statement.bind(2, static_cast<std::int64_t>(album.artwork->id));

            }else{

                statement.bindNull(2);
            }
            
            if(album.label){

                statement.bind(3, *album.label);

            }else{

                statement.bindNull(3);
            }

            if(album.catalogNumber){

                statement.bind(4, *album.catalogNumber);

            }else{

                statement.bindNull(4);
            }

            statement.bind(5, album.totalTracks);
            statement.bind(6, album.totalDiscs);
            statement.bind(7, album.isCompilation);

            statement.execute();

            id.id = lastInsertID(impl->db.get());
        }

        for(const auto& artist : album.artists){

            SQL::Statement statement(impl->db.get(), R"SQL(
                    INSERT INTO AlbumArtists
                    (album_id, artist_id, position)
                    VALUES (?, ?, ?);
                )SQL");

            statement.bind(1, static_cast<std::int64_t>(id.id));
            statement.bind(2, static_cast<std::int64_t>(artist.id));
            statement.bind(3, static_cast<std::uint32_t>(&artist - album.artists.data()));

            statement.execute();
        }

        transaction.commit();

        return id;
        
    }

    bool Database::removeAlbum(AlbumID id){

        SQL::Statement statement(impl->db.get(), "DELETE FROM Albums WHERE id = ?;");

        statement.bind(1, static_cast<std::int64_t>(id.id));
        statement.execute();

        return sqlite3_changes(impl->db.get()) > 0;
        
    }

    bool Database::updateAlbum(const Album& album){

        SQL::Transaction transaction(impl->db.get());

        {
            SQL::Statement statement(impl->db.get(), R"SQL(
                        UPDATE Albums
                        SET title = ?,
                            artwork_id = ?,
                            label = ?,
                            catalog_number = ?,
                            total_tracks = ?,
                            total_discs = ?,
                            is_compilation = ?
                        WHERE id = ?;
                    )SQL");

            statement.bind(1, album.title);

            if(album.artwork){

                statement.bind(2, static_cast<std::int64_t>(album.artwork->id));

            }else{
                
                statement.bindNull(2);
            }
            
            if(album.label){

                statement.bind(3, *album.label);

            }else{
                
                statement.bindNull(3);
            }
                
            if(album.catalogNumber){

                statement.bind(4, *album.catalogNumber);

            }else{

                statement.bindNull(4);
            }
            
            statement.bind(5, album.totalTracks);
            statement.bind(6, album.totalDiscs);
            statement.bind(7, album.isCompilation);
            statement.bind(8, static_cast<std::int64_t>(album.id.id));

            statement.execute();

            if(sqlite3_changes(impl->db.get()) == 0) return false;
        }

        {
            SQL::Statement remove(impl->db.get(), "DELETE FROM AlbumArtists WHERE album_id = ?;");

            remove.bind(1, static_cast<std::int64_t>(album.id.id));
            remove.execute();
        }

            for(std::size_t x = 0; x < album.artists.size(); ++x){

                SQL::Statement insert(impl->db.get(), R"SQL(
                        INSERT INTO AlbumArtists
                        (album_id, artist_id, position)
                        VALUES (?, ?, ?);
                    )SQL");

                insert.bind(1, static_cast<std::int64_t>(album.id.id));
                insert.bind(2, static_cast<std::int64_t>(album.artists[x].id));
                insert.bind(3, static_cast<std::uint32_t>(x));

                insert.execute();
            }

            transaction.commit();

            return true;
    }

    std::optional<Song> Database::getSongData(SongID id){

        Song song{};

        {
            SQL::Statement statement(impl->db.get(), R"SQL(
                SELECT
                s.id,
                s.title,
                s.album_id,
                s.duration,
                s.track_number,
                s.disc_number,
                a.path
                FROM Songs s
                LEFT JOIN AudioFiles a
                ON a.song_id = s.id
                        WHERE s.id = ?
                        ORDER BY a.id
                        LIMIT 1;
                    )SQL");

            statement.bind(1, static_cast<std::int64_t>(id.id));

            while(statement.step()){

                song.id = id;
                song.title = statement.string(1);

                if(!statement.isNull(2)) song.album = AlbumID{static_cast<std::uint64_t>(statement.integer(2))};

                song.duration = std::chrono::milliseconds{statement.integer(3)};

                song.trackNumber = statement.integer(4);
                song.discNumber = statement.integer(5);

                if(!statement.isNull(6)) {

                    AudioFile file{};

                    file.song = id;
                    file.path = statement.string(6);
                        
                    song.audioFiles.push_back(std::move(file));
                }
            }

            if(song.audioFiles.empty()) return std::nullopt;
        }

        {
            SQL::Statement statement(impl->db.get(), R"SQL(
                        SELECT artist_id, role, position
                        FROM SongArtists
                        WHERE song_id = ?
                        ORDER BY position;
                    )SQL");

            statement.bind(1, static_cast<std::int64_t>(id.id));

            while(statement.step()){

                ArtistCredit credit{};

                credit.artist.id = static_cast<std::uint64_t>(statement.integer(0));

                credit.role = static_cast<ArtistCredit::Role>(statement.integer(1));

                credit.position = static_cast<std::uint32_t>(statement.integer(2));

                song.artists.push_back(credit);
            }
        }

        {
            
            SQL::Statement statement(impl->db.get(), "SELECT genre_id FROM SongGenres WHERE song_id = ?;");

            statement.bind(1, static_cast<std::int64_t>(id.id));

            while(statement.step()){

                GenreID genre{};

                genre.id = static_cast<std::uint64_t>(statement.integer(0));

                song.genres.push_back(genre);
            } 
        }

        return song;
    }

    std::optional<Playlist> Database::getPlaylistData(PlaylistID playlist){

        return {};
    }

    std::optional<Album> Database::getAlbum(AlbumID album){

        return {};

    }

    std::optional<Artwork> Database::getArtwork(ArtworkID artwork){

        return {};
        
    }

    std::vector<Song> Database::getSongsByAlbum(AlbumID album){

        return {};
        
    }

    std::vector<Song> Database::getSongsByArtist(ArtistID artist){

        return {};
        
    }

    std::vector<Album> Database::getAlbumsByArtist(ArtistID artist){

        return {};
        
    }

    std::vector<PlaylistEntry> Database::getPlaylistEntries(PlaylistID playlist){

        std::vector<PlaylistEntry> entries{};

            SQL::Statement statement(impl->db.get(), R"SQL(
                SELECT
                song_id,
                position,
                    date_added
                FROM PlaylistEntries
                WHERE playlist_id = ?
                ORDER BY position ASC;
            )SQL");

            statement.bind(1, static_cast<std::int64_t>(playlist.id));

            while (statement.step()){

                PlaylistEntry entry{};

                entry.song = SongID{static_cast<std::uint64_t>(statement.integer(0))};

                entry.position = static_cast<std::size_t>(statement.integer(1));

                entry.dateAdded = std::chrono::sys_seconds{std::chrono::seconds{statement.integer(2)}};
                entries.push_back(std::move(entry));
            }

            return entries;
                
            }

    std::vector<Song> Database::getAllSongs(){

        std::vector<SongID> ids{};

        {
            SQL::Statement statement(impl->db.get(), "SELECT id FROM Songs ORDER BY id;");

            while (statement.step()){

                ids.push_back(SongID{static_cast<std::uint64_t>(statement.integer(0))});
            }
        }

        for(auto& song : ids){

            std::cout << "ID: " << song.id << "\n";
        }

        std::vector<Song> songs{};

        songs.reserve(ids.size());

        for(const auto& id : ids){

            if(auto song = getSongData(id)) songs.push_back(std::move(*song));
                
        }

        return songs;        
    }

    std::vector<Playlist> Database::getAllPlaylists(){

        return {};
        
    }

    std::vector<Album> Database::getAllAlbums(){

        std::vector<Album> result{};

        return result;
    }

    std::vector<Artwork> Database::getAllArtwork(){

        std::vector<Artwork> result{};

        return result;
    }
}