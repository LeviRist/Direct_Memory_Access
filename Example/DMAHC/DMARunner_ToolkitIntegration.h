// ============================================================
//  DMARunner_ToolkitIntegration.h
//  Additions to DMARunner.h / DMARunner.cpp required by ToolkitTab.
//
//  Drop these declarations into your existing DMARunner class or
//  include this header alongside DMARunner.h.
//
//  All methods assume MemProcFS / vmm.dll is already initialised.
// ============================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

// ──────────────────────────────────────────────────────────────
//  Structs the Toolkit uses (DMARunner-side mirrors)
// ──────────────────────────────────────────────────────────────
// (These are already defined in ToolkitTab.h as ProcessInfo /
//  ModuleInfo, but DMARunner fills its own light-weight versions
//  and the Toolkit adapts them.)

struct DMARunner {
    // ── Already in your class ─────────────────────────────────
    // bool ReadMemory (uint64_t addr, void* buf, size_t len);
    // bool WriteMemory(uint64_t addr, const void* buf, size_t len);

    // ── New: process enumeration ──────────────────────────────
    struct ProcessEntry {
        uint32_t    pid      = 0;
        std::string name;
        std::string path;
        uint64_t    dtb      = 0;
        bool        is64bit  = true;
    };

    /// Enumerate all running processes visible to MemProcFS.
    /// Returns true on success; fills \p out (may be empty).
    bool GetProcessList(std::vector<ProcessEntry>& out);

    /// Attach to \p pid so that ReadMemory/WriteMemory targets it.
    /// Returns false if the process cannot be opened.
    bool AttachProcess(uint32_t pid);

    /// Detach and reset the current target PID.
    void DetachProcess();

    // ── New: module enumeration ───────────────────────────────
    struct ModuleEntry {
        std::string name;
        uint64_t    base = 0;
        uint64_t    size = 0;
        std::string path;
    };

    /// Enumerate modules loaded in \p pid.
    bool GetModuleList(uint32_t pid, std::vector<ModuleEntry>& out);

    // ── Existing helpers you may already have ─────────────────
    // uint64_t GetModuleBase(const std::string& modName);
    // uint64_t ReadChain(uint64_t base, const std::vector<int64_t>& offsets);
};
