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

class CGObj;
class CMsg;
struct GOBJ_SPAWN_INFO;

// A point of a spawn description: valid by its kind (sub_4864B0, point in ecx): kind 0 (the
// return point of the object), 1 with a record (+4), 2 with a region; any other kind is not.
BOOL GamePoint_IsValid(const GAME_POINT* pPoint);
// sub_4864E0 (position in eax, region in edx, point in ecx, world in edi, object pushed): the
// target of the point: kind 0 the return point of the object (GObjChar_GetReturnPointB, its
// result not tested), 1 the point record (+4, AJPointRecord_Get48), 2 the point itself. For the
// kinds 0 and 1 pwWorld gets the world and the instance 1; any other kind asserts (0).
BOOL GamePoint_GetTarget(float* pPos, WORD* pwRegionID, const GAME_POINT* pPoint,
                         WORD* pwWorld, CGObj* pObj);

// The callback of a spawn condition (+0x18): the name of the description and the object.
typedef bool (__cdecl *GOBJ_SPAWN_CHECK_FN)(const char* pszName, CGObj* pObj);

// The kinds of a spawn condition (+4): who may use the spawned structure.
enum
{
    GOBJ_SPAWN_IN_SET       = 0,    // the ID (slot 224) of the object is in the set
    GOBJ_SPAWN_NOT_IN_SET   = 1,    // it is not in the set (an empty set: everybody)
    GOBJ_SPAWN_TRADER       = 2,    // the trijob type (+0x1FB4) of a player is 1
    GOBJ_SPAWN_HUNTER       = 3,    // 2
    GOBJ_SPAWN_THIEF        = 4,    // 3
    GOBJ_SPAWN_TRADER_THIEF = 5,    // 1 or 3
    GOBJ_SPAWN_ID           = 6,    // the ID (slot 224) is dwValue
    GOBJ_SPAWN_PARTY        = 7,    // the party ID (sub_4EA280) is dwValue
    GOBJ_SPAWN_GUILD        = 8     // the guild ID (sub_4EA580) is dwValue
};

// The condition of a spawn description (+0x2C, 0x1C bytes; copied by sub_419000, assigned by
// sub_486950, the implicit operators; the set by sub_419070 / sub_41B830).
struct GOBJ_SPAWN_X
{
    // sub_4112E0 (__stdcall): the owner, kind -1, no callback, the set cleared, value 0.
    explicit GOBJ_SPAWN_X(GOBJ_SPAWN_INFO* pOwnerInfo);
    // sub_4113F0 (__stdcall): the set.
    ~GOBJ_SPAWN_X() {}

    // sub_486580 (condition in eax): a callback or a kind up to 8; otherwise asserted, FALSE.
    BOOL IsValid() const;
    // sub_4865A0 (object in eax, condition in ecx): the object may use the structure.
    BOOL Check(CGObj* pObj) const;
    // sub_486770 (object in eax, condition in esi; CWicket::vf10): the value of the kinds 2 .. 8
    // taken from the object (-1 for the trijob kinds); TRUE when it is not 0. Without an object
    // it is asserted (FALSE). The other kinds keep the value.
    BOOL SetValueFrom(CGObj* pObj);
    // sub_486800 (condition in eax; sub_5F8AA0): the kinds 2 .. 8 as they are, 1 for the others.
    int GetKind() const;

    GOBJ_SPAWN_INFO*    pOwner;     // +00 the description (its name goes to the callback)
    int                 nKind;      // +04 GOBJ_SPAWN_*; -1 after Reset
    std::set<DWORD>     setID;      // +08 the kinds 0 / 1
    DWORD               dwValue;    // +14 the kinds 6 .. 8
    GOBJ_SPAWN_CHECK_FN pfnCheck;   // +18 replaces the kind when set
};
C_ASSERT(sizeof(GOBJ_SPAWN_X) == 0x1C);

// The description of a structure to spawn (0x4C bytes): CGObj +0xDC, the teleport of a custom
// teleport capability (CGObj slot 77).
struct GOBJ_SPAWN_INFO
{
    // sub_411370 (__stdcall): the members, then Reset.
    GOBJ_SPAWN_INFO();
    // sub_418F60 (__stdcall): the string, the points (sub_41B8C0), the block (sub_419000) and
    // +0x48.
    GOBJ_SPAWN_INFO(const GOBJ_SPAWN_INFO& other)
        : strName(other.strName), vecPoint(other.vecPoint), x(other.x), bSet(other.bSet)
    {
    }
    // sub_418EC0 (__stdcall)
    ~GOBJ_SPAWN_INFO() {}

    // sub_4869B0 (description in esi): "Nonamed", no points, the condition reset (the owner
    // stays), not set.
    void Reset();
    // sub_486860 (__stdcall): a valid condition and at least one point, every point valid.
    BOOL IsValid() const;
    // sub_486910 (source in eax, description in esi): a valid source copied (name, points,
    // condition), then set; FALSE for an invalid one.
    BOOL Assign(const GOBJ_SPAWN_INFO* pSource);
    // sub_486A10 (description in eax): the condition for the object; an unset description is
    // asserted (FALSE).
    BOOL Check(CGObj* pObj) const;
    // sub_486A40 (index in eax, description in ebx): the target of the point nIndex for the
    // object (GamePoint_GetTarget); FALSE when unset (asserted), out of range or refused.
    BOOL GetTarget(int nIndex, CGObj* pObj, WORD* pwWorld, WORD* pwRegionID, float* pPos) const;

    std::string                 strName;    // +00
    std::vector<GAME_POINT>     vecPoint;   // +1C (sub_41B9F0: push_back)
    GOBJ_SPAWN_X                x;          // +2C
    BOOL                        bSet;       // +48 1 after Assign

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
