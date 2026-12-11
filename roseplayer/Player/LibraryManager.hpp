#pragma once
#include "roseplayer/Metadata/MetadataReader.hpp"
#include <filesystem>
namespace Rose{

    struct SongID;
    class Database;
    class LibraryManager{

        public:

        constexpr LibraryManager(Database& database)
            :
            database(database)
            {}

        SongID importSong(const std::filesystem::path& path);
        bool rescanSong(SongID id);
        bool removeSong(SongID id);

        private:

        Database& database;
        MetadataReader metaDataReader;
    };
}