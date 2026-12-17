#include "roseplayer/Utils/StringUtils.hpp"
#include <cctype>
#include <cstdint>
#include <format>
#include <algorithm>

namespace Rose::Utils{

    std::string formatTime(double totalSeconds){

        const auto total = static_cast<std::int64_t>(totalSeconds);

        const auto hours   = total / 3600;
        const auto minutes = (total % 3600) / 60;
        const auto seconds = total % 60;

        if(hours > 0) return std::format("{:02}:{:02}:{:02}", hours, minutes, seconds);

        return std::format("{:02}:{:02}", minutes, seconds);
    }

    std::string toLower(std::string_view view){

       std::string out{};

        out.reserve(view.size());

        for(unsigned char c : view){

            out.push_back(static_cast<char>(std::tolower(c)));
        }

        return out;

    }

    std::string toUpper(std::string_view view){

       std::string out{};

        out.reserve(view.size());

        for(unsigned char c : view){

            out.push_back(static_cast<char>(std::toupper(c)));
        }

        return out;

    }

    std::string trim(std::string_view view){

        while (!view.empty() && std::isspace(static_cast<unsigned char>(view.front()))){

            view.remove_prefix(1);
        }

        while (!view.empty() && std::isspace(static_cast<unsigned char>(view.back()))){

            view.remove_suffix(1);
        }

        return std::string{view};

    }

    std::string lTrim(std::string_view view){

        while(!view.empty() && std::isspace(static_cast<unsigned char>(view.front()))){

            view.remove_prefix(1);
        }

        return std::string{view};
    }

    std::string rTrim(std::string_view view){

        while(!view.empty() && std::isspace(static_cast<unsigned char>(view.back()))){

            view.remove_prefix(1);
        }

        return std::string{view};

    }

    std::string reverse(std::string_view view){

        std::string result{};
        
        std::reverse(result.begin(), result.end());

        return result;
    }
}