#include "DMAHC/DMARunner.h"
#include <algorithm>
#include <cstring>
#include "../DMALibrary/libs/vmmdll.h"
#include "../Console/ConsolePrint.h"
#include <DMALibrary/Memory/Memory.h>
#include <thread>
#include <tlhelp32.h>

static uint64_t dmaTotalReads = 0;
static uint64_t dmaFailedReads = 0;
static uint64_t dmaCR3Failures = 0;
static uint64_t dmaSharedDataFailures = 0;
static uint64_t dmaLatencySpikes = 0;

static float lastLatencyUS = 0.f;
static float avgLatencyUS = 0.f;
static float latencyHistory[100] = { 0 };
static int latencyIndex = 0;


std::vector<uintptr_t> DMA_ScanForPointer(uintptr_t targetValue, uintptr_t start, uintptr_t end)
{
    std::vector<uintptr_t> results;

    for (uintptr_t addr = start; addr < end; addr += sizeof(uintptr_t))
    {
        uintptr_t value = 0;
        if (!mem.Read(addr, &value, sizeof(value)))
            continue;

        if (value == targetValue)
            results.push_back(addr);
    }

    return results;
}

uintptr_t DMA_ScanSignature(const char* pattern)
{
    uintptr_t start = mem.GetBaseAddress();
    uintptr_t end = start + mem.GetBaseSize();
    return mem.FindSignature(pattern, start, end);
}

std::vector<uintptr_t> DMA_ScanForMatrix(uintptr_t start, uintptr_t end)
{
    std::vector<uintptr_t> results;

    float buffer[16];

    for (uintptr_t addr = start; addr < end; addr += sizeof(float))
    {
        if (!mem.Read(addr, buffer, sizeof(buffer)))
            continue;

        // Basic heuristic: matrices often have non-zero diagonal
        if (buffer[0] != 0 && buffer[5] != 0 && buffer[10] != 0)
            results.push_back(addr);
    }

    return results;
}

std::vector<uintptr_t> DMA_ScanForStruct(size_t structSize, uintptr_t start, uintptr_t end)
{
    std::vector<uintptr_t> results;
    std::vector<unsigned char> buffer(structSize);

    for (uintptr_t addr = start; addr < end; addr += structSize)
    {
        if (!mem.Read(addr, buffer.data(), structSize))
            continue;

        // Heuristic: check if struct contains floats
        float* f = (float*)buffer.data();
        if (f[0] > -10000 && f[0] < 10000)
            results.push_back(addr);
    }

    return results;
}



uintptr_t FindSharedDataVA(std::string pname)
{
    SharedData sd{};
    uintptr_t base = mem.GetBaseDaddy(pname);

    if (!base)
    {
        ConsoleError("[DMA] Failed to get module base.");
        return 0;
    }

    const size_t scanSize = 100 * 1024 * 1024;   // 100 MB
    const size_t blockSize = 4096;               // 4 KB
    uint8_t buffer[blockSize];

    uintptr_t startAddr = base;
    uintptr_t endAddr = base + scanSize;

    for (uintptr_t addr = startAddr; addr < endAddr; addr += blockSize)
    {
        auto t0 = std::chrono::high_resolution_clock::now();
        bool ok = mem.Read(addr, buffer, blockSize);
        auto t1 = std::chrono::high_resolution_clock::now();

        dmaTotalReads++;

        if (!ok)
        {
            dmaFailedReads++;
            LiveReadError("DMA read failed at block 0x" + std::to_string(addr));
            continue;
        }

        lastLatencyUS = std::chrono::duration<float, std::micro>(t1 - t0).count();
        latencyHistory[latencyIndex] = lastLatencyUS;
        latencyIndex = (latencyIndex + 1) % 100;

        if (lastLatencyUS > 500.0f)
        {
            double latency_ms = lastLatencyUS / 1000.0;
            dmaLatencySpikes++;
            LiveLagSpike("Latency spike detected (" + std::to_string(latency_ms) + " ms)");
        }

        // ⭐ Scan inside the block for your SharedData signature
        for (size_t i = 0; i < blockSize - sizeof(SharedData); i++)
        {
            SharedData* sdPtr = reinterpret_cast<SharedData*>(buffer + i);

            if (sdPtr->number == 42 &&
                sdPtr->decimalValue == 3.14f &&
                strcmp(sdPtr->text, "Hello DMA!") == 0)
            {
                return addr + i;
            }
        }
    }

    return 0;
}


void InitDMALibs()
{
    std::thread([name = selectedProcessName]()
        {
            ConsoleInfo("[DMA] Loading libraries...");
            if (!mem.InitializeLibraries())
            {
                ConsoleError("[DMA] Failed to load DMA libraries.");
                Sleep(1000);
                return;
            }
            ConsoleSuccess("[DMA] Libraries loaded.");
            if (!mem.Init(name, true, true))
            {
                return;
            }

        }).detach();
}

