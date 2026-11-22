#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/GObjCOS_Summoned.h"

// GObjCOS_Follower.cpp: CGObjCOS_Follower, a follower of a player (TypeID 1-2-3-7).

// ---------------------------------------------------------------------------------------------
// CGObjCOS_Follower (403 slots; runtime class 0xADEA98 "CGObjCOS_Follower", base
// CGObjCOS_Summoned): pool 0xCD3960, getter GObjPool_New1_2_3_7 (sub_4D9FE0).

class CGObjCOS_Follower : public CGObjCOS_Summoned
{
    BS_DECLARE_RUNTIME_CLASS(CGObjCOS_Follower)         // CBase slot 0 (0x4D9FD0)
    GOBJCOS_DECLARE_POOL(CGObjCOS_Follower)             // 213 0x4DA020

public:
    // CGObjCOS_Follower::ctor (0x4DA080)
    CGObjCOS_Follower();
    // sub_4DA0E0 (the deleting destructors sub_4DC040 / CGObjCOS_Follower::vf01 0x4DD570)
    virtual ~CGObjCOS_Follower();

    virtual void Reset();                                   // 0 sub_4DA130
    virtual void Release();                                 // 214 0x4D9DE0
    // sub_4DA140: WriteToStreamWithOwner.
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294
    // sub_4DA380: DieAndNotifyOwner.
    virtual int DieDefault();                               // 306
    virtual int IsEnemyDefault(DWORD dwArg1) { return 1; }  // 356 (0x677A00)
    virtual void OnTick30s() {}                             // 368 (nullsub 0x66B100)
    virtual int CheckAttackableDefault(int nArg1, int nArg2, int nArg3) { return 0; } // 394
    // CGObjCOS_Follower::vf401 (0x4DA1A0): kind 3, then the body mode 2.
    virtual int FollowOwner();                              // 401
};

C_ASSERT(sizeof(CGObjCOS_Follower) == 0x1CE0);
