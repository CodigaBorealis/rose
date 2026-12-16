#include <exception>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <iostream>
#include "roseplayer/Database/Database.hpp"
#ifdef _WIN32
    #include <windows.h>
    #include <shlobj.h>
#else
    #include <unistd.h>
    #include <limits.h>
#endif
#include <cstdlib>

namespace{

    std::filesystem::path getExecutablePath(){

        #ifdef _WIN32
            char buffer[MAX_PATH];

            DWORD size = GetModuleFileNameA(nullptr, buffer, MAX_PATH);

            return std::filesystem::path(std::string(buffer, size));
        #else
            char buffer[PATH_MAX];

            ssize_t size = readlink("/proc/self/exe", buffer, sizeof(buffer));

            if(size == -1) throw std::runtime_error("Could not determine executable path");

            return std::filesystem::path(std::string(buffer, size));
        #endif

    }

    std::filesystem::path getMusicDirectory(){

        #ifdef _WIN32

            PWSTR path = nullptr;

            HRESULT result = SHGetKnownFolderPath(FOLDERID_Music, 0,nullptr, &path);

            if(FAILED(result)) throw std::runtime_error("Could not find Music directory");

            std::filesystem::path musicPath(path);

            CoTaskMemFree(path);

            return musicPath;

        #else

            const char* homeEnv = std::getenv("HOME");

            if(!homeEnv) throw std::runtime_error("HOME environment variable not found");

            std::filesystem::path home(homeEnv);

            const char* configEnv = std::getenv("XDG_CONFIG_HOME");

            std::filesystem::path configDir = configEnv ? std::filesystem::path(configEnv) : home / ".config";

            std::filesystem::path configFile = configDir / "user-dirs.dirs";

            std::ifstream file(configFile);

            std::string line;

            while(std::getline(file, line)){

                constexpr const char* key = "XDG_MUSIC_DIR=";

                if(line.rfind(key, 0) != 0) continue;

                std::string value = line.substr(std::string(key).length());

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

    bool bootstrap(){

        try{

            std::filesystem::path executable = getExecutablePath();
            std::filesystem::path directory = executable.parent_path();
            
            if(directory.filename() != "roseplayer"){

                std::filesystem::path destination = directory / "roseplayer";

                std::filesystem::create_directories(destination);

                try{

                    std::filesystem::rename(executable, destination / executable.filename());

                }catch(std::exception& e){

                    std::cout << "Bootstrap failed: put roseplayer inside a folder called 'roseplayer' to fix it manually\n";

                }

                return false;
            }

            std::filesystem::path config = directory / "config.json";

           if(!std::filesystem::exists(config)){

                std::ofstream file(config);

                if(!file) throw std::runtime_error("Could not create config.json");

                file << "{}\n";
            }

            std::filesystem::path userLib = directory / "userLib";
            
            std::filesystem::create_directories(userLib);

            std::filesystem::path database = userLib / "library.sql";

            std::filesystem::path includePaths = userLib / "include.txt";

            if(!std::filesystem::exists(database)){
                
                try{

                Rose::Database db{database};

                    db.initFile();

                }catch(std::exception& e){

                    std::cerr << "Bootstrap failed: Could not initialize database\n";
                }
            }

            if(!std::filesystem::exists(includePaths)){

                std::ofstream file{includePaths};

                if(!file) throw std::runtime_error("Could not create include.txt");

                file << getMusicDirectory().string() << '\n';
            }

            return true;

        }catch(const std::exception& e){

            std::cerr << "Bootstrap error: " << e.what() << "\n";

            
            return false;
        }
    }
}