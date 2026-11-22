#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/GObjCOS_Summoned.h"

// GObjCOS_Captured.cpp: CGObjCOS_Captured, a captured monster of a player (TypeID 1-2-3-6).

// ---------------------------------------------------------------------------------------------
// CGObjCOS_Captured (403 slots; runtime class 0xADEA84 "CGObjCOS_Captured", base
// CGObjCOS_Summoned): pool 0xCD3900, getter GObjPool_New1_2_3_6 (sub_4D9C90).

class CGObjCOS_Captured : public CGObjCOS_Summoned
{
    BS_DECLARE_RUNTIME_CLASS(CGObjCOS_Captured)         // CBase slot 0 (0x4D9C80)
    GOBJCOS_DECLARE_POOL(CGObjCOS_Captured)             // 213 0x4D9CD0

public:
    // CGObjCOS_Captured::ctor (0x4D9D30)
    CGObjCOS_Captured();
    // sub_4D9D90 (the deleting destructors sub_4DBFE0 / CGObjCOS_Captured::vf01 0x4DD580)
    virtual ~CGObjCOS_Captured();

    // sub_4DA130 (also Follower / Assaulter): CGObjCOS_Summoned::Reset.
    virtual void Reset();                                   // 0
    virtual void Release();                                 // 214 0x4D9DE0
    // CGObjCOS_Captured::vf294 (0x4D9DF0)
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294
    virtual int DieDefault();                               // 306 GS45 (0x529EA0)
    virtual int DieInSiege();                               // 307 sub_5ECF60
    virtual int IsEnemyDefault(DWORD dwArg1) { return 1; }  // 356 (0x677A00)
    virtual int IsEnemyInSiege(DWORD dwArg1) { return 1; }  // 357 (0x677A00)
    virtual void OnTick30s() {}                             // 368 (nullsub 0x66B100)
    virtual int CheckAttackableDefault(int nArg1, int nArg2, int nArg3) { return 1; } // 394
    virtual int CheckAttackableInSiege(int nArg1, int nArg2, int nArg3) { return 1; } // 395
    // CGObjCOS_Captured::vf401 (0x4D9F60): as CGObjCOS_Summoned's with kind 3.
    virtual int FollowOwner();                              // 401
};

C_ASSERT(sizeof(CGObjCOS_Captured) == 0x1CE0);
