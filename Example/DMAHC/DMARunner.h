#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <DMALibrary/Memory/Memory.h>
static std::string processNameInput;
static std::string selectedProcessName;
static int selectedPID = 0;
static uint32_t s_attachedPid = 0;
//bool CShowDMAReadErrors;
//bool CShowDMALagSpikes;

struct SharedData
{
    int number;
    float decimalValue;
    char text[32];
};


extern Memory mem;
uintptr_t FindSharedDataVA(std::string pname);
void StartDMA(std::string stL);
void InitDMALibs();