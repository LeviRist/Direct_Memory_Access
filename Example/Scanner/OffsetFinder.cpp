#include "OffsetFinder.h"
#include "PointerScanner.h"
#include "SigScanner.h"
#include "../DMALibrary/Memory/Memory.h"

extern Memory mem;

// ------------------------------------------------
// PLAYER LIST FINDER
// ------------------------------------------------
uintptr_t FindPlayerList(uintptr_t moduleBase, size_t moduleSize)
{
    // Try scanning for a pointer to the first entity
    uintptr_t firstEntity = mem.Read<uintptr_t>(moduleBase + 0x200);

    auto results = ScanForPointer(firstEntity, moduleBase, moduleBase + moduleSize);

    if (!results.empty())
        return results[0] - 0x10;

    return 0;
}

// ------------------------------------------------
// PLAYER STRUCT LAYOUT FINDER
// ------------------------------------------------
PlayerLayout FindPlayerLayout(uintptr_t entityPtr)
{
    PlayerLayout layout{};

    // These are placeholder offsets — you can auto-detect later
    layout.healthOffset = 0x100;
    layout.teamOffset = 0x104;
    layout.nameOffset = 0x200;
    layout.weaponOffset = 0x220;
    layout.boneBaseOffset = 0x150;
    layout.posOffset = 0x130;

    return layout;
}

// ------------------------------------------------
// BONE BASE FINDER
// ------------------------------------------------
uintptr_t FindBoneBase(uintptr_t entityPtr, int boneBaseOffset)
{
    uintptr_t boneBase = mem.Read<uintptr_t>(entityPtr + boneBaseOffset);

    if (boneBase > 0x10000 && boneBase < 0x7FFFFFFFFFFF)
        return boneBase;

    // fallback scan
    for (int offset = 0; offset < 0x500; offset += 8)
    {
        uintptr_t ptr = mem.Read<uintptr_t>(entityPtr + offset);
        if (ptr > 0x10000 && ptr < 0x7FFFFFFFFFFF)
            return ptr;
    }

    return 0;
}

// ------------------------------------------------
// BONE STRIDE FINDER
// ------------------------------------------------
int FindBoneStride(uintptr_t boneBase)
{
    float x1 = mem.Read<float>(boneBase + 0x00);
    float x2 = mem.Read<float>(boneBase + 0x10);

    for (int stride = 0x10; stride < 0x200; stride += 4)
    {
        float test = mem.Read<float>(boneBase + stride);
        if (test == x2)
            return stride;
    }

    return 0x30;
}

// ------------------------------------------------
// BONE OFFSETS FINDER
// ------------------------------------------------
BoneOffsets FindBoneOffsets(uintptr_t boneBase, int boneStride)
{
    BoneOffsets bones{};

    // Placeholder indices — can be auto-detected later
    bones.headIndex = 8;
    bones.chestIndex = 5;
    bones.pelvisIndex = 0;

    return bones;
}

// ------------------------------------------------
// CAMERA FINDER
// ------------------------------------------------
uintptr_t FindCamera(uintptr_t moduleBase, size_t moduleSize)
{
    std::vector<uint8_t> pattern = { 0x00, 0x00, 0x80, 0x3F };
    std::vector<uint8_t> mask = { 0xFF, 0xFF, 0xFF, 0xFF };

    auto results = SigScan(pattern, mask, moduleBase, moduleBase + moduleSize);

    return results.empty() ? 0 : results[0];
}

// ------------------------------------------------
// VIEW MATRIX FINDER
// ------------------------------------------------
uintptr_t FindViewMatrix(uintptr_t moduleBase, size_t moduleSize)
{
    std::vector<uint8_t> pattern = { 0x3F, 0x80, 0x00, 0x00 };
    std::vector<uint8_t> mask = { 0xFF, 0xFF, 0xFF, 0xFF };

    auto results = SigScan(pattern, mask, moduleBase, moduleBase + moduleSize);

    return results.empty() ? 0 : results[0];
}
