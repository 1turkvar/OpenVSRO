#pragma once

#include <winsock2.h>
#include <windows.h>
#include <set>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"

// The gates and teleports the game builds for its instance worlds (Chin's tomb, the temple):
// the description of a spawned structure and the reference parameters of its gates.

class CGameReferenceData;

// A point of a spawn description (0x1C bytes). In a gate (GAME_GATE) dw00 is the world /
// instance DWORD of the gate; in the point list of a description dw00 is the kind (2: a
// teleport target) and dw08 the world / instance of the target.
struct GAME_POINT
{
    DWORD   dw00;           // +00
    DWORD   dw04;           // +04
    DWORD   dw08;           // +08
    WORD    wRegionID;      // +0C
    WORD    w0E;            // +0E
    float   x;              // +10
    float   y;              // +14
    float   z;              // +18
};
C_ASSERT(sizeof(GAME_POINT) == 0x1C);

// The point arrays on the stack of the handlers: kind -1, the rest 0 (the WORDs 1, 1 written
// at +8 are overwritten by the DWORD 0).
inline void GamePoint_InitTarget(GAME_POINT* pPoint)
{
    pPoint->dw00 = 0xFFFFFFFF;
    pPoint->dw04 = 0;
    pPoint->dw08 = 0;
    pPoint->wRegionID = 0;
    pPoint->x = 0.0f;
    pPoint->y = 0.0f;
    pPoint->z = 0.0f;
}

// The block +0x2C of a spawn description (0x1C bytes; copied by sub_419000, the set by
// sub_419070 / sub_41B830; destroyed by sub_4113F0 of GS20).
struct GOBJ_SPAWN_X
{
    DWORD               dw00;       // +00
    DWORD               dw04;       // +04 1 for the gates of the instances
    std::set<DWORD>     setValue;   // +08
    DWORD               dw14;       // +14
    DWORD               dw18;       // +18
};
C_ASSERT(sizeof(GOBJ_SPAWN_X) == 0x1C);

// The description of a structure to spawn (0x4C bytes).
struct GOBJ_SPAWN_INFO
{
    // Provided by GS20: sub_411370 resets the members (string, fields, sub_4112E0, sub_4869B0).
    GOBJ_SPAWN_INFO();
    // sub_418F60 (__stdcall): the string, the points (sub_41B8C0), the block (sub_419000) and
    // +0x48.
    GOBJ_SPAWN_INFO(const GOBJ_SPAWN_INFO& other)
        : strName(other.strName), vecPoint(other.vecPoint), x(other.x), dw48(other.dw48)
    {
    }
    // sub_418EC0 (__stdcall)
    ~GOBJ_SPAWN_INFO() {}

    std::string                 strName;    // +00
    std::vector<GAME_POINT>     vecPoint;   // +1C (sub_41B9F0: push_back)
    GOBJ_SPAWN_X                x;          // +2C
    DWORD                       dw48;       // +48

private:
    GOBJ_SPAWN_INFO& operator=(const GOBJ_SPAWN_INFO&);
};
C_ASSERT(FIELD_OFFSET(GOBJ_SPAWN_INFO, vecPoint) == 0x1C);
C_ASSERT(FIELD_OFFSET(GOBJ_SPAWN_INFO, x) == 0x2C);
C_ASSERT(sizeof(GOBJ_SPAWN_INFO) == 0x4C);

// A gate of an instance world (0x68 bytes): its place and the description of the teleport.
struct GAME_GATE
{
    // sub_41A900: world / instance 1 / 1, the rest 0.
    GAME_GATE()
    {
        point.dw00 = MAKELONG(1, 1);
        point.z = 0.0f;
        point.y = 0.0f;
        point.dw04 = 0;
        point.x = 0.0f;
        point.dw08 = 0;
        point.wRegionID = 0;
    }
    // sub_41A970: the description (sub_418EC0).
    ~GAME_GATE() {}

    GAME_POINT          point;      // +00
    GOBJ_SPAWN_INFO     info;       // +1C
};
C_ASSERT(sizeof(GAME_GATE) == 0x68);

