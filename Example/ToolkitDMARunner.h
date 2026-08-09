#pragma once
#include <string>
#include <vector>
#include <cstdint>

#include "../DMAHC/Memory.h"        // your Memory class
#include "../DMAHC/DMAFunctions.h"  // your DMA_ScanForPointer, DMA_ScanSignature, etc.

// -----------------------------
// Toolkit Process Entry
// -----------------------------
struct ToolkitProcessEntry
{
    std::string name;
    uint32_t pid;
};

// -----------------------------
// Toolkit Module Entry
// -----------------------------
struct ToolkitModuleEntry
{
    std::string name;
    uint64_t base;
    uint64_t size;
};

// -----------------------------
// Toolkit DMA Runner Wrapper
// -----------------------------
class ToolkitDMARunner
{
public:
    Memory* mem;               // pointer to your existing Memory instance
    std::string attachedProcess;

    ToolkitDMARunner(Memory* memory)
        : mem(memory)
    {}

    // -----------------------------
    // Attach to process (auto-attach)
    // -----------------------------
    bool Attach(const std::string& processName)
    {
        attachedProcess = processName;
        return mem->Init(processName.c_str(), true, true);
    }

    // -----------------------------
    // Detach
    // -----------------------------
    void Detach()
    {
        attachedProcess.clear();
    }

    // -----------------------------
    // Memory Read / Write
    // -----------------------------
    bool Read(uint64_t addr, void* buffer, size_t size)
    {
        return mem->Read(addr, buffer, size);
    }

    bool Write(uint64_t addr, const void* buffer, size_t size)
    {
        return mem->Write(addr, buffer, size);
    }

    // -----------------------------
    // Base Address / Size
    // -----------------------------
    uint64_t GetBase()
    {
        return mem->GetBaseAddress();
    }

    uint64_t GetBaseSize()
    {
        return mem->GetBaseSize();
    }

    // -----------------------------
    // Process List
    // -----------------------------
    std::vector<ToolkitProcessEntry> GetProcessList()
    {
        std::vector<ToolkitProcessEntry> out;
        auto list = DMA_ListProcesses(); // your existing function

        for (auto& p : list)
            out.push_back({ p.name, p.pid });

        return out;
    }

    // -----------------------------
    // Module List
    // -----------------------------
    std::vector<ToolkitModuleEntry> GetModuleList()
    {
        std::vector<ToolkitModuleEntry> out;
        auto list = mem->GetModuleList(attachedProcess);

        for (auto& m : list)
        {
            uint64_t base = mem->GetBaseDaddy(m);
            out.push_back({ m, base, 0 });
        }

        return out;
    }

    // -----------------------------
    // Signature Scan
    // -----------------------------
    uint64_t FindSignature(const std::string& pattern)
    {
        return mem->FindSignature(pattern.c_str(), GetBase(), GetBase() + GetBaseSize());
    }

    // -----------------------------
    // Pointer Scan
    // -----------------------------
    std::vector<uint64_t> ScanPointer(uint64_t target)
    {
        return DMA_ScanForPointer(target, GetBase(), GetBase() + GetBaseSize());
    }

    // -----------------------------
    // AOB Scan (Toolkit uses this heavily)
    // -----------------------------
    uint64_t ScanAOB(const std::string& pattern)
    {
        return DMA_ScanSignature(pattern.c_str(), GetBase(), GetBase() + GetBaseSize());
    }

    // -----------------------------
    // Matrix Scan
    // -----------------------------
    std::vector<uint64_t> ScanMatrix()
    {
        return DMA_ScanForMatrix(GetBase(), GetBase() + GetBaseSize());
    }

    // -----------------------------
    // Struct Scan
    // -----------------------------
    std::vector<uint64_t> ScanStruct(size_t structSize)
    {
        return DMA_ScanForStruct(structSize, GetBase(), GetBase() + GetBaseSize());
    }
};
