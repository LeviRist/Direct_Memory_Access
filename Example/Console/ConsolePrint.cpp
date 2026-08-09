#include "ConsolePrint.h"
#include <chrono>
#include <iomanip>
#include <sstream>

std::vector<ConsoleLine> g_ConsoleLines;
std::mutex g_ConsoleMutex;

static std::string GetTimestamp()
{
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    std::tm tm;
    localtime_s(&tm, &t);

    std::stringstream ss;
    ss << "[" << std::put_time(&tm, "%H:%M:%S") << "]";
    return ss.str();
}

void ConsolePrint(const std::string& msg, ImVec4 color, int level)
{
    std::lock_guard<std::mutex> lock(g_ConsoleMutex);
    g_ConsoleLines.push_back({ msg, color, GetTimestamp(), level });
}
