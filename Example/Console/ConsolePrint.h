#pragma once
#include <string>
#include <vector>
#include <mutex>
#include "ImGui/imgui.h"

struct ConsoleLine
{
    std::string text;
    ImVec4 color;
    std::string timestamp;
    int level; // 0=info,1=success,2=warn,3=error
};


extern std::vector<ConsoleLine> g_ConsoleLines;
extern std::mutex g_ConsoleMutex;

void ConsolePrint(const std::string& msg, ImVec4 color = ImVec4(1, 1, 1, 1), int level = 0);

inline void ConsoleInfo(const std::string& msg)
{
    ConsolePrint(msg, ImVec4(1, 1, 1, 1), 0);
}

inline void ConsoleSuccess(const std::string& msg)
{
    ConsolePrint(msg, ImVec4(0.2f, 1.0f, 0.2f, 1.0f), 1);
}

inline void ConsoleWarn(const std::string& msg)
{
    ConsolePrint(msg, ImVec4(1.0f, 1.0f, 0.2f, 1.0f), 2);
}

inline void ConsoleError(const std::string& msg)
{
    ConsolePrint(msg, ImVec4(1.0f, 0.2f, 0.2f, 1.0f), 3);
}

inline void LiveReadError(const std::string& msg)
{
    ConsolePrint(msg, ImVec4(1.0f, 0.2f, 0.2f, 1.0f), 4);
}

inline void LiveLagSpike(const std::string& msg)
{
    ConsolePrint(msg, ImVec4(1.0f, 1.0f, 0.2f, 1.0f), 5);
}