// sub_41AF60 / sub_41B0C0 (target in eax, world reference in edx, gate in ecx): the ENTER_ /
// LEAVE_ gate parameters of the world reference (+0x34): the region and the position of the
// gate and of its target. FALSE without the reference or at the first missing parameter.
BOOL GameGate_ReadEnterGate(GAME_POINT* pTarget, const BYTE* pWorldRef, GAME_POINT* pGate);
BOOL GameGate_ReadLeaveGate(GAME_POINT* pTarget, const BYTE* pWorldRef, GAME_POINT* pGate);

// ---------------------------------------------------------------------------------------------
// Provided by GS121 (the reference data) and the instance part (0xD6A9A8)

// sub_4255F0 (name in ecx; reference data, parameter block, int*) / sub_4252B0 (float*): a
// parameter of a world reference; FALSE when it is missing. Defined in GameRefData.cpp (the
// parameter block is the std::string group name of the world reference).
BOOL GameReferenceData_GetParamInt(const char* pszName, CGameReferenceData* pRef,
                                   const BYTE* pParams, int* pnValue);
BOOL GameReferenceData_GetParamFloat(const char* pszName, CGameReferenceData* pRef,
                                     const BYTE* pParams, float* pfValue);
// CRefGameWorldMgr::FindByCodeName (code name, reference data): the world reference (WORD +0
// the world ID, DWORD +0x34).
const BYTE* GameReferenceData_FindWorldByCodeName(const std::string& strCodeName,
                                                  CGameReferenceData* pRef);
// sub_4257E0 (map +0x92C of the reference data in eax, ID pushed; GameRefData.cpp): the world
// reference of the ID (std::string code name at +8), NULL without one.
const BYTE* GameReferenceData_FindWorldRef(CGameReferenceData* pRef, DWORD dwWorldID);
// sub_426DC0 (GS6; world in edi, buffer in esi, instance pushed): the world / instance DWORD;
// a world ID of 0xFFFF or more asserts.
inline DWORD GameWorld_MakeKey(DWORD dwWorldID, WORD wInstanceID)
{
    if (dwWorldID >= 0xFFFF)
        BSAssertFail();
    return MAKELONG((WORD)dwWorldID, wInstanceID);
}

// The instances of the game worlds (0xD6A9A8, getter sub_41D070; GameWorldExtern.h).
class CGameWorldInstanceMgr;
class CGameWorldInstance;
// sub_606C10 (manager in eax, key in ebx) / sub_606D80 (__stdcall, manager and key): the
// instance of the world / instance key, NULL when there is none.
CGameWorldInstance* GameWorldInstanceMgr_Find(CGameWorldInstanceMgr* pMgr, const DWORD* pdwKey);
CGameWorldInstance* GameWorldInstanceMgr_FindByKey(CGameWorldInstanceMgr* pMgr, DWORD dwKey);
// sub_606EE0 (manager in esi, instance in ax, key pushed): closes the instance.
void GameWorldInstanceMgr_Close(CGameWorldInstanceMgr* pMgr, DWORD dwKey);
// sub_6057B0 (__stdcall): links the two instances.
void GameWorldInstance_Link(CGameWorldInstance* pFrom, CGameWorldInstance* pTo);
// +0x2C of an instance: its object; slot 47 (+0xBC) takes the key of the instance. +0x34: the
// DWORD the gate of Chin's tomb points to.
class CGameWorldInstanceObj;
inline CGameWorldInstanceObj* GameWorldInstance_GetObj(CGameWorldInstance* pInstance)
{
    return *(CGameWorldInstanceObj**)((BYTE*)pInstance + 0x2C);
}
void GameWorldInstanceObj_Slot47(CGameWorldInstanceObj* pObj, const DWORD* pdwKey);
// sub_605B10 (1, code name, description by value) / sub_605C60 (1, code name): the structure
// of the code name is spawned (FALSE on failure) or removed.
BOOL GameStructure_Create(DWORD dwOne, const std::string& strCodeName, GOBJ_SPAWN_INFO info);
void GameStructure_Remove(DWORD dwOne, const std::string& strCodeName);
// sub_5F8D40 (code name in ecx, gate pushed; world manager asserted by the caller): the teleport
// of the gate.
void GameWorldMgr_CreateTeleport(const char* pszCodeName, GAME_GATE* pGate);
