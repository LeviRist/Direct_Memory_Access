// ============================================================
//  DMARunner_ToolkitIntegration.cpp
//
//  Implements the three new DMARunner methods needed by ToolkitTab:
//    • GetProcessList()
//    • AttachProcess() / DetachProcess()
//    • GetModuleList()
//
//  Paste this block into your existing DMARunner.cpp (after
//  your existing includes), or compile it as a separate TU.
//
//  Dependency: MemProcFS / VMMDLL.h  (already used by your
//  existing DMARunner code).
// ============================================================

#include "DMARunner.h"
#include <algorithm>
#include <cstring>

// MemProcFS / VMMDLL header – adjust path to match your project
#include "vmm/vmmdll.h"

// ─────────────────────────────────────────────────────────────
//  Internal state (add these as private members in DMARunner.h
//  if you prefer, or keep them file-local here)
// ─────────────────────────────────────────────────────────────
static uint32_t s_attachedPid = 0;

// ─────────────────────────────────────────────────────────────
//  GetProcessList
// ─────────────────────────────────────────────────────────────
bool DMARunner::GetProcessList(std::vector<ProcessEntry>& out) {
    out.clear();

    // Retrieve PIDs via VMMDLL
    DWORD  pidCount = 0;
    PDWORD pids     = nullptr;

    if (!VMMDLL_PidList(VMM_HANDLE_MAIN, nullptr, &pidCount)) return false;
    if (pidCount == 0) return true;

    pids = new DWORD[pidCount];
    if (!VMMDLL_PidList(VMM_HANDLE_MAIN, pids, &pidCount)) {
        delete[] pids;
        return false;
    }

    out.reserve(pidCount);
    for (DWORD i = 0; i < pidCount; ++i) {
        DWORD pid = pids[i];

        VMMDLL_PROCESS_INFORMATION info = {};
        info.magic   = VMMDLL_PROCESS_INFORMATION_MAGIC;
        info.wVersion = VMMDLL_PROCESS_INFORMATION_VERSION;
        SIZE_T cbInfo = sizeof(info);

        if (!VMMDLL_ProcessGetInformation(VMM_HANDLE_MAIN, pid, &info, &cbInfo))
            continue;

        ProcessEntry e;
        e.pid     = pid;
        e.name    = info.szNameLong[0] ? info.szNameLong : info.szName;
        e.dtb     = info.paDTB;
        e.is64bit = (info.tpMemoryModel == VMMDLL_MEMORYMODEL_X64);

        // Attempt to get full image path
        CHAR  pathBuf[MAX_PATH] = {};
        DWORD pathLen = MAX_PATH;
        if (VMMDLL_ProcessGetInformationString(VMM_HANDLE_MAIN, pid,
                                               VMMDLL_PROCESS_INFORMATION_OPT_STRING_PATH_IMAGE,
                                               pathBuf, &pathLen))
            e.path = pathBuf;

        out.push_back(std::move(e));
    }

    delete[] pids;

    std::sort(out.begin(), out.end(), [](const ProcessEntry& a, const ProcessEntry& b){
        return a.name < b.name;
    });

    return true;
}

// ─────────────────────────────────────────────────────────────
//  AttachProcess
// ─────────────────────────────────────────────────────────────
bool DMARunner::AttachProcess(uint32_t pid) {
    // Validate that VMMDLL can open the process
    VMMDLL_PROCESS_INFORMATION info = {};
    info.magic    = VMMDLL_PROCESS_INFORMATION_MAGIC;
    info.wVersion = VMMDLL_PROCESS_INFORMATION_VERSION;
    SIZE_T cb = sizeof(info);

    if (!VMMDLL_ProcessGetInformation(VMM_HANDLE_MAIN, (DWORD)pid, &info, &cb))
        return false;

    s_attachedPid = pid;

    // If your DMARunner wraps a per-process handle, open it here.
    // Example (LeechCore / MemProcFS pattern):
    //   m_hProcess = VMMDLL_ProcessGetHandle(VMM_HANDLE_MAIN, pid);
    // Adjust to your existing handle management.

    return true;
}

// ─────────────────────────────────────────────────────────────
//  DetachProcess
// ─────────────────────────────────────────────────────────────
void DMARunner::DetachProcess() {
    s_attachedPid = 0;
    // Close any per-process handle your DMARunner holds, e.g.:
    //   if (m_hProcess) { VMMDLL_CloseHandle(m_hProcess); m_hProcess = nullptr; }
}

// ─────────────────────────────────────────────────────────────
//  GetModuleList
// ─────────────────────────────────────────────────────────────
bool DMARunner::GetModuleList(uint32_t pid, std::vector<ModuleEntry>& out) {
    out.clear();

    PVMMDLL_MAP_MODULE pModuleMap = nullptr;
    if (!VMMDLL_Map_GetModuleU(VMM_HANDLE_MAIN, (DWORD)pid,
                               &pModuleMap, VMMDLL_MODULE_FLAG_NORMAL))
        return false;

    if (!pModuleMap) return true;

    out.reserve(pModuleMap->cMap);
    for (DWORD i = 0; i < pModuleMap->cMap; ++i) {
        auto& me = pModuleMap->pMap[i];
        ModuleEntry e;
        e.name = me.uszText ? me.uszText : "";
        e.base = me.vaBase;
        e.size = me.cbImageSize;
        e.path = me.uszFullName ? me.uszFullName : "";
        out.push_back(std::move(e));
    }

    VMMDLL_MemFree(pModuleMap);

    std::sort(out.begin(), out.end(), [](const ModuleEntry& a, const ModuleEntry& b){
        return a.name < b.name;
    });

    return true;
}

// ─────────────────────────────────────────────────────────────
//  ReadMemory / WriteMemory
//  (Already in your DMARunner.cpp – shown here for reference
//   so ToolkitTab compile-tests cleanly.)
// ─────────────────────────────────────────────────────────────
// bool DMARunner::ReadMemory(uint64_t addr, void* buf, size_t len) {
//     return VMMDLL_MemReadEx(VMM_HANDLE_MAIN, s_attachedPid,
//                             addr, (PBYTE)buf, (DWORD)len,
//                             nullptr, VMMDLL_FLAG_NOCACHE) != 0;
// }
//
// bool DMARunner::WriteMemory(uint64_t addr, const void* buf, size_t len) {
//     return VMMDLL_MemWrite(VMM_HANDLE_MAIN, s_attachedPid,
//                            addr, (PBYTE)buf, (DWORD)len) != 0;
// }
