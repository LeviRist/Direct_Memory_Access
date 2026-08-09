#include <string>
#pragma once
static std::string Trim(const std::string& s)
{
    size_t start = s.find_first_not_of(" \t\n\r");
    size_t end = s.find_last_not_of(" \t\n\r");

    if (start == std::string::npos)
        return "";

    return s.substr(start, end - start + 1);
}