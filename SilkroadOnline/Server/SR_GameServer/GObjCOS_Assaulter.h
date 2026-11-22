#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/GObjCOS_Summoned.h"

// GObjCOS_Assaulter.cpp: CGObjCOS_Assaulter, an assaulter of a player (TypeID 1-2-3-8).

// ---------------------------------------------------------------------------------------------
// CGObjCOS_Assaulter (403 slots; runtime class 0xADEAAC "CGObjCOS_Assaulter", base
// CGObjCOS_Summoned): pool 0xCD39C0, getter GObjPool_New1_2_3_8 (sub_4DA230).

class CGObjCOS_Assaulter : public CGObjCOS_Summoned
{
    BS_DECLARE_RUNTIME_CLASS(CGObjCOS_Assaulter)        // CBase slot 0 (0x4DA220)
    GOBJCOS_DECLARE_POOL(CGObjCOS_Assaulter)            // 213 0x4DA270

public:
    // CGObjCOS_Assaulter::ctor (0x4DA2D0)
    CGObjCOS_Assaulter();
    // sub_4DA330 (the deleting destructors sub_4DC0A0 / CGObjCOS_Assaulter::vf01 0x4DD540)
    virtual ~CGObjCOS_Assaulter();

    virtual void Reset();                                   // 0 sub_4DA130
    virtual void Release();                                 // 214 0x4D9DE0
    // sub_4DA140: WriteToStreamWithOwner.
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294
    // sub_4DA380: DieAndNotifyOwner.
    virtual int DieDefault();                               // 306
    // CGObjCOS_Assaulter::vf356 (0x4DA3B0)
    virtual int IsEnemyDefault(DWORD dwArg1);               // 356
    virtual void OnTick30s() {}                             // 368 (nullsub 0x66B100)
};

C_ASSERT(sizeof(CGObjCOS_Assaulter) == 0x1CE0);
