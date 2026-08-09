#include "PointerScanner.h"
#include "../DMALibrary/Memory/Memory.h"

extern Memory mem;

std::vector<uintptr_t> ScanForPointer(uintptr_t target,
    uintptr_t start,
    uintptr_t end)
{
    std::vector<uintptr_t> results;

    for (uintptr_t addr = start; addr < end; addr += sizeof(uintptr_t))
    {
        uintptr_t value = mem.Read<uintptr_t>(addr);
        if (value == target)
            results.push_back(addr);
    }

    return results;
}
