#pragma once
#include <string>
#include <string_view>
namespace Rose::Utils{

    std::string formatTime(double totalSeconds);
    std::string toLower(std::string_view view);
    std::string toUpper(std::string_view view);
    std::string trim(std::string_view view);
    std::string lTrim(std::string_view view);
    std::string rTrim(std::string_view view);
    std::string reverse(std::string_view view);
}