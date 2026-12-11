#pragma once
#include <sqlite3.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <cstdint>

namespace Rose::SQL{

    inline constexpr const char* InitDBQuery = R"SQL(

            CREATE TABLE IF NOT EXISTS Artwork (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                cache_path TEXT NOT NULL,
                mime_type TEXT NOT NULL,
                width INTEGER NOT NULL DEFAULT 0,
                height INTEGER NOT NULL DEFAULT 0,
                type INTEGER NOT NULL DEFAULT 0
            );

            CREATE TABLE IF NOT EXISTS Artists (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL,
                biography TEXT,
                artwork_id INTEGER,
                formation_date TEXT,
                FOREIGN KEY (artwork_id)
                    REFERENCES Artwork(id)
                    ON DELETE SET NULL
            );

            CREATE TABLE IF NOT EXISTS Genres (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL UNIQUE
            );

            CREATE TABLE IF NOT EXISTS Albums (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                title TEXT NOT NULL,
                artwork_id INTEGER,
                release_date TEXT,
                label TEXT,
                catalog_number TEXT,
                total_tracks INTEGER NOT NULL DEFAULT 0,
                total_discs INTEGER NOT NULL DEFAULT 0,
                is_compilation INTEGER NOT NULL DEFAULT 0,
                FOREIGN KEY (artwork_id)
                    REFERENCES Artwork(id)
                    ON DELETE SET NULL
            );

            CREATE TABLE IF NOT EXISTS Songs (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                title TEXT NOT NULL,
                album_id INTEGER,
                duration INTEGER NOT NULL DEFAULT 0,
                release_date TEXT,
                track_number INTEGER NOT NULL DEFAULT 0,
                disc_number INTEGER NOT NULL DEFAULT 0,
                date_added INTEGER NOT NULL,
                FOREIGN KEY (album_id)
                    REFERENCES Albums(id)
                    ON DELETE SET NULL
            );

            CREATE TABLE IF NOT EXISTS AudioFiles (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                song_id INTEGER NOT NULL,
                path TEXT NOT NULL UNIQUE,
                codec TEXT,
                container TEXT,
                bitrate INTEGER NOT NULL DEFAULT 0,
                sample_rate INTEGER NOT NULL DEFAULT 0,
                channels INTEGER NOT NULL DEFAULT 0,
                bits_per_sample INTEGER NOT NULL DEFAULT 0,
                is_lossless INTEGER NOT NULL DEFAULT 0,
                is_variable_bitrate INTEGER NOT NULL DEFAULT 0,
                file_size INTEGER NOT NULL DEFAULT 0,
                last_modified INTEGER NOT NULL DEFAULT 0,
                FOREIGN KEY (song_id)
                    REFERENCES Songs(id)
                    ON DELETE CASCADE
            );

            CREATE TABLE IF NOT EXISTS SongArtists (
                song_id INTEGER NOT NULL,
                artist_id INTEGER NOT NULL,
                role INTEGER NOT NULL DEFAULT 0,
                position INTEGER NOT NULL DEFAULT 0,
                PRIMARY KEY (song_id, artist_id, role),
                FOREIGN KEY (song_id)
                    REFERENCES Songs(id)
                    ON DELETE CASCADE,
                FOREIGN KEY (artist_id)
                    REFERENCES Artists(id)
                    ON DELETE CASCADE
            );

            CREATE TABLE IF NOT EXISTS AlbumArtists (
                album_id INTEGER NOT NULL,
                artist_id INTEGER NOT NULL,
                position INTEGER NOT NULL DEFAULT 0,
                PRIMARY KEY (album_id, artist_id),
                FOREIGN KEY (album_id)
                    REFERENCES Albums(id)
                    ON DELETE CASCADE,
                FOREIGN KEY (artist_id)
                    REFERENCES Artists(id)
                    ON DELETE CASCADE
            );

            CREATE TABLE IF NOT EXISTS SongGenres (
                song_id INTEGER NOT NULL,
                genre_id INTEGER NOT NULL,
                PRIMARY KEY (song_id, genre_id),
                FOREIGN KEY (song_id)
                    REFERENCES Songs(id)
                    ON DELETE CASCADE,
                FOREIGN KEY (genre_id)
                    REFERENCES Genres(id)
                    ON DELETE CASCADE
            );

            CREATE TABLE IF NOT EXISTS Playlists (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL,
                artwork_id INTEGER,
                creation_date INTEGER NOT NULL,
                last_update_date INTEGER NOT NULL,
                FOREIGN KEY (artwork_id)
                    REFERENCES Artwork(id)
                    ON DELETE SET NULL
            );

