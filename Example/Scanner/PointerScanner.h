#pragma once
#include <vector>
#include <cstdint>

std::vector<uintptr_t> ScanForPointer(uintptr_t target,
    uintptr_t start,
    uintptr_t end);
