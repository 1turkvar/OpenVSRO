#include "Condition_SkillCodeName.h"

#include "CICharactorView.h"   // CICharactor + the foreign visual-apply members / effect manager

// 0xA950A0: resolve a wide code name to a numeric id (scans the global name maps 0x110AB28 / 0x110AB2C /
// 0x110ABC8, with a numeric fallback). Free __cdecl; owner unresolved in the index, so the sub_ name is
// kept. The second argument is an optional "found" out-pointer; the condition parsers pass null.
extern int __cdecl sub_A950A0(const wchar_t* pName, int* pFound);   // 0xA950A0

// 0x4E8070
CharacterVisualChange::Condition_SkillCodeName::Condition_SkillCodeName()
{
    m_value        = 3;
    m_dwFlag       = 0;
    m_dwVisualId   = 0;
    m_dwSkillId    = 0;
    m_dwResourceId = 0;
}

// 0x4E85D0 (vftable slot 2)
bool CharacterVisualChange::Condition_SkillCodeName::MatchesCondition(const Condition* pOther)
{
    if (!Condition::MatchesCondition(pOther))
        return false;
    return m_dwSkillId == static_cast<const Condition_SkillCodeName*>(pOther)->m_dwSkillId;
}

// 0x4EB5D0 (vftable slot 3)
bool CharacterVisualChange::Condition_SkillCodeName::LoadArguments(
    const LVector<int>::Type* pInts, const LVector<LWString>::Type* pTokens)
{
    if (pInts->size() < 2)
        return false;
    if (pTokens->size() < 2)
        return false;

    if ((*pInts)[0] != 0)
        m_dwFlag = 1;

    const int nVisualId = (*pInts)[1];
    if (nVisualId != 0)
        m_dwVisualId = nVisualId;

    const LWString& strSkill = (*pTokens)[0];
    if (!strSkill.empty())
        m_dwSkillId = sub_A950A0(strSkill.c_str(), 0);

    const LWString& strResource = (*pTokens)[1];
    if (!strResource.empty())
        m_dwResourceId = sub_A950A0(strResource.c_str(), 0);

    return m_dwSkillId != 0;   // quirk: succeeds only when the skill code name resolved
}

// 0x4E92F0 (vftable slot 4)
int CharacterVisualChange::Condition_SkillCodeName::EvaluatePrimary(CICharactor* pChar)
{
    if (!pChar)
        return 0;
    if (m_dwVisualId)
    {
        CICharactor_AddVisualFlags(pChar, 1);
        pChar->dwVisualId = m_dwVisualId;
    }
    ApplyVisualResource(pChar, m_dwResourceId);
    return 1;
}

// 0x4E8E20 (vftable slot 5)
int CharacterVisualChange::Condition_SkillCodeName::EvaluateSecondary(CICharactor* pChar)
{
    if (!pChar)
        return 0;
    if (m_dwFlag == 1)
    {
        SCharVisual* pVisual = pChar->pVisual;
        if (pVisual && pVisual->pModel)
            pVisual->pModel->vfptr->Slot19(pVisual->pModel);   // model visual-reset, slot 19 (+0x4C)
    }
    if (m_dwVisualId)
    {
        CICharactor_ToggleVisualFlags(pChar, 1);
        pChar->dwVisualId = 0;
    }
    RemoveVisualResource(pChar, m_dwResourceId);
    return 1;
}

// 0x4E8600 (static)
int CharacterVisualChange::Condition_SkillCodeName::RemoveVisualResource(CICharactor* pChar, int nResourceId)
{
    if (!pChar || !nResourceId)
        return 0;
    sub_9CD2B0(pChar, nResourceId);   // CICharactor member (this = char)
    return 1;
}

// 0x4E8E90 (static)
int CharacterVisualChange::Condition_SkillCodeName::ApplyVisualResource(CICharactor* pChar, int nResourceId)
{
    if (!pChar)
        return 0;
    if (!nResourceId)
        return 0;
    SEffectManagerView* pMgr = g_pfnGetEffectMgr();   // 0x110A820: global effect manager accessor
    if (!pMgr)
        return 0;
    sub_A54020(pMgr, 0, pChar, nResourceId, 0, 0, 0);   // effect-manager member (this = mgr)
    sub_9CD050(pChar, pMgr);                            // CICharactor member (this = char)
    return 1;
}
