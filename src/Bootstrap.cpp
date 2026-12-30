#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits.h>
#include <stdexcept>
#include <string>
#include <optional>
#include <string_view>
#include "roseplayer/Core/Bootstrap.hpp"
#include "roseplayer/Database/Database.hpp"

#ifdef _WIN32
    #include <windows.h>
    #include <shlobj.h>
#else
    #include <unistd.h>
#endif

namespace{
    

    std::filesystem::path getExecutablePath(){

#ifdef _WIN32

        wchar_t buffer[MAX_PATH];

        DWORD size = GetModuleFileNameW(nullptr, buffer, MAX_PATH);

        if(size == 0) throw std::runtime_error("Could not determine executable path");

        return std::filesystem::path(buffer, buffer + size);
#else
        char buffer[PATH_MAX];

        ssize_t size = ::readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);

        if(size <= 0) throw std::runtime_error("Could not determine executable path");

        buffer[size] = '\0';

        return std::filesystem::path(buffer);
#endif
    }

    std::filesystem::path getUserStateRoot(){

#ifdef _WIN32

        PWSTR raw = nullptr;

        if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &raw))){

            std::filesystem::path p(raw);

            CoTaskMemFree(raw);

            return p / "Roseplayer";

        }

        throw std::runtime_error("Could not resolve LocalAppData directory");
#else
        const char* xdgData = std::getenv("XDG_DATA_HOME");

        if(xdgData && *xdgData) return std::filesystem::path(xdgData) / "roseplayer";

        const char* home = std::getenv("HOME");

        if(!home || !*home) throw std::runtime_error("HOME environment variable not found");

        return std::filesystem::path(home) / ".local" / "share" / "roseplayer";
#endif

    }

    std::filesystem::path getUserConfigRoot(){

#ifdef _WIN32

        return getUserStateRoot();
#else
        const char* xdgConfig = std::getenv("XDG_CONFIG_HOME");

        if(xdgConfig && *xdgConfig) return std::filesystem::path(xdgConfig) / "roseplayer";
        
        const char* home = std::getenv("HOME");

        if(!home || !*home) throw std::runtime_error("HOME environment variable not found");

        return std::filesystem::path(home) / ".config" / "roseplayer";
#endif

    }

    bool isPortableMode(const std::filesystem::path& exeDir){
        
        const char* envPortable = std::getenv("ROSEPLAYER_PORTABLE");

        if(envPortable && std::string_view(envPortable) == "1") return true;

        return std::filesystem::exists(exeDir / "portable.flag");
    }

    std::filesystem::path getMusicDirectory(){

#ifdef _WIN32

        PWSTR path = nullptr;

        HRESULT result = SHGetKnownFolderPath(FOLDERID_Music, 0, nullptr, &path);

        if (FAILED(result)) throw std::runtime_error("Could not find Music directory");

        std::filesystem::path musicPath(path);

        CoTaskMemFree(path);

        return musicPath;
#else
        const char* homeEnv = std::getenv("HOME");

        if(!homeEnv) throw std::runtime_error("HOME environment variable not found");

        std::filesystem::path home(homeEnv);

        const char* configEnv = std::getenv("XDG_CONFIG_HOME");

        std::filesystem::path configDir = (configEnv && *configEnv) ? std::filesystem::path(configEnv) : home / ".config";

        std::ifstream file(configDir / "user-dirs.dirs");

        std::string line;

        constexpr std::string_view key = "XDG_MUSIC_DIR=";

        while(std::getline(file, line)){

            if(line.rfind(key, 0) != 0) continue;

            std::string value = line.substr(key.size());

            if(value.size() >= 2 && value.front() == '"' && value.back() == '"') value = value.substr(1, value.size() - 2);
            
            if(value.rfind("$HOME", 0) == 0){

                value.replace(0, 5, home.string());

            }else if (value.rfind("${HOME}", 0) == 0){

                value.replace(0, 7, home.string());
            }

            return std::filesystem::path(value);
        }

        return home / "Music";
#endif
    }

}

namespace Rose{

    std::optional<BootstrapData> bootstrap(){

        try{

            BootstrapData data{};

            const std::filesystem::path executable = getExecutablePath();

            const std::filesystem::path exeDir = executable.parent_path();

            const bool portable = isPortableMode(exeDir);

            const std::filesystem::path configDir = portable ? exeDir : getUserConfigRoot();

            const std::filesystem::path stateDir  = portable ? exeDir : getUserStateRoot();

            std::filesystem::create_directories(configDir);

            const std::filesystem::path config = configDir / "config.json";

            if(!std::filesystem::exists(config)){

                std::ofstream file(config);

                if(!file) throw std::runtime_error("Could not create config.json");

                file << "{}\n";
            }

            const std::filesystem::path userLib = stateDir / "userLib";

            std::filesystem::create_directories(userLib);

            const std::filesystem::path database = userLib / "library.sql";

            const std::filesystem::path includePaths = userLib / "include.txt";

            if(!std::filesystem::exists(database)){
                
                Rose::Database db{database};

                db.initFile();
            }

            if(!std::filesystem::exists(includePaths)){

                std::ofstream file{includePaths};

                if (!file) throw std::runtime_error("Could not create include.txt");

                file << getMusicDirectory().string() << '\n';
            }

            data.configDir = configDir;
            data.stateDir = stateDir;

            return data;

        }catch(const std::exception& e){

            std::cerr << "Bootstrap error: " << e.what() << "\n";

            return std::nullopt;
        }
    }

}