#include "client/CItemEffect.h"

#include "client/CICharactor.h"         // AddAttachedEntity

class CIEntity;

// --- foreign (unported) entry points ----------------------------------------------------------------
// The skill decoration factory (data-section function pointer) and the skill action starter on it.
extern CIEntity* (__cdecl* g_pfnCreateSkillDeco)();                                             // 0x110A820
extern void (__thiscall* StartSkillActionById)(CIEntity* pDeco, DWORD dwToken, CICharactor* pChar,
                                               DWORD dwEffectId, int nArg3, int nArg4, int nArg5); // 0xA54020
// The id of a code name (free; pFound is an optional out-pointer, passed NULL).
extern int ResolveNameToId(const wchar_t* pszName, int* pFound);                                // 0xA950A0

// 0x95E3D0
CItemEffect::CItemEffect()
{
}

// 0x95E360
CItemEffect::~CItemEffect()
{
}

// 0x95E450
CItemEffect* CItemEffect::GetInstance()
{
    static CItemEffect s_itemEffect;        // 0xEEEAA8 (guard bit 0xEEEB78)
    return &s_itemEffect;
}

// 0x95E230
void CItemEffect::AddByItemCodeName(const SItemEffectEntry& entry, BYTE byCategory)
{
    m_hashByItemCodeName[byCategory].insert(std::make_pair(entry.strItemCodeName, entry));
}

// 0x95D610
void CItemEffect::AddByTypeID(const SItemEffectEntry& entry, BYTE byCategory)
{
    m_mapByTypeID[byCategory].insert(std::make_pair(entry.wTypeID, entry));
}

// 0x95D950. The code-name table wins over the TypeID table.
BOOL CItemEffect::AttachEffect(BYTE byCategory, LWString strItemCodeName, WORD wTypeID, CICharactor* pCharacter)
{
    if (!pCharacter)
        return FALSE;

    SItemEffectEntry entry;
    EntriesByName::iterator itName = m_hashByItemCodeName[byCategory].find(strItemCodeName);
    if (itName != m_hashByItemCodeName[byCategory].end())
    {
        entry = itName->second;
    }
    else
    {
        EntriesByTypeID::iterator itType = m_mapByTypeID[byCategory].find(wTypeID);
        if (itType == m_mapByTypeID[byCategory].end())
            return FALSE;
        entry = itType->second;
    }

    CIEntity* pDeco = g_pfnCreateSkillDeco();
    StartSkillActionById(pDeco, 0, pCharacter, (DWORD)ResolveNameToId(entry.strEffectName.c_str(), NULL), 0, 1, 0);
    pCharacter->AddAttachedEntity(pDeco);
    return TRUE;
}
