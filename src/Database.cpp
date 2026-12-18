#include "roseplayer/Database/Database.hpp"
#include "roseplayer/Database/SqliteHelpers.hpp"
#include "roseplayer/Core/Types.hpp"
#include "roseplayer/Metadata/MetadataReader.hpp"
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <sqlite3.h>
#include <stdexcept>
#include <vector>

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

                    std::string errorMessage = "Error opening database: " + std::string{sqlite3_errmsg(connection)} + " FILE: " + file.c_str();

                    if(connection) sqlite3_close(connection);

                    throw std::runtime_error(errorMessage);
                }

                db.reset(connection);

                initFile();

            }
        
        SQLitePtr db{nullptr, &sqlite3_close};
        std::filesystem::path file{};

        void initFile();
    };

    namespace{

        std::int64_t nowTimestamp(){

            return duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        }

        std::uint64_t lastInsertID(sqlite3* db){

            return static_cast<std::uint64_t>(sqlite3_last_insert_rowid(db));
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

    SongID Database::addSong(const std::filesystem::path& filepath){

    std::error_code ec{};

    const auto normalized = std::filesystem::weakly_canonical(filepath, ec);

    const std::filesystem::path targetPath = ec ? filepath : normalized;

    if(!std::filesystem::exists(targetPath)) throw std::runtime_error("Audio file does not exist: " + targetPath.string());
    

    const std::string normalizedStr = targetPath.string();

    {
        SQL::Statement check(impl->db.get(), "SELECT song_id FROM AudioFiles WHERE path = ? LIMIT 1;");

        check.bind(1, normalizedStr);

        if(check.step()) return SongID{static_cast<std::uint64_t>(check.integer(0))};
        
    }

    const auto meta = Metadata::getMetadata(targetPath);

    SQL::Transaction transaction(impl->db.get());

    const auto now = nowTimestamp();

    std::optional<AlbumID> albumRowID{};

    if(meta && !meta->album.empty()) albumRowID = getOrCreateAlbum(meta->album);
    

    SongID id{};

    {
        SQL::Statement statement{impl->db.get(), SQL::Queries::INSERT_ONE_SONG_FULL};

        const std::string title = (meta && !meta->title.empty()) ? meta->title : targetPath.stem().string();

        const auto durationMs = meta ? meta->duration.count() : 0;

        const auto trackNum = meta ? static_cast<std::int64_t>(meta->trackNumber) : 0;

        statement.bind(1, title);
        
        albumRowID ? statement.bind(2, static_cast<std::int64_t>(albumRowID->id)) : statement.bindNull(2);

        statement.bind(3, static_cast<std::int64_t>(durationMs));
        statement.bind(4, trackNum);
        statement.bind(5, now);
        statement.execute();

        id.id = lastInsertID(impl->db.get());
    }

    {
        SQL::Statement statement(impl->db.get(), SQL::Queries::INSERT_ONE_AUDIO_FILE);

        std::error_code sizeEc{};

        const auto fileSize = std::filesystem::file_size(targetPath, sizeEc);

        statement.bind(1, static_cast<std::int64_t>(id.id));

        statement.bind(2, normalizedStr);

        statement.bind(3, static_cast<std::int64_t>(sizeEc ? 0 : fileSize));
        
        statement.execute();
    }

    if(meta && !meta->artist.empty()){

        const auto artistId = getOrCreateArtist(meta->artist);
        SQL::Statement linkArtist(impl->db.get(), SQL::Queries::INSERT_ONE_SONG_ARTIST);

        linkArtist.bind(1, static_cast<std::int64_t>(id.id));
        linkArtist.bind(2, static_cast<std::int64_t>(artistId.id));
        linkArtist.bind(3, static_cast<std::uint32_t>(0));
        linkArtist.bind(4, static_cast<std::uint32_t>(0));
        linkArtist.execute();
    }

    if (meta && !meta->genre.empty()){

        const auto genreId = getOrCreateGenre(meta->genre);

        SQL::Statement linkGenre(impl->db.get(), SQL::Queries::INSERT_ONE_SONG_GENRE);

        linkGenre.bind(1, static_cast<std::int64_t>(id.id));

        linkGenre.bind(2, static_cast<std::int64_t>(genreId.id));

        linkGenre.execute();
    }

    {
        SQL::Statement statement(impl->db.get(), SQL::Queries::INSERT_ONE_PLAYBACK_STATS);

        statement.bind(1, static_cast<std::int64_t>(id.id));

        statement.execute();
    }

    transaction.commit();

    return id;
}

    std::optional<std::uint64_t> Database::findIDByName(std::string_view name, const char* selectQuery) const{

        SQL::Statement stmt{impl->db.get(), selectQuery};

        stmt.bind(1, name);

        if(stmt.step()) return static_cast<std::uint64_t>(stmt.integer(0));
        
        return std::nullopt;
    }

    bool Database::removeSong(SongID id){

        SQL::Statement statement(impl->db.get(), SQL::Queries::DELETE_ONE_SONG);

        statement.bind(1, static_cast<std::int64_t>(id.id));
        statement.execute();

        return sqlite3_changes(impl->db.get()) > 0;
    }

    bool Database::updateSong(const Song& song){

        SQL::Transaction transaction(impl->db.get());

        {
            SQL::Statement statement(impl->db.get(), SQL::Queries::UPDATE_ONE_SONG);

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
        SQL::Statement remove(impl->db.get(), SQL::Queries::DELETE_SONG_ARTISTS_BY_SONG);

        remove.bind(1, static_cast<std::int64_t>(song.id.id));
        remove.execute();

        for(const auto& credit : song.artists){

                SQL::Statement insert(impl->db.get(), SQL::Queries::INSERT_ONE_SONG_ARTIST);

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

        SQL::Statement statement(impl->db.get(), SQL::Queries::DELETE_ONE_PLAYLIST);

            const auto now = nowTimestamp();

            statement.bind(1, name);
            statement.bind(2, now);
            statement.bind(3, now);

            statement.execute();

            return {lastInsertID(impl->db.get())};
    }

    bool Database::removePlaylist(PlaylistID id){

        SQL::Statement statement(impl->db.get(), SQL::Queries::DELETE_ONE_PLAYLIST);

        statement.bind(1, static_cast<std::int64_t>(id.id));
        statement.execute();

        return sqlite3_changes(impl->db.get()) > 0;
        
    }

    bool Database::updatePlaylist(const Playlist& playlist){

        SQL::Statement statement(impl->db.get(), SQL::Queries::UPDATE_ONE_PLAYLIST);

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
            SQL::Statement statement(impl->db.get(), SQL::Queries::UPDATE_PLAYLIST_ENTRIES_SHIFT_INSERT_NEGATE);

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.bind(2, static_cast<std::int64_t>(position));
            statement.execute();
        }

        {
            SQL::Statement statement(impl->db.get(), SQL::Queries::UPDATE_PLAYLIST_ENTRIES_NEGATED_TO_POSITIVE);

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.execute();
        }

        {
            SQL::Statement statement(impl->db.get(), SQL::Queries::INSERT_ONE_PLAYLIST_ENTRY);

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.bind(2, static_cast<std::int64_t>(song.id));
            statement.bind(3, static_cast<std::int64_t>(position));
            statement.bind(4, nowTimestamp());

            statement.execute();
        }

        {
            SQL::Statement statement(impl->db.get(), SQL::Queries::UPDATE_PLAYLIST_LAST_UPDATED);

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
            SQL::Statement statement(impl->db.get(), SQL::Queries::SELECT_PLAYLIST_ENTRY_POSITION);

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.bind(2, static_cast<std::int64_t>(song.id));

            if(!statement.step()) return false;

            removedPosition = statement.integer(0);
        }

        {
            SQL::Statement statement(impl->db.get(), SQL::Queries::DELETE_ONE_PLAYLIST_ENTRY_AT_POS);

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.bind(2, static_cast<std::int64_t>(song.id));
            statement.bind(3, removedPosition);
            statement.execute();
        }

        {
            SQL::Statement statement(impl->db.get(), SQL::Queries::UPDATE_PLAYLIST_ENTRIES_SHIFT_REMOVE_NEGATE);

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.bind(2, removedPosition);
            statement.execute();
        }

        {
            SQL::Statement statement(impl->db.get(), SQL::Queries::UPDATE_PLAYLIST_ENTRIES_NEGATED_TO_SHIFTED);

            statement.bind(1, static_cast<std::int64_t>(playlist.id));
            statement.execute();
        }

        {
            SQL::Statement statement(impl->db.get(), SQL::Queries::UPDATE_PLAYLIST_LAST_UPDATED);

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
            SQL::Statement statement(impl->db.get(),SQL::Queries::INSERT_ONE_ALBUM_FULL);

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

            SQL::Statement statement(impl->db.get(), SQL::Queries::INSERT_ONE_ALBUM_ARTIST);

            statement.bind(1, static_cast<std::int64_t>(id.id));
            statement.bind(2, static_cast<std::int64_t>(artist.id));
            statement.bind(3, static_cast<std::uint32_t>(&artist - album.artists.data()));

            statement.execute();
        }

        transaction.commit();

        return id;
        
    }

    bool Database::removeAlbum(AlbumID id){

        SQL::Statement statement(impl->db.get(), SQL::Queries::DELETE_ONE_ALBUM);

        statement.bind(1, static_cast<std::int64_t>(id.id));
        statement.execute();

        return sqlite3_changes(impl->db.get()) > 0;
        
    }

    bool Database::updateAlbum(const Album& album){

        SQL::Transaction transaction(impl->db.get());

        {
            SQL::Statement statement(impl->db.get(), SQL::Queries::UPDATE_ONE_ALBUM);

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
            SQL::Statement remove(impl->db.get(), SQL::Queries::DELETE_ALBUM_ARTISTS_BY_ALBUM);

            remove.bind(1, static_cast<std::int64_t>(album.id.id));
            remove.execute();
        }

            for(std::size_t x = 0; x < album.artists.size(); ++x){

                SQL::Statement insert(impl->db.get(), SQL::Queries::INSERT_ONE_ALBUM_ARTIST);

                insert.bind(1, static_cast<std::int64_t>(album.id.id));
                insert.bind(2, static_cast<std::int64_t>(album.artists[x].id));
                insert.bind(3, static_cast<std::uint32_t>(x));

                insert.execute();
            }

            transaction.commit();

            return true;
    }

    std::optional<Song> Database::getSongData(SongID id) const{

        Song song{};

        {
            SQL::Statement statement(impl->db.get(), SQL::Queries::SELECT_ONE_SONG_WITH_AUDIO);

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
            SQL::Statement statement(impl->db.get(), SQL::Queries::SELECT_SONG_ARTISTS_BY_SONG);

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
            
            SQL::Statement statement(impl->db.get(), SQL::Queries::SELECT_SONG_GENRES_BY_SONG);

            statement.bind(1, static_cast<std::int64_t>(id.id));

            while(statement.step()){

                GenreID genre{};

                genre.id = static_cast<std::uint64_t>(statement.integer(0));

                song.genres.push_back(genre);
            } 
        }

        return song;
    }

    std::optional<Playlist> Database::getPlaylistData(PlaylistID playlist) const{

        SQL::Statement statement{impl->db.get(), SQL::Queries::GET_PLAYLIST_DATA};

        statement.bind(1, static_cast<std::int64_t>(playlist.id));

        if(!statement.step()) return std::nullopt;
        
        Playlist data{};

        data.id = PlaylistID{static_cast<std::uint64_t>(statement.integer(0))};

        data.name = statement.string(1);

        data.artwork = statement.isNull(2) ? std::nullopt : std::optional<ArtworkID>{ArtworkID{static_cast<std::uint64_t>(statement.integer(2))}};

        //data.creationDate = std::chrono::seconds{statement.integer(3)};
        //data.lastUpdateDate = statement.integer(4);

    return data;

    }

    std::vector<PlaylistEntry> Database::getPlaylistEntries(PlaylistID playlist) const{

        std::vector<PlaylistEntry> entries{};

        SQL::Statement statement(impl->db.get(), SQL::Queries::SELECT_PLAYLIST_ENTRIES_BY_PLAYLIST);

        statement.bind(1, static_cast<std::int64_t>(playlist.id));

        while(statement.step()){

            PlaylistEntry entry{};

            entry.song = SongID{static_cast<std::uint64_t>(statement.integer(0))};

            entry.position = static_cast<std::size_t>(statement.integer(1));

            entry.dateAdded = std::chrono::sys_seconds{std::chrono::seconds{statement.integer(2)}};

            entries.push_back(std::move(entry));
        }

        return entries;
                
    }

    std::vector<Song> Database::getAllSongs() const{

        std::vector<SongID> ids{};

        {
            SQL::Statement statement(impl->db.get(), SQL::Queries::SELECT_ALL_SONG_IDS);

            while (statement.step()){

                ids.push_back(SongID{static_cast<std::uint64_t>(statement.integer(0))});
            }
        }

        std::vector<Song> songs{};

        songs.reserve(ids.size());

        std::size_t actualSize{0};

        for(const auto& id : ids){

            if(auto song = getSongData(id)){
                
                if(!std::filesystem::exists(song->audioFiles[0].path)) continue;

                actualSize ++;

                songs.push_back(std::move(*song));
            }
                
        }

        songs.resize(actualSize);

        return songs;        
    }

    std::vector<Playlist> Database::getAllPlaylists() const{

        std::vector<PlaylistID> ids{};

        {
            SQL::Statement statement(impl->db.get(), SQL::Queries::SELECT_ALL_PLAYLIST_IDS);

            while (statement.step()){

                ids.push_back(PlaylistID{static_cast<std::uint64_t>(statement.integer(0))});
            }
        }

        std::vector<Playlist> playlists{};

        playlists.reserve(ids.size());

        for(const auto& id : ids){

            if(auto playlist = getPlaylistData(id)) playlists.push_back(std::move(*playlist));       
        }

        return playlists;        

    }

    ArtistID Database::getOrCreateArtist(std::string_view name){

        if(auto existing = findIDByName(name, SQL::Queries::GET_ARTIST_ID_IF_IT_EXISTS)) return {*existing};

        SQL::Statement insert{impl->db.get(), SQL::Queries::INSERT_ONE_ARTIST};

        insert.bind(1, name);
        insert.execute();

        return {lastInsertID(impl->db.get())};
    }

    GenreID Database::getOrCreateGenre(std::string_view name){

        if(auto existing = findIDByName(name, SQL::Queries::GET_GENRE_ID_IF_IT_EXISTS)) return {*existing};

        SQL::Statement insert{impl->db.get(), SQL::Queries::INSERT_ONE_GENRE};

        insert.bind(1, name);
        insert.execute();

        return {lastInsertID(impl->db.get())};
    }

    AlbumID Database::getOrCreateAlbum(std::string_view title){

        if(auto existing = findIDByName(title, SQL::Queries::GET_ALBUM_ID_IF_IT_EXISTS)) return {*existing};

        SQL::Statement insert{impl->db.get(), SQL::Queries::INSERT_ONE_ALBUM};

        insert.bind(1, title);
        insert.execute();

        return {lastInsertID(impl->db.get())};
    }

    std::optional<SongID> Database::getSongID(std::string_view name) const{

        if(auto existing = findIDByName(name, SQL::Queries::GET_SONG_ID_IF_IT_EXISTS)) return SongID{*existing};

        return std::nullopt;
    }

    std::optional<PlaylistID> Database::getPlaylistID(std::string_view name) const{

        if(auto existing = findIDByName(name, SQL::Queries::GET_PLAYLIST_ID_IF_IT_EXISTS)) return PlaylistID{*existing};

        return std::nullopt;

    }

    void Database::Impl::initFile(){
        
        if(!db) throw std::runtime_error("Could not initialize music database");

        SQL::execute(db.get(), SQL::Queries::INIT_DB);
    }

    void Database::initFile(){

        impl->initFile();
    }
}