void StartDMA(std::string stL)
{
    std::thread([name = stL]()
        {
            ConsoleInfo("[DMA] Loading libraries...");
            if (!mem.InitializeLibraries())
            {
                ConsoleError("[DMA] Failed to load DMA libraries.");
                Sleep(1000);
                return;
            }

            ConsoleSuccess("[DMA] Libraries loaded.");
            
            ConsoleInfo("[DMA] Initializing DMA... [" + name + "]");
            if (!mem.Init(name, true, true))
            {
                ConsoleError("[DMA] Init failed.");
                Sleep(1000);
                return;
            }

            ConsoleSuccess("[DMA] DMA initialized successfully.");
            /*
            ConsoleInfo("[DMA] Initializing keyboard...");
            if (!mem.GetKeyboard()->InitKeyboard())
            {
                ConsoleError("[DMA] Keyboard init failed.");
                Sleep(1000);
                return;
            }

            ConsoleSuccess("[DMA] Keyboard initialized.");

            ConsoleInfo("[DMA] Press A to continue...");
            while (!mem.GetKeyboard()->IsKeyDown(0x41))
                Sleep(50);
            */
            ConsoleInfo("[DMA] Fixing CR3...");
            if (!mem.FixCr3())
            {
                dmaCR3Failures++;
                ConsoleError("CR3 fix failed — possible anti-cheat interference.");
                ConsoleWarn("[DMA] CR3 fix failed.");
            }
            else
            {
                ConsoleSuccess("[DMA] CR3 fixed.");
            }


            ConsoleInfo("[DMA] Finding SharedData Inside [" + name + "]");
            
            uintptr_t structVA = FindSharedDataVA(name);

            if (!structVA)
            {
                dmaSharedDataFailures++;
                ConsoleError("[DMA] Could not find SharedData.");

                // --- Diagnostic: Module base check ---
                uintptr_t base = mem.GetBaseDaddy(name);
                if (!base)
                {
                    ConsoleError("[DMA] Reason: Module base is NULL.");
                    ConsoleError("[DMA] mem.GetBaseDaddy("+ name +") returned 0.");
                    Sleep(1000);
                    return;
                }

                // --- Diagnostic: Scan range check ---
                const size_t scanSize = 100 * 1024 * 1024;
                uintptr_t start = base;
                uintptr_t end = base + scanSize;

                if (start >= end)
                {
                    ConsoleError("[DMA] Reason: Invalid scan range (start >= end).");
                    ConsoleError("[DMA] Possible memory map corruption or CR3 issue.");
                    Sleep(1000);
                    return;
                }

                // --- Diagnostic: CR3 fix check ---
                bool cr3 = mem.FixCr3();
                if (!cr3)
                {
                    ConsoleError("[DMA] Reason: CR3 fix failed.");
                    ConsoleError("[DMA] mem.FixCr3() returned false.");
                    Sleep(1000);
                    return;
                }

                // --- Diagnostic: Signature mismatch ---
                ConsoleError("[DMA] Reason: No struct matched {42, 3.14f, \"Hello DMA!\"}.");
                ConsoleError("[DMA] SharedData signature not found in scanned region.");

                Sleep(1000);
                return;
            }


            ConsoleSuccess("[DMA] Found SharedData struct!");

            SharedData sd{};
            auto start = std::chrono::high_resolution_clock::now();
            bool ok = mem.Read(structVA, &sd, sizeof(sd));
            auto end = std::chrono::high_resolution_clock::now();

            dmaTotalReads++;

            if (!ok)
            {
                dmaFailedReads++;
                //if(CShowDMAReadErrors)
                    LiveReadError("DMA read failed while reading SharedData.");
            }
            else
            {
                lastLatencyUS = std::chrono::duration<float, std::micro>(end - start).count();
                latencyHistory[latencyIndex] = lastLatencyUS;
                latencyIndex = (latencyIndex + 1) % 100;

                if (lastLatencyUS > 500.0f)
                {
                    dmaLatencySpikes++;
                    //if(CShowDMALagSpikes)
                        LiveLagSpike("Latency spike detected (" + std::to_string(lastLatencyUS) + " µs)");
                }
            }


            ConsoleInfo("[DMA] Before write:");
            ConsoleInfo("  number   = " + std::to_string(sd.number));
            ConsoleInfo("  decimal  = " + std::to_string(sd.decimalValue));
            ConsoleInfo(std::string("  text     = ") + sd.text);

            sd.number = 999;
            sd.decimalValue = 123.45f;
            strcpy_s(sd.text, "DMA Write Test");

            mem.Write<SharedData>(structVA, sd);

            ConsoleSuccess("[DMA] Wrote new values.");

            SharedData sdCheck{};
            auto start2 = std::chrono::high_resolution_clock::now();
            bool ok2 = mem.Read(structVA, &sdCheck, sizeof(sdCheck));
            auto end2 = std::chrono::high_resolution_clock::now();

            dmaTotalReads++;

            if (!ok2)
            {
                dmaFailedReads++;
                //if(CShowDMAReadErrors)
                    LiveReadError("DMA read failed while reading SharedData.");
            }
            else
            {
                lastLatencyUS = std::chrono::duration<float, std::micro>(end2 - start2).count();
                latencyHistory[latencyIndex] = lastLatencyUS;
                latencyIndex = (latencyIndex + 1) % 100;

                if (lastLatencyUS > 500.0f)
                {
                    double latency_ms = lastLatencyUS / 1000.0;
                    dmaLatencySpikes++;
                    //if(CShowDMALagSpikes)
                        LiveLagSpike("Latency spike detected (" + std::to_string(latency_ms) + " ms/n)");
                }
            }



            ConsoleInfo("[DMA] After write:");
            ConsoleInfo("  number   = " + std::to_string(sdCheck.number));
            ConsoleInfo("  decimal  = " + std::to_string(sdCheck.decimalValue));
            ConsoleInfo(std::string("  text     = ") + sdCheck.text);

        }).detach();
}

