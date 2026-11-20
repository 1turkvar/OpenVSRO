#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>

#include "GameServer/GObjChar.h"

// ---------------------------------------------------------------------------------------------
// Provided by GS29: CGObjNPC (vftable 0xAEE43C, 400 slots; runtime class 0xADEB54, 0x1CD8 bytes,
// base CGObjChar). Only what the GS30 files use, offsets from the binary; GS29's GObjNPC.h
// replaces this header. The bodies of slots 169, 170, 311, 398 and 399 are GS30's
// (GObjNPCSlots.cpp).

class CGItem;

// The damage one attacker did to the NPC (the value of the map +0x1CA0, node +0x10).
struct GOBJ_NPC_DAMAGE
{
    DWORD   dwAttackerID;   // +0 the game ID of the attacker
    DWORD   dwDamage;       // +4
};

typedef std::map<DWORD, GOBJ_NPC_DAMAGE> NPCDamageMap;

// One argument of a chat by proxy (CGObjNPC slot 170; 0x28 bytes).
struct GOBJ_PROXY_CHAT_ARG
{
    DWORD       dwKind;     // +00 0 .. 7
    DWORD       dwValue;    // +04 DWORD (0, 1), WORD (2, 3) or BYTE (4, 5)
    DWORD       dwValue2;   // +08 kind 6
    std::string strValue;   // +0C kind 7
};

C_ASSERT(sizeof(GOBJ_PROXY_CHAT_ARG) == 0x28);

class CGObjNPC : public CGObjChar
{
public:
    // CGObjNPC::ctor (0x4C3440) / CGObjNPC::dtor (0x4C3560): GS29.
    CGObjNPC();
    virtual ~CGObjNPC();

    // sub_4C3600 (slot 0): CGObjChar's, then +0x1CAC and +0x1CCC cleared (GS29).
    virtual void Reset();                                   // 0
    // sub_4C48D0 (GS30): the text said by the NPC (0x3026 kind 13).
    virtual BOOL ChattingByProxy(DWORD dwText);             // 169
    // sub_4C4940 (GS30): the text with its arguments (0x3026 kind 15).
    virtual BOOL ChattingByProxyArg(DWORD dwText, DWORD dwArgs); // 170
    // CGObjNPC::vf212 (0x4C36A0, GS29): CGObjChar's, then the skill block (sub_59A9D0).
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212
    // CGObjNPC::vf214 (0x4C3620, GS29)
    virtual void Release();                                 // 214
    // CGObjNPC::vf294 (0x4C3CB0, GS29)
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294
    // CGObjNPC::vf310 (0x4C3E00, GS29)
    virtual void WriteVitalInfo(BYTE byMode, CMsg* pMsg);   // 310
    // CGObjNPC::vf311 (0x4C42F0, GS30): the death of the NPC.
    virtual void OnDeath(DWORD dwArg1);                     // 311
    // CGObjNPC::vf333 / vf346 / vf362 (0x4C0D90 / 0x4C3730 / 0x4C3E70): GS29.
    virtual int vf333(DWORD dwArg1);                        // 333
    virtual void LoadRefParams(DWORD dwArg1);               // 346
    virtual void RegenerateHPMP();                          // 362
    // ReturnConst_0_5 (0x559000): may the item of the inventory drop for the killer.
    virtual int CanDropItem(CGObjChar* pKiller, CGItem* pItem) { return 0; } // 397
    // CGObjNPC::vf398 (0x4C3F60, GS30): the inventory drops at the NPC; 1 when an item went.
    virtual int DropItems(CGObjChar* pKiller);              // 398
    // CGObjNPC::vf399 (0x4C44A0, GS30): the experience of the damage map goes to the players
    // and parties; the character of the biggest damage share.
    virtual CGObjChar* DistributeExp(DWORD dwArg);          // 399

public:
    NPCDamageMap    m_mapDamage;        // +1CA0 slot 399
    BYTE            m_by1CAC;           // +1CAC
    BYTE            m_pad1CAD[3];       // +1CAD
    std::string     m_str1CB0;          // +1CB0
    BYTE            m_by1CCC;           // +1CCC
    BYTE            m_abLifeState[6];   // +1CCD m_pLifeState points here
    BYTE            m_pad1CD3[5];       // +1CD3
};

C_ASSERT(FIELD_OFFSET(CGObjNPC, m_mapDamage) == 0x1CA0);
C_ASSERT(FIELD_OFFSET(CGObjNPC, m_str1CB0) == 0x1CB0);
C_ASSERT(FIELD_OFFSET(CGObjNPC, m_abLifeState) == 0x1CCD);
C_ASSERT(sizeof(CGObjNPC) == 0x1CD8);