            CREATE TABLE IF NOT EXISTS PlaylistEntries (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                playlist_id INTEGER NOT NULL,
                song_id INTEGER NOT NULL,
                position INTEGER NOT NULL,
                date_added INTEGER NOT NULL,
                UNIQUE (playlist_id, position),
                FOREIGN KEY (playlist_id)
                    REFERENCES Playlists(id)
                    ON DELETE CASCADE,
                FOREIGN KEY (song_id)
                    REFERENCES Songs(id)
                    ON DELETE CASCADE
            );

            CREATE TABLE IF NOT EXISTS PlaybackStatistics (
                song_id INTEGER PRIMARY KEY,
                play_count INTEGER NOT NULL DEFAULT 0,
                skip_count INTEGER NOT NULL DEFAULT 0,
                last_played INTEGER NOT NULL DEFAULT 0,
                total_play_time INTEGER NOT NULL DEFAULT 0,
                FOREIGN KEY (song_id)
                    REFERENCES Songs(id)
                    ON DELETE CASCADE
            );

            CREATE INDEX IF NOT EXISTS idx_songs_album
                ON Songs(album_id);

            CREATE INDEX IF NOT EXISTS idx_audiofiles_song
                ON AudioFiles(song_id);

            CREATE INDEX IF NOT EXISTS idx_songartists_artist
                ON SongArtists(artist_id);

            CREATE INDEX IF NOT EXISTS idx_albumartists_artist
                ON AlbumArtists(artist_id);

            CREATE INDEX IF NOT EXISTS idx_playlistentries_song
                ON PlaylistEntries(song_id);

        )SQL";

    inline void check(sqlite3* db, int result){

        if(result != SQLITE_OK && result != SQLITE_DONE && result != SQLITE_ROW) throw std::runtime_error(sqlite3_errmsg(db));
        
    }

    class Statement{

        public:

        Statement(sqlite3* db, const char* query)
            :
            db(db){

                check(db, sqlite3_prepare_v2(db, query, -1, &stmt, nullptr));

            }

        ~Statement(){

            if(stmt) sqlite3_finalize(stmt);
        }


        Statement(const Statement&) = delete;
        Statement& operator=(const Statement&) = delete;
        Statement(Statement&& other) noexcept
            : 
            db(other.db), stmt(other.stmt){

                other.stmt = nullptr;
            }
        
        void bind(int index, std::int64_t value){

            check(db, sqlite3_bind_int64(stmt, index, value));
        }

        void bind(int index, std::uint32_t value){

            check(db, sqlite3_bind_int64(stmt, index, value));
        }

        void bind(int index, std::uint16_t value){
            
            check(db, sqlite3_bind_int(stmt, index, value));
        }

        void bind(int index, bool value){

            check(db, sqlite3_bind_int(stmt, index, value ? 1 : 0));
        }

        void bind(int index, std::string_view value){

            check(db, sqlite3_bind_text(stmt, index, value.data(), static_cast<int>(value.size()), SQLITE_TRANSIENT));
        }

        void bindNull(int index){

            check(db, sqlite3_bind_null(stmt, index));
        }

        bool step(){

            const int result = sqlite3_step(stmt);

            if(result == SQLITE_ROW) return true;

            if(result == SQLITE_DONE) return false;

            check(db, result);

            return false;
        }

        void execute(){

            step();
        }

        std::int64_t integer(int column) const{

            return sqlite3_column_int64(stmt, column);
        }

        std::string string(int column) const{

            const auto* value = sqlite3_column_text(stmt, column);

            if(!value) return {};

            return reinterpret_cast<const char*>(value);
        }

        bool isNull(int column) const{

            return sqlite3_column_type(stmt, column) == SQLITE_NULL;
        }

        sqlite3_stmt* get() const{

            return stmt;
        }

        private:

        sqlite3* db{};
        sqlite3_stmt* stmt{};
    };

    inline void execute(sqlite3* db, const char* query){

        char* error = nullptr;

        const int result = sqlite3_exec(db, query, nullptr, nullptr, &error);

        if(result != SQLITE_OK){

            std::string message = error ? error : sqlite3_errmsg(db);

            sqlite3_free(error);

            throw std::runtime_error(message);
        }
    }

    class Transaction{

        public:

        explicit Transaction(sqlite3* db) : db(db){

            execute(db, "BEGIN TRANSACTION;");
        }

        ~Transaction(){

            if(active) sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
            
        }

        void commit(){

            execute(db, "COMMIT;");

            active = false;
        }

        Transaction(const Transaction&) = delete;
        Transaction& operator=(const Transaction&) = delete;

        private:

        sqlite3* db{};
        bool active{true};
    };
}