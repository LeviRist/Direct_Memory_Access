#include "SigScanner.h"
#include "../DMALibrary/Memory/Memory.h"

extern Memory mem;

std::vector<uintptr_t> SigScan(const std::vector<uint8_t>& pattern,
    const std::vector<uint8_t>& mask,
    uintptr_t start,
    uintptr_t end)
{
    std::vector<uintptr_t> results;

    size_t patSize = pattern.size();
    std::vector<uint8_t> buffer(patSize);

    for (uintptr_t addr = start; addr < end; addr++)
    {
        if (!mem.Read(addr, buffer.data(), patSize))
            continue;

        bool match = true;
        for (size_t i = 0; i < patSize; i++)
        {
            if (mask[i] == 0xFF && buffer[i] != pattern[i])
            {
                match = false;
                break;
            }
        }

        if (match)
            results.push_back(addr);
    }

    return results;
}
