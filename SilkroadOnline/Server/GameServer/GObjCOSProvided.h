#pragma once

#include <winsock2.h>
#include <windows.h>

#include "GameServer/GObjChar.h"

class CByteStream;
class CInstanceObj;
class CGObjPC;

// Provisional declarations of CGObjNPC and CGObjCOS for the COS classes of GObjCOS_Summoned.h
// .. GObjCOS_Assaulter.h: only what those classes override or call. The owning parts replace
// this header by GObjNPC.h / GObjCOS.h (the includes of the COS class headers change with it).

// ---------------------------------------------------------------------------------------------
// Provided by GS29: CGObjNPC (vftable 400 slots; new slots 397 ReturnConst_0_5 0x559000, 398
// 0x4C3F60, 399 0x4C44A0). The members +0x1CA0 .. +0x1CD8 are its own (layout of GS29).

class CGObjNPC : public CGObjChar
{
public:
    CGObjNPC();
    virtual ~CGObjNPC();

    virtual void Reset();                                   // 0 sub_4C3600
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212 CGObjNPC::vf212
    virtual void Release();                                 // 214 CGObjNPC::vf214
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294 CGObjNPC::vf294

    virtual int vf397(DWORD dwArg1, DWORD dwArg2) { return 0; } // 397 ReturnConst_0_5 0x559000 (retn 8)
    virtual int vf398(DWORD dwArg1);                        // 398
    virtual int vf399(DWORD dwArg1);                        // 399

    BYTE    m_abNPC[0x38];                                  // +1CA0
};

// ---------------------------------------------------------------------------------------------
// Provided by GS32: CGObjCOS (vftable 403 slots, runtime class "CGObjCOS", sizeof 0x1CE0; new
// slots 400 sub_825E50, 401 0x4D2050, 402 0x4D1EA0). +0x1CD8 is the owner (a player), read by
// GObjCOS_GetOwner (LogBuilder.h). CGObjCOS::Initialize (slot 212, 0x4D9520) lies in the GS33
// dump and is defined in GObjCOS_Summoned.cpp.

class CGObjCOS : public CGObjNPC
{
    BS_DECLARE_RUNTIME_CLASS(CGObjCOS)                  // CBase slot 0 (0x4D1850)

public:
    CGObjCOS();                                             // CGObjCOS::ctor
    virtual ~CGObjCOS();                                    // sub_4D1960

    virtual void Reset();                                   // 0 sub_4D19B0
    // 0x4D9520 (GObjCOS_Summoned.cpp): CGObjNPC::Initialize, then the owner (+0x4C of the
    // spawn argument dwArg5), slots 346 (1) and 215.
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212
    virtual void Release();                                 // 214 j_CGObjNPC::vf214 0x4C10B0
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294 0x4D1CD0
    virtual int DieDefault();                               // 306 0x52A000
    virtual int DieInSiege();                               // 307 0x52D1B0
    virtual int IsEnemyDefault(DWORD dwArg1);               // 356 0x529AE0
    virtual int IsEnemyInSiege(DWORD dwArg1);               // 357 0x52CAD0

    // sub_825E50 (retn 4): asserted (GS32 names it UseItem(CMsg*); CGObjCOS_Pet::vf400).
    virtual void vf400(DWORD dwArg1);                       // 400
    virtual int vf401();                                    // 401 0x4D2050
    virtual int vf402(DWORD dwArg1);                        // 402 0x4D1EA0

    CGObjPC*    m_pOwner;                                   // +1CD8
    DWORD       m_dw1CDC;                                   // +1CDC
};

C_ASSERT(FIELD_OFFSET(CGObjCOS, m_pOwner) == 0x1CD8);
C_ASSERT(sizeof(CGObjCOS) == 0x1CE0);

// GS32: sub_4D1C90 (COS in esi; CGObjCOS::vf294, CGObjCOS_Captured::vf294,
// CGObjCOS_Pet::vf294): the name of the owner (slot 59 when its slot 71 gives 4, else slot 60).
const char* GObjCOS_GetOwnerName(CGObjCOS* pCOS);
