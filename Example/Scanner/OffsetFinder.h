#pragma once
#include <cstdint>
// ---------------- PLAYER STRUCT ----------------
struct PlayerLayout {
    int healthOffset;
    int teamOffset;
    int nameOffset;
    int weaponOffset;
    int boneBaseOffset;
    int posOffset;
};

// ---------------- BONE OFFSETS ----------------
struct BoneOffsets {
    int headIndex;
    int chestIndex;
    int pelvisIndex;
};

// ---------------- FINDERS ----------------
uintptr_t FindPlayerList(uintptr_t moduleBase, size_t moduleSize);
PlayerLayout FindPlayerLayout(uintptr_t entityPtr);

uintptr_t FindBoneBase(uintptr_t entityPtr, int boneBaseOffset);
int FindBoneStride(uintptr_t boneBase);
BoneOffsets FindBoneOffsets(uintptr_t boneBase, int boneStride);

uintptr_t FindCamera(uintptr_t moduleBase, size_t moduleSize);
uintptr_t FindViewMatrix(uintptr_t moduleBase, size_t moduleSize);
