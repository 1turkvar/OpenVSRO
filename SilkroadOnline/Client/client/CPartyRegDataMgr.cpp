#include "CPartyRegDataMgr.h"

#include <string.h>                 // memcpy

#include "EngineCommon/MemPool.h"   // CMemPool
#include "client/StringConvert.h"   // MultiToWide (0x4FC700, already ported)

// --- Foreign dependencies (owners not yet ported; typed views / externs, address in a comment) ---

// The global CPartyRegData object pool. ClearRegistrations returns each mapped registration to it.
// The inserter that calls New() lives in another module, so only Delete() is used here. Its own
// static ctor/dtor (0x97BFE0 / 0x97C000) are the pool's, not part of this class.
extern CMemPool<0x5245474441540000ui64, CPartyRegData, 100, 1> g_poolPartyRegData;   // 0xEEEB80

// 0x97C3B0 SPartyRegEntry::Reset -- owner SPartyRegEntry, a plain struct in CPartyRegData.h with no
// ported methods: zeroes the entry's raw10 bytes and clears both wide strings. Kept as a typed extern
// at its address (the index name is sub_97C3B0, owner resolved to SPartyRegEntry by the port analysis).
extern void (__thiscall* SPartyRegEntry_Reset)(SPartyRegEntry* pEntry);   // 0x97C3B0

// The local player/character singleton (sro_client dword_EEF5EC) -- the same object CMessageTipManager
// views as g_pLocalPlayer. Owner class not yet ported; only the members SetRegistration reads are
// named, the rest is padding out to the real offsets.
struct SLocalCharacter
{
    void**   vftable;                 // +000  slot 36 (+0x90) returns the stat sub-object
    BYTE     _pad004[0x110 - 0x04];   // +004
    LWString strName;                 // +110  local character name (copied into m_entry.strTitle)
};
extern SLocalCharacter* g_pLocalCharacter;   // 0xEEF5EC (dword_EEF5EC)

// Player/character vtable slot 36 (vtable +0x90): returns the character stat sub-object.
typedef void* (__thiscall* LocalCharGetStatObjFn)(SLocalCharacter* pCharacter);

// The stat sub-object slot 36 returns; only the byte at +0x9C is read (meaning unproven, likely level).
struct SLocalCharStatObj
{
    BYTE _pad000[0x9C];   // +000
    BYTE byStat9C;        // +9C
};

// CCharacterDependentData global instance (sro_client 0xEEEBD8); the CPartyRegDataMgr is its embedded
// member at +0x80. Owner not yet ported; the two tiny getters SetRegistration calls are typed externs
// at their addresses (each reads from this+0x20).
struct CCharacterDependentData;
extern CCharacterDependentData g_charDependentData;   // 0xEEEBD8 (unk_EEEBD8)
// 0x987070: the "selection valid" flag ((this+0x20)+0x0E) as a bool.
extern bool (__thiscall* CharDependentData_IsSelectionValid)(CCharacterDependentData* pData);   // 0x987070
// 0x986F50: the selected byte ((this+0x20)+0x10).
extern BYTE (__thiscall* CharDependentData_GetSelectedByte)(CCharacterDependentData* pData);    // 0x986F50

C_ASSERT(FIELD_OFFSET(SLocalCharacter, strName) == 0x110);
C_ASSERT(FIELD_OFFSET(SLocalCharStatObj, byStat9C) == 0x9C);

// 0x97E3B0
CPartyRegDataMgr::CPartyRegDataMgr()
{
    // m_entry (SPartyRegEntry) and m_mapRegistrations are built by their implicit member initializers:
    // the original's placement-new of the entry ctor (0x740A40) and the map ctor. Each LWString of the
    // entry starts empty and the map allocates its tree head node (size 0). The entry ctor also zeroes
    // raw10; ClearRegistrations() does that here immediately, so the member's uninitialised raw10 is
    // reset before anything reads it (behaviour-equivalent).
    ClearRegistrations();   // 0x97D160
}

// 0x97E2C0
CPartyRegDataMgr::~CPartyRegDataMgr()
{
    // BUG(CL-0987): the original destructor does NOT pool-delete the CPartyRegData* values still held
    // in m_mapRegistrations -- only ClearRegistrations() does -- so any registrations left at
    // destruction leak their pool items. Reproduced faithfully: this body is empty, so the implicit
    // ~m_mapRegistrations frees only its own tree nodes (never the pointed-to values) and the implicit
    // ~m_entry tidies the entry's two wide strings. Harmless in practice (the reset path calls
    // ClearRegistrations, and the global pool is freed at exit).
}

// 0x97C530
void CPartyRegDataMgr::SetRegistration(const SPartyRegPacket* pPacket)
{
    if (!pPacket)
    {
        SPartyRegEntry_Reset(&m_entry);   // 0x97C3B0: clear raw10 + both strings, keep the map
        return;
    }

    DWORD dwRegId = pPacket->dwId;
    memcpy(&m_entry.raw10[0x0], &dwRegId, sizeof(DWORD));   // +08 registration / party id
    DWORD dwZero = 0;
    memcpy(&m_entry.raw10[0x4], &dwZero, sizeof(DWORD));    // +0C always 0

    LocalCharGetStatObjFn pGetStatObj =
        reinterpret_cast<LocalCharGetStatObjFn>(g_pLocalCharacter->vftable[36]);
    SLocalCharStatObj* pStatObj = static_cast<SLocalCharStatObj*>(pGetStatObj(g_pLocalCharacter));
    m_entry.raw10[0x8] = pStatObj->byStat9C;

    if (CharDependentData_IsSelectionValid(&g_charDependentData))
        m_entry.raw10[0x9] = CharDependentData_GetSelectedByte(&g_charDependentData);
    else
        m_entry.raw10[0x9] = 1;

    m_entry.raw10[0xA] = pPacket->byte09;   // note the +8/+9 swap into raw10[0xB]/[0xA]
    m_entry.raw10[0xB] = pPacket->byte08;
    m_entry.raw10[0xC] = pPacket->byte0A;
    m_entry.raw10[0xD] = pPacket->byte0B;

    // First string = the local character's name (singleton +0x110); second = the party title text.
    // Field names (strTitle/strLeader) stay as declared in CPartyRegData.h; only the semantics differ.
    m_entry.strTitle.assign(g_pLocalCharacter->strName, 0, LWString::npos);   // 0x46ED50 wstring::assign
    MultiToWide(pPacket->strName.c_str(), &m_entry.strLeader);                // 0x4FC700
}

// 0x97D160
void CPartyRegDataMgr::ClearRegistrations()
{
    m_bReserved04 = 0;
    m_bReserved05 = 0;
    SPartyRegEntry_Reset(&m_entry);   // 0x97C3B0

    for (RegistrationMap::iterator it = m_mapRegistrations.begin();
         it != m_mapRegistrations.end(); ++it)
    {
        // Delete runs the value's virtual destructor and returns the item to the pool; the map node
        // itself stays valid (only the pointee is freed), so the walk continues safely.
        g_poolPartyRegData.Delete(it->second);
    }
    m_mapRegistrations.clear();
}
