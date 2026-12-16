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

    void initFile();
    
    std::optional<Song> getSongData(SongID song) const;
    std::optional<Playlist> getPlaylistData(PlaylistID playlist) const;
    std::optional<Album> getAlbum(AlbumID album) const;
    std::optional<Artwork> getArtwork(ArtworkID artwork) const;

    std::vector<Song> getSongsByAlbum(AlbumID album) const;
    std::vector<Song> getSongsByArtist(ArtistID artist) const;
    std::vector<Album> getAlbumsByArtist(ArtistID artist) const;
    std::vector<PlaylistEntry> getPlaylistEntries(PlaylistID playlist) const;

    std::vector<Song> getAllSongs() const;
    std::vector<Playlist> getAllPlaylists() const;
    std::vector<Album> getAllAlbums() const;
    std::vector<Artwork> getAllArtwork() const;
    
    std::optional<std::uint64_t> findIDByName(std::string_view name, const char * selectQuery) const;
    ArtistID getOrCreateArtist(std::string_view name);
    GenreID getOrCreateGenre(std::string_view name);
    AlbumID getOrCreateAlbum(std::string_view title);

    std::optional<SongID> getSongID(std::string_view name) const;
    std::optional<PlaylistID> getPlaylistID(std::string_view name) const;

    private:

    struct Impl;

    std::unique_ptr<Impl> impl;
    
    };

}