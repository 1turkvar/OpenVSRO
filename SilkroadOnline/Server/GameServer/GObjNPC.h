#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>

#include "GameServer/GObjChar.h"

class CByteStream;
class CCmdSource;
class CMsg;

// GObjNPC.cpp: the non-player character (CGObjNPC), the base of the monsters (CGObjMob), the
// NPC NPCs (CGObjNPCNPC), the COS (CGObjCOS) and the siege objects (CGObjSiegeObject /
// CGObjSiegeStruct): the parameters of its reference object, the spawn stream, the regeneration
// of HP / MP and the optional name / available interactions / special kind of the spawn
// stream.

// The bits of the spawn flags +0x1CAC (written by WriteToStream).
enum
{
    GOBJNPC_FLAG_NAME           = 0x01,     // SetCharName: the name +0x1CB0 follows
    GOBJNPC_FLAG_INTERACTION    = 0x02,     // AddAvailableInteraction: the interactions follow
    GOBJNPC_FLAG_SPECIAL        = 0x04,     // a special kind +0x1CCC (CGObjMob: 1 pandora box,
                                            // 2 a summoned monster)
};

// The entries of the map +0x1CA0 (the node value is 0xC bytes: the key at +0x0C, these at +0x10 /
// +0x14). Read by CGObjNPC::vf399 (GS30): a game ID and a value (non-zero: in use).
struct GOBJNPC_ENTRY
{
    DWORD   dwGameID;           // +0 (node +0x10)
    DWORD   dwValue;            // +4 (node +0x14)
};

typedef std::map<DWORD, GOBJNPC_ENTRY> GObjNPCEntryMap;

// The block slot 333 fills (0x34 bytes; the reference object at +0, the rest cleared).
struct GOBJNPC_INFO333
{
    void*   pRefObj;            // +00 the reference object of the record
    BYTE    by04;               // +04
    BYTE    by05;               // +05
    BYTE    pad06[2];           // +06
    float   f08;                // +08
    float   f0C;                // +0C
    DWORD   adw10[9];           // +10 .. +30
};

C_ASSERT(sizeof(GOBJNPC_INFO333) == 0x34);

// ---------------------------------------------------------------------------------------------
// CGObjNPC (vftable 0xAEE43C, 400 slots; CBase at +4 with vftable 0xAEEA80): runtime class
// 0xADEB54 ("CGObjNPC", 0x1CD8 bytes, no factory, base CGObjChar 0xADEB7C). Slots 213, 223 and
// 224 stay pure. The bodies of slots 169, 170, 311, 398 and 399 are of GS30 (0x4C3F60 ..), of
// slots 317 / 318 of GS45 (0x52A940 / 0x52D770).
//
// Members (by offset):
//   +1CA0 GObjNPCEntryMap m_mapEntry (0xC, ctor sub_4C4BE0 / dtor sub_4C3510 of GS30)
//   +1CAC BYTE m_byNPCFlags (GOBJNPC_FLAG_*), +1CAD pad
//   +1CB0 std::string m_strName (0x1C; slot 88)
//   +1CCC BYTE m_bySpecialKind (with GOBJNPC_FLAG_SPECIAL)
//   +1CCD BYTE m_abLifeState[6] (CGObj +0x30 points here), +1CD3 pad, sizeof 0x1CD8.
// New slots: 397 vf397 (0 here, 0x559000), 398 vf398 (GS30), 399 vf399 (GS30).

class CGObjNPC : public CGObjChar
{
    BS_DECLARE_RUNTIME_CLASS(CGObjNPC)                  // CBase slot 0 (0x4C3430)

public:
    // CGObjNPC::ctor (0x4C3440, __stdcall): the map, the name, the life state block (+0x30).
    CGObjNPC();
    // CGObjNPC::dtor (0x4C3560; deleting CGObjNPC::vf01 0x4C5D40, GS30)
    virtual ~CGObjNPC();

