#pragma once
#include <vector>
#include <cstdint>

std::vector<uintptr_t> SigScan(const std::vector<uint8_t>& pattern,
    const std::vector<uint8_t>& mask,
    uintptr_t start,
    uintptr_t end);
