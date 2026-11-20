#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "GameServer/GObjChar.h"

class CByteStream;
class CGameWorldMgr;
class CGCharSkillBlock;
class CGuild;
class CMsg;
class CSiegeFortressMgr;

// GObjSiegeBase.h: what the siege objects (GObjSiegeObject.h) and the siege structures
// (GObjSiegeStruct.h) need from the parts they are built on.

// ---------------------------------------------------------------------------------------------
// Provided by GS29: CGObjNPC (vftable 0xAEE43C, 400 slots; CBase at +4 with vftable 0xAEEA80),
// runtime class 0xADEB54 (base CGObjChar), 0x1CD8 bytes. Only the members the siege classes use;
// the bodies are GS29's (slots 398 / 399 are in the dump of GS30). Replace this block by
// GObjNPC.h.

class CGObjNPC : public CGObjChar
{
    BS_DECLARE_RUNTIME_CLASS(CGObjNPC)                  // CBase slot 0 (0x4C3430)

public:
    // CGObjNPC::ctor (0x4C3440): the life state pointer (+0x30) to m_abLifeState.
    CGObjNPC();
    // CGObjNPC::dtor (0x4C3560)
    virtual ~CGObjNPC();

    // sub_4C3600 (slot 0): CGObjChar::Reset, the stream flags and +0x1CCC cleared.
    virtual void Reset();                                   // 0
    // CGObjNPC::vf212 (0x4C36A0): CGObjChar::Initialize, then the default skills.
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212
    // CGObjNPC::vf214 (0x4C3620)
    virtual void Release();                                 // 214
    // CGObjNPC::vf294 (0x4C3CB0): the record, slot 293, the stream flags, the name (bit 0) and
    // the available interactions (bit 1).
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294
    // CGObjNPC::vf310 (0x4C3E00)
    virtual void WriteVitalInfo(BYTE byMode, CMsg* pMsg);   // 310
    // CGObjNPC::vf333 (0x4C0D90)
    virtual int vf333(DWORD dwArg1);                        // 333
    // CGObjNPC::vf346 (0x4C3730)
    virtual void LoadRefParams(DWORD dwArg1);               // 346
    // CGObjNPC::vf362 (0x4C3E70)
    virtual void RegenerateHPMP();                          // 362
    virtual int vf397() { return 0; }                       // 397 (ReturnConst_0_5 0x559000)
    virtual unsigned int vf398(DWORD dwArg1);               // 398 0x4C3F60
    virtual int vf399(DWORD dwArg1);                        // 399 0x4C44A0

public:
    BYTE                m_ab1CA0[0x0C];     // +1CA0 a tree (sub_4C4BE0; emptied by slot 214)
    BYTE                m_byStreamFlags;    // +1CAC slot 294: bit 0 the name, bit 1 interactions
    BYTE                m_pad1CAD[3];       // +1CAD
    std::string         m_strName;          // +1CB0 slot 88 (sets bit 0)
    BYTE                m_by1CCC;           // +1CCC
    BYTE                m_abLifeState[6];   // +1CCD (CGObj +0x30 points here)
    BYTE                m_pad1CD3[5];       // +1CD3
};

C_ASSERT(FIELD_OFFSET(CGObjNPC, m_byStreamFlags) == 0x1CAC);
C_ASSERT(FIELD_OFFSET(CGObjNPC, m_strName) == 0x1CB0);
C_ASSERT(FIELD_OFFSET(CGObjNPC, m_by1CCC) == 0x1CCC);
C_ASSERT(sizeof(CGObjNPC) == 0x1CD8);

// ---------------------------------------------------------------------------------------------
// Provided by the other parts

// sub_59A9D0 (__stdcall; GS62): the default skills of the reference object (+0x260, ten) into the
// skill block of the character; FALSE on failure.
BOOL __stdcall SkillBlock_LearnDefaultSkills(CGCharSkillBlock* pBlock, CGObjChar* pChar);

// GS86, fortress ID in eax, the manager and the ID pushed:
// sub_635130: the siege object of the fortress is saved (Initialize_15, asserted without one);
// sub_635100: the siege object is removed (Initialize_14);
// sub_634F90: the structure of the RefEventStructID is saved (Initialize_22).
void SiegeFortressMgr_SaveObject(DWORD dwFortressID, CSiegeFortressMgr* pMgr, DWORD dwObjectID);
void SiegeFortressMgr_RemoveObject(DWORD dwFortressID, CSiegeFortressMgr* pMgr,
                                   DWORD dwObjectID);
void SiegeFortressMgr_SaveStruct(DWORD dwFortressID, CSiegeFortressMgr* pMgr,
                                 DWORD dwRefEventStructID);

// sub_5F86C0 (GS77, manager in ecx): the packet to the players of the game world and layer.
void GameWorldMgr_SendToWorldLayer(CGameWorldMgr* pMgr, DWORD dwWorldLayer, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Shared by both siege classes

// GObjSiegeObject.cpp: the part of CGObjNPC::WriteToStream (0x4C3CB0) after slot 293, inlined in
// slot 294 of both siege classes (the stream flags, the name, the available interactions).
void GObjSiege_WriteNPCPart(CGObjNPC* pNPC, CByteStream* pStream);
// GObjSiegeStruct.cpp:

// sub_4CEFE0 (slot 346 of CGObjSiegeObject and of CGObjSiegeStruct, one body): the parameters
// of the character from the record level and the reference object (RefObjChar), the resists as
// source values of the skill block; dwArg1 == 1 recomputes the parameters before parameter 140.
void GObjSiege_LoadRefParams(CGObjNPC* pNPC, DWORD dwArg1);
