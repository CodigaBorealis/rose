#pragma once
#include <compare>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <filesystem>
namespace Rose{

    struct Song;
    struct Playlist;
    struct Album;
    struct Artwork;

    struct SongID;
    struct PlaylistID;
    struct AlbumID;
    struct ArtworkID;
    struct ArtistID;
    struct GenreID;

    struct ArtistCredit;
    struct PlaylistEntry;

    class Database{
        
    public:

    explicit Database(std::filesystem::path sqlFile);
    
    ~Database();

    Database(Database&&) noexcept;
    Database& operator=(Database&&) noexcept;
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    SongID addSong(const std::filesystem::path& filepath);
    bool removeSong(SongID id);
    bool updateSong(const Song& song);

    PlaylistID createPlaylist(std::string_view name);
    bool removePlaylist(PlaylistID id);
    bool updatePlaylist(const Playlist& playlist);
    
    bool addSongToPlaylist(SongID song, PlaylistID playlist, std::size_t position);
    bool moveSongInPlaylist(SongID song, PlaylistID playlist, std::size_t newPosition);
    bool removeSongFromPlaylist(SongID song, PlaylistID playlist);
    
    AlbumID addAlbum(const Album& album);
    bool removeAlbum(AlbumID id);
    bool updateAlbum(const Album& album);

    
    
    std::optional<Song> getSongData(SongID song);
    std::optional<Playlist> getPlaylistData(PlaylistID playlist);
    std::optional<Album> getAlbum(AlbumID album);
    std::optional<Artwork> getArtwork(ArtworkID artwork);

    std::vector<Song> getSongsByAlbum(AlbumID album);
    std::vector<Song> getSongsByArtist(ArtistID artist);
    std::vector<Album> getAlbumsByArtist(ArtistID artist);
    std::vector<PlaylistEntry> getPlaylistEntries(PlaylistID playlist);

    std::vector<Song> getAllSongs();
    std::vector<Playlist> getAllPlaylists();
    std::vector<Album> getAllAlbums();
    std::vector<Artwork> getAllArtwork();
    
    std::optional<std::uint64_t> findIDByName(std::string_view name, const char * selectQuery);
    ArtistID getOrCreateArtist(std::string_view name);
    GenreID getOrCreateGenre(std::string_view name);
    AlbumID getOrCreateAlbum(std::string_view title);

    private:

    struct Impl;

    std::unique_ptr<Impl> impl;
    
    };

}