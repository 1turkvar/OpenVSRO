#pragma once

#include <winsock2.h>
#include <windows.h>
#include <set>

#include "BSLib/ChunkAllocator.h"
#include "BSNet/Session.h"
#include "GameServer/GObj.h"

class CGSkillObject;

// GSkillObject.cpp: the skill object (an object in the world that carries a skill, e.g. an area
// effect), its pool and its class link. GObjPool_New5_2 (GObjFactory.h) is defined here.

// The skill objects are linked in CClassLink<CGSkillObject> (0xC825D8 .. 0xC825EC); its Unlink
// (sub_48DCD0) asserts a list without a head.
template <>
struct CClassLinkTraits<CGSkillObject>
{
    enum { bAssertHead = 1 };
};

// ---------------------------------------------------------------------------------------------
// CGSkillObject (vftable 0xAE8804, 300 slots; CBase at +4 with vftable 0xAE8CB8, the runtime
// class of CGObj; 0x190 bytes). Slot 48 returns 1 (0x5ECFD0). Slots 211 (0x48CEA0), 212
// (0x48CCC0), 214 (0x48CB90), 294 (0x48CE60) and the deleting destructor (CBase slot 1,
// 0x48F300 / sub_48EB80) belong to GS21.

class CGSkillObject : public CGObj
{
public:
    // sub_48C9F0 (pool block constructor of sub_48E860): the life state block is +0x170.
    CGSkillObject();
    // sub_48CAE0
    virtual ~CGSkillObject();

    // CGSkillObject::vf00 (0x48CB70): CGObj::Reset, the fields, then linked.
    virtual void Reset();                                   // 0
    virtual int vf048() { return 1; }                       // 48 (0x5ECFD0)
    // Provided by GS21: slots 211 (0x48CEA0), 212 (0x48CCC0), 214 (0x48CB90), 294 (0x48CE60).
    virtual void Update(float fElapsed);                    // 211
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212
    // CGSkillObject::vf213 (0x48C990): back to the pool when taken (+0x140), else logged.
    virtual void vf213(CGObj** ppObj);                      // 213
    virtual void Release();                                 // 214
    virtual void SetID64(__int64 nID64) {}                  // 223 (nullsub 0x9371F0)
    virtual __int64 GetID64() { return 0; }                 // 224 (0x52DB70)
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294

    // sub_48CAA0 (object in eax)
    void ResetFields();

public:
    CClassLink<CGSkillObject>   m_Link;         // +14C
    DWORD                       m_dw15C;        // +15C
    DWORD                       m_dw160;        // +160 the skill data (GS21)
    DWORD                       m_dw164;        // +164
    DWORD                       m_dw168;        // +168
    DWORD                       m_dw16C;        // +16C not reset
    BYTE                        m_abyLifeState[2]; // +170 CGObj +0x30 points here
    BYTE                        m_pad172[2];    // +172
    DWORD                       m_dw174;        // +174
    DWORD                       m_dw178;        // +178
    BYTE                        m_by17C;        // +17C
    BYTE                        m_pad17D[3];    // +17D
    DWORD                       m_dw180;        // +180
    std::set<DWORD>             m_set184;       // +184 game IDs (slot 211)

    // 0xCCEE70 (constructor sub_48DEB0, 500 per block, "CGSkillObject"; GS21): the pointer to
    // member of a class with two bases is 8 bytes, so the members sit 4 bytes later than in
    // the other pools.
    static CChunkAllocatorST<CGSkillObject> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGSkillObject, m_Link) == 0x14C);
C_ASSERT(FIELD_OFFSET(CGSkillObject, m_abyLifeState) == 0x170);
C_ASSERT(FIELD_OFFSET(CGSkillObject, m_dw180) == 0x180);
C_ASSERT(FIELD_OFFSET(CGSkillObject, m_set184) == 0x184);
C_ASSERT(sizeof(CGSkillObject) == 0x190);
