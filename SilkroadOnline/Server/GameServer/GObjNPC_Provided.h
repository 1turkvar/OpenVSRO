#pragma once

#include <winsock2.h>
#include <windows.h>

#include "GameServer/GObjChar.h"

class CByteStream;
class CMsg;

// ---------------------------------------------------------------------------------------------
// Provided by GS29 / GS30: CGObjNPC (vftable 0xAEE43C, 400 slots; CBase part vftable_4
// 0xAEEA80; runtime class 0xADEB54 "CGObjNPC", 0x1CD8 bytes, base CGObjChar). Only what the COS
// classes (GObjCOS.h) call or need to be instantiable is declared here; the owner of CGObjNPC
// replaces this header (GObjCOS.h includes it).

class CGObjNPC : public CGObjChar
{
    BS_DECLARE_RUNTIME_CLASS(CGObjNPC)                  // CBase slot 0 (0x4C3430)

public:
    // CGObjNPC::ctor (0x4C3440, __stdcall)
    CGObjNPC();
    // CGObjNPC::dtor (0x4C3560)
    virtual ~CGObjNPC();

    virtual void Reset();                                   // 0 (sub_4C3600)
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212 (0x4C36A0)
    virtual void Release();                                 // 214 (0x4C3620)
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294 (0x4C3CB0)
    virtual void WriteVitalInfo(BYTE byMode, CMsg* pMsg);   // 310 (0x4C3E00)
    virtual void OnDeath(DWORD dwArg1);                     // 311 (0x4C42F0)
    virtual int vf333(DWORD dwArg1);                        // 333
    virtual void LoadRefParams(DWORD dwArg1);               // 346 (0x4C3730)
    virtual void RegenerateHPMP();                          // 362
    // New slots of CGObjNPC
    virtual int vf397(DWORD dwArg1, DWORD dwArg2) { return 0; } // 397 (ReturnConst_0_5 0x559000)
    // 0x4C3F60: the drop of a killed NPC (the killer, "_QT_" / "MOB_RM_ROC" objects).
    virtual int vf398(CGObjChar* pKiller);                  // 398
    // 0x4C44A0: the experience of the attackers (the damage map +0x1CA0).
    virtual void vf399(DWORD dwArg1);                       // 399

public:
    BYTE                m_ab1CA0[0x38];     // +1CA0 (+1CA0 damage map, +1CB0 a std::string,
                                            //        +1CCD the life state block of +0x30)
};

C_ASSERT(sizeof(CGObjNPC) == 0x1CD8);
