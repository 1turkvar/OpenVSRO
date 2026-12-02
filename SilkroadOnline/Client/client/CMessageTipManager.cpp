#include "CMessageTipManager.h"

#include <stdlib.h>   // rand
#include <utility>    // std::make_pair

// --- Foreign dependencies (owners not yet ported; typed views / externs, address in a comment) ---

// The client's global message-tip record map, owned by the global-data aggregate
// (CGlobalDataManager +0x44C, reached through the accessor 0x8CB910). Records are owned there; this
// manager only borrows the pointers, so it never deletes a value.
extern CMessageTipManager::EligibleMap g_mapMessageTipData;   // 0xEEDF08 + 0x44C

// The local player object pointer the interface keeps for the active character. Foreign class; only
// the two fields the tip filter needs are named, the rest is padding to reach the real offsets.
struct SLocalPlayerView
{
    void** vftable;             // +000  slot 31 (+0x7C) returns the char-info sub-object
    BYTE   _pad[0x868 - 4];     // +004
    BYTE   byCharLevel;         // +868  character level
};
extern SLocalPlayerView* g_pLocalPlayer;   // 0xEEF5EC (dword_EEF5EC)

// Player vtable slot 31: returns the sub-object that carries the character-info record.
typedef void* (__thiscall* PlayerGetCharInfoObjFn)(SLocalPlayerView* player);

// Char-info record returned by 0x93F630; only the race/type byte the filter compares is named.
struct SCharInfoRecord
{
    BYTE _pad[0x9C];            // +000
    BYTE byCharType;            // +9C  race/type (3 = all; compared against the tip's byColumn3)
};
// 0x93F630 (free, __stdcall): maps the sub-object to its char-info record (chains 0x93F370 / 0x971210).
extern SCharInfoRecord* __stdcall sub_93F630(void* pCharInfoObj);

CMessageTipManager::CMessageTipManager()
    : m_bFilterBuilt(0)
{
    // m_strTip and m_mapEligible default-construct empty; m_byPlayerLevel / m_byPlayerType stay
    // uninitialised, matching the original ctor (0x814390).
}

CMessageTipManager::~CMessageTipManager()
{
    // m_mapEligible clears (its nodes only, values are borrowed) and m_strTip frees its buffer,
    // both inline in the original dtor (0x8142F0).
}

const LWString& CMessageTipManager::GetRandomText()
{
    if (!m_bFilterBuilt)
    {
        if (!g_pLocalPlayer)
        {
            m_strTip.assign(L"", 0);
            return m_strTip;
        }
        InitializePlayerFilter();
    }

    DWORD nCount = static_cast<DWORD>(m_mapEligible.size());
    if (nCount == 0)
    {
        m_strTip.assign(L"", 0);
        return m_strTip;
    }

    DWORD key = static_cast<DWORD>(rand()) % nCount;
    EligibleMap::iterator it = m_mapEligible.find(key);   // the key is always present (0..n-1)
    m_strTip.assign(it->second->GetData()->strTextStrID, 0, LWString::npos);
    return m_strTip;
}

void CMessageTipManager::InitializePlayerFilter()
{
    m_bFilterBuilt = 1;
    m_byPlayerLevel = g_pLocalPlayer->byCharLevel;

    PlayerGetCharInfoObjFn pGetCharInfoObj =
        reinterpret_cast<PlayerGetCharInfoObjFn>(g_pLocalPlayer->vftable[31]);
    void* pCharInfoObj = pGetCharInfoObj(g_pLocalPlayer);
    m_byPlayerType = sub_93F630(pCharInfoObj)->byCharType;

    BuildEligibleEntries();
}

void CMessageTipManager::BuildEligibleEntries()
{
    DWORD ordinal = 0;
    for (EligibleMap::iterator it = g_mapMessageTipData.begin();
         it != g_mapMessageTipData.end(); ++it)
    {
        CMessageTipData* pData = it->second;
        SMessageTipRecord* pRecord = pData->GetData();

        if ((pRecord->byColumn3 == 3 || pRecord->byColumn3 == m_byPlayerType)
            && m_byPlayerLevel >= pRecord->byColumn4
            && m_byPlayerLevel <= pRecord->byColumn5)
        {
            m_mapEligible.insert(std::make_pair(ordinal, pData));
            ++ordinal;
        }
    }
    // The original never clears m_mapEligible first; it only runs once, guarded by m_bFilterBuilt.
}
