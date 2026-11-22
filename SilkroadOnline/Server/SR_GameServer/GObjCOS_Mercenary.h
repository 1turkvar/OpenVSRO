#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/GObjCOS_Summoned.h"

// GObjCOS_Mercenary.cpp: CGObjCOS_Mercenary, the mercenary of a player (TypeID 1-2-3-5).

// ---------------------------------------------------------------------------------------------
// CGObjCOS_Mercenary (404 slots; runtime class 0xADEA70 "CGObjCOS_Mercenary", base
// CGObjCOS_Summoned): pool 0xCD38A0, getter GObjPool_New1_2_3_5 (sub_4D9650). Slot 403 is new:
// the guild bonuses of the owner as parameters of the mercenary.

class CGObjCOS_Mercenary : public CGObjCOS_Summoned
{
    BS_DECLARE_RUNTIME_CLASS(CGObjCOS_Mercenary)        // CBase slot 0 (0x4D9640)
    GOBJCOS_DECLARE_POOL(CGObjCOS_Mercenary)            // 213 0x4D9690

public:
    // CGObjCOS_Mercenary::ctor (0x4D96F0)
    CGObjCOS_Mercenary();
    // sub_4D9750 (the deleting destructors sub_4DBF80 / CGObjCOS_Mercenary::vf01 0x4DD560)
    virtual ~CGObjCOS_Mercenary();

    // CGObjCOS_Mercenary::vf212 (0x4D97A0): CGObjCOS::Initialize with slot 403 (0) at the end.
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212
    // j_j_j_CGObjNPC::vf214 (0x4D9DE0, the four summoned classes): CGObjCOS_Summoned::Release.
    virtual void Release();                                 // 214
    // CGObjCOS_Mercenary::vf294 (0x4D99F0)
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294
    virtual int DieDefault();                               // 306 GS45 (0x529ED0)
    virtual int DieInSiege();                               // 307 GS45 (0x52D080)
    virtual int IsEnemyDefault(DWORD dwArg1);               // 356 GS45 (0x529AA0)
    virtual int IsEnemyInSiege(DWORD dwArg1);               // 357 GS45 (0x52CAC0)
    // CGObjCOS_Mercenary::vf368 (0x4D9BC0): the rent end of the record reached releases it.
    virtual void OnTick30s();                               // 368
    // CGObjCOS_Mercenary::vf403 (0x4D9850)
    virtual void ApplyOwnerGuildBonus(BOOL bRemoveWithout);  // 403
};

C_ASSERT(sizeof(CGObjCOS_Mercenary) == 0x1CE0);
