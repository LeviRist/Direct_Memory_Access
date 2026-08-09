#include "Dumper.h"
#include "OffsetFinder.h"
#include "../DMALibrary/Memory/Memory.h"

extern Memory mem;

static std::string gPlayerDump;
static std::string gBoneDump;
static std::string gCameraDump;
static std::string gWeaponDump;

void RunDumperScan()
{
    gPlayerDump.clear();
    gBoneDump.clear();
    gCameraDump.clear();
    gWeaponDump.clear();

    auto modules = mem.GetModuleList(mem.GetProcessName());

    for (auto& mod : modules)
    {
        uintptr_t base = mem.GetBaseDaddy(mod.c_str());
        size_t size = mem.GetModuleSizeDaddy(mod.c_str());

        if (!base || !size)
            continue;

        // -----------------------------
        // PLAYER STRUCT SCAN
        // -----------------------------
        uintptr_t playerList = FindPlayerList(base, size);
        if (playerList)
        {
            uintptr_t firstEntity = mem.Read<uintptr_t>(playerList);
            PlayerLayout layout = FindPlayerLayout(firstEntity);

            gPlayerDump += "Module: " + mod + "\n";
            gPlayerDump += "PlayerList: 0x" + std::to_string(playerList) + "\n";
            gPlayerDump += "FirstEntity: 0x" + std::to_string(firstEntity) + "\n";
            gPlayerDump += "HealthOffset: 0x" + std::to_string(layout.healthOffset) + "\n";
            gPlayerDump += "TeamOffset:   0x" + std::to_string(layout.teamOffset) + "\n";
            gPlayerDump += "NameOffset:   0x" + std::to_string(layout.nameOffset) + "\n";
            gPlayerDump += "WeaponOffset: 0x" + std::to_string(layout.weaponOffset) + "\n";
            gPlayerDump += "BoneBaseOffset: 0x" + std::to_string(layout.boneBaseOffset) + "\n";
            gPlayerDump += "PosOffset:    0x" + std::to_string(layout.posOffset) + "\n\n";

            // -----------------------------
            // BONE SCAN
            // -----------------------------
            uintptr_t boneBase = FindBoneBase(firstEntity, layout.boneBaseOffset);
            int boneStride = FindBoneStride(boneBase);
            BoneOffsets bones = FindBoneOffsets(boneBase, boneStride);

            gBoneDump += "Module: " + mod + "\n";
            gBoneDump += "BoneBase: 0x" + std::to_string(boneBase) + "\n";
            gBoneDump += "BoneStride: " + std::to_string(boneStride) + "\n";
            gBoneDump += "HeadIndex: " + std::to_string(bones.headIndex) + "\n";
            gBoneDump += "ChestIndex: " + std::to_string(bones.chestIndex) + "\n";
            gBoneDump += "PelvisIndex: " + std::to_string(bones.pelvisIndex) + "\n\n";

            // -----------------------------
            // WEAPON SCAN
            // -----------------------------
            uintptr_t weaponPtr = mem.Read<uintptr_t>(firstEntity + layout.weaponOffset);
            if (weaponPtr)
            {
                gWeaponDump += "Module: " + mod + "\n";
                gWeaponDump += "WeaponPtr: 0x" + std::to_string(weaponPtr) + "\n";
                gWeaponDump += "WeaponOffset: 0x" + std::to_string(layout.weaponOffset) + "\n\n";
            }
        }

        // -----------------------------
        // CAMERA SCAN
        // -----------------------------
        uintptr_t camera = FindCamera(base, size);
        uintptr_t viewMatrix = FindViewMatrix(base, size);

        if (camera || viewMatrix)
        {
            gCameraDump += "Module: " + mod + "\n";
            gCameraDump += "Camera: 0x" + std::to_string(camera) + "\n";
            gCameraDump += "ViewMatrix: 0x" + std::to_string(viewMatrix) + "\n\n";
        }
    }
}

std::string GetPlayerDump() { return gPlayerDump; }
std::string GetBoneDump() { return gBoneDump; }
std::string GetCameraDump() { return gCameraDump; }
std::string GetWeaponDump() { return gWeaponDump; }
