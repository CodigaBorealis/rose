#pragma once
#include <filesystem>
namespace Rose{

    struct BootstrapData{

        std::filesystem::path configDir{};
        std::filesystem::path stateDir{};

        std::filesystem::path configFile()const {return configDir / "config.json";}
        std::filesystem::path userLibDir()const {return stateDir / "userLib";}
        std::filesystem::path databaseFile()const {return userLibDir() / "library.sql";}
        std::filesystem::path includePathsFile()const {return userLibDir() / "include.txt";}
    };

    std::optional<BootstrapData> bootstrap();
}