    // sub_4C3600 (slot 0): CGObjChar::Reset, the flags and the special kind cleared.
    virtual void Reset();                                   // 0
    // CGObjNPC::vf88 (0x4C3F20): the name of the spawn stream.
    virtual BOOL SetCharName(const char* pszName);          // 88
    // CGObjNPC::vf89 (0x4C3F50): the interactions go into the spawn stream.
    virtual int AddAvailableInteraction(DWORD dwArg1);      // 89
    // Provided by GS30: sub_4C48D0 / sub_4C4940.
    virtual BOOL ChattingByProxy(DWORD dwArg1);             // 169
    virtual BOOL ChattingByProxyArg(DWORD dwArg1, DWORD dwArg2); // 170
    // CGObjNPC::vf212 (0x4C36A0): CGObjChar::Initialize, then the skill block (sub_59A9D0).
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212
    // CGObjNPC::vf214 (0x4C3620)
    virtual void Release();                                 // 214
    // 0x9856E0 (ReturnConst_1_5)
    virtual int CanChangeRegion(DWORD dwArg1, DWORD dwArg2) { return 1; } // 220
    // CGObjNPC::vf294 (0x4C3CB0): the spawn stream (nMode 2 only).
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294
    // CGObjNPC::vf308 (0x4C36F0)
    virtual BOOL SetCmdSource(CCmdSource* pSource);         // 308
    // CGObjNPC::vf310 (0x4C3E00): bit 1 never goes out.
    virtual void WriteVitalInfo(BYTE byMode, CMsg* pMsg);   // 310
    // Provided by GS30: CGObjNPC::vf311 (0x4C42F0).
    virtual void OnDeath(DWORD dwArg1);                     // 311
    // Provided by GS45: CGObjNPC::vf317 (0x52A940) / vf318 (0x52D770).
    virtual int TakeDamageDefault(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5); // 317
    virtual int TakeDamageInSiege(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5); // 318
    // CGObjNPC::vf333 (0x4C0D90): pOut is a GOBJNPC_INFO333; returns pOut.
    virtual int vf333(DWORD dwArg1);                        // 333
    // CGObjNPC::vf346 (0x4C3730): the parameters of the reference object (RefObjChar).
    virtual void LoadRefParams(DWORD dwArg1);               // 346
    // CGObjNPC::vf362 (0x4C3E70): 1.6 % of the max HP / MP while alive and standing.
    virtual void RegenerateHPMP();                          // 362

    // 0x559000 (ReturnConst_0_5)
    virtual BOOL vf397(CGObjChar* pChar, DWORD dwArg2) { return 0; } // 397
    // Provided by GS30: CGObjNPC::vf398 (0x4C3F60; CGObjMob::vf398 and CGObjCOS::vf398 call it)
    // and CGObjNPC::vf399 (0x4C44A0).
    virtual int vf398(CGObjChar* pChar);                    // 398
    virtual int vf399(DWORD dwArg1);                        // 399

public:
    GObjNPCEntryMap     m_mapEntry;             // +1CA0
    BYTE                m_byNPCFlags;           // +1CAC GOBJNPC_FLAG_*
    BYTE                m_pad1CAD[3];           // +1CAD
    std::string         m_strName;              // +1CB0 slot 88
    BYTE                m_bySpecialKind;        // +1CCC
    BYTE                m_abLifeState[6];       // +1CCD (CGObj +0x30)
    BYTE                m_pad1CD3[5];           // +1CD3
};

C_ASSERT(FIELD_OFFSET(CGObjNPC, m_mapEntry) == 0x1CA0);
C_ASSERT(FIELD_OFFSET(CGObjNPC, m_byNPCFlags) == 0x1CAC);
C_ASSERT(FIELD_OFFSET(CGObjNPC, m_strName) == 0x1CB0);
C_ASSERT(FIELD_OFFSET(CGObjNPC, m_bySpecialKind) == 0x1CCC);
C_ASSERT(FIELD_OFFSET(CGObjNPC, m_abLifeState) == 0x1CCD);
C_ASSERT(sizeof(CGObjNPC) == 0x1CD8);

// ---------------------------------------------------------------------------------------------
// Provided by other parts: what GObjNPC.cpp calls.

// GS62: sub_59A9D0 (__stdcall block, character): the skill block of a new character (FALSE:
// the character cannot be initialised).
BOOL SkillBlock_Init(CGCharSkillBlock* pBlock, CGObjChar* pChar);
// The AI part: slot 15 (+0x3C) of the command source of an NPC (AI::CTactics::vf15 0x53F4D0;
// CCmdSource itself has 12 slots).
void CmdSource_Slot15(CCmdSource* pSource);
