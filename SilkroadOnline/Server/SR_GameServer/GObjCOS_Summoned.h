#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/GObjCOS.h"

class CByteStream;

// GObjCOS_Summoned.cpp: CGObjCOS_Summoned, the base of the summoned COS (mercenary, captured
// monster, follower, assaulter), and CGObjCOS::Initialize (0x4D9520, between the COS classes;
// the class is in GObjCOS.h).

// The pool of a summoned COS class and its slot 213 (the four classes differ only by name):
// s_Pool (500 objects, named after the class), FreeToPool and the factory getter.
#define GOBJCOS_DECLARE_POOL(class_name)                                                        \
    public:                                                                                     \
        virtual void FreeToPool(CGObj** ppObj);         /* 213 */                               \
        static CChunkAllocatorST<class_name> s_Pool;

#define GOBJCOS_IMPLEMENT_POOL(class_name, getter_name)                                         \
    CChunkAllocatorST<class_name> class_name::s_Pool(NULL, 0, 500, #class_name);                \
    void class_name::FreeToPool(CGObj** ppObj)                                                  \
    {                                                                                           \
        GObjPool_Delete(s_Pool, ppObj, #class_name);                                            \
    }                                                                                           \
    CGObj* getter_name()                                                                        \
    {                                                                                           \
        return GObjPool_New(class_name::s_Pool);                                                \
    }

// ---------------------------------------------------------------------------------------------
// CGObjCOS_Summoned (403 slots; runtime class 0xADE9CC "CGObjCOS_Summoned", base CGObjCOS, no
// pool of its own): slots 294 and 368 are pure.

class CGObjCOS_Summoned : public CGObjCOS
{
    BS_DECLARE_RUNTIME_CLASS(CGObjCOS_Summoned)         // CBase slot 0 (0x4D9440)

public:
    // CGObjCOS_Summoned::ctor (0x4D9450, __stdcall)
    CGObjCOS_Summoned();
    // sub_4D94D0 (the deleting destructor CGObjCOS_Summoned::vf01 0x4DD550)
    virtual ~CGObjCOS_Summoned();

    // sub_4D95C0 (also CGObjCOS_Mercenary / _Cart slot 0): CGObjCOS::Reset.
    virtual void Reset();                                   // 0
    // j_j_CGObjNPC::vf214 (0x4D2F40, shared with CGObjCOS_Cart): CGObjCOS::Release.
    virtual void Release();                                 // 214
    virtual void WriteToStream(CByteStream* pStream, int nMode) = 0; // 294
    virtual int DieDefault();                               // 306 GS45 (0x529F10)
    virtual int DieInSiege();                               // 307 GS45 (0x52D0C0)
    virtual void OnTick30s() = 0;                           // 368
    // CGObjCOS_Summoned::vf401 (0x4D95D0, also Mercenary / Assaulter): event 11 {2, owner game
    // ID} to the command source; without source or owner asserted and the life state 3.
    virtual int FollowOwner();                              // 401

protected:
    // sub_4DA140 (slot 294 of CGObjCOS_Follower / _Assaulter): mode 1 the game ID, the record
    // (mode 1) and the inventory, else CGObjNPC's; then the game ID of the owner (0 without).
    void WriteToStreamWithOwner(CByteStream* pStream, int nMode);
    // The mode 1 part of every summoned slot 294.
    void WriteRecordAndInventory(CByteStream* pStream);
    // sub_4DA380 (slot 306 of CGObjCOS_Follower / _Assaulter): event 0x19 of the owner (slot 81,
    // asserted without owner), then CGObjChar::Despawn.
    int DieAndNotifyOwner();
    // Event 11 {dwKind, owner game ID} to the command source (slot 401 of the classes).
    int SendOwnerEvent(DWORD dwKind);
};

C_ASSERT(sizeof(CGObjCOS_Summoned) == 0x1CE0);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what the summoned COS classes call.

// GS45: the slots 306 / 307 / 356 / 357 of the COS classes (0x529xxx / 0x52Cxxx / 0x52Dxxx).
// GS35: sub_4EA670 (player in eax): BYTE +0x98 of the guild (+4 of the guild member +0x1CBC),
// 0 without a guild member.
BYTE GObjPC_GetGuildMercenaryFlags(CGObjPC* pPC);
// GObjPC_Requests.cpp: PC::RelaseCOS (0x511F00; reason block in eax, flag in cl, edx, player in esi, the game ID
// of the COS pushed): the COS of the player is released.
void PC_ReleaseCOS(DWORD* pdwReason, BYTE byFlag, DWORD dwArg, CGObjPC* pPC, DWORD dwCOSGameID);
// AITacticsState.cpp: sub_540100 (tactics in eax): the ID of the current AI state of the
// command source (an AI::CTactics).
WORD CmdSource_GetKind(CCmdSource* pSource);
