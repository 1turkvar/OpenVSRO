#include "GameServer/GSkillObject.h"

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/GameMath.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GObjFactory.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/ReferenceData.h"

CChunkAllocatorST<CGSkillObject> g_SkillObjectPool(NULL, 0, 500, "CGSkillObject");

std::vector<void*> g_vecSkillCells;

// The blocks of a skill action: the attack of slot 212 uses +0x1C / +0x20, the buff of
// ApplyTo +0x14 / +0x18 (+0xC 1).
static inline BYTE*& SkillAction_Block(CSkillAction* pAction, int nOffset)
{
    return *(BYTE**)((BYTE*)pAction + nOffset);
}

// The targets of the target block (+0x3C).
typedef std::vector<SKILLOBJ_TARGET> SkillTargetVector;

static inline SkillTargetVector& SkillTargetBlock_GetTargets(BYTE* pBlock)
{
    return *(SkillTargetVector*)(pBlock + 0x3C);
}

// The radius of the area as the original loads it (an unsigned DWORD).
static inline double SkillArea_GetRadius(const SKILL_AREA* pArea)
{
    return (double)pArea->dwRadius;
}

// The distance between two objects (Region_GetOffset of pTarget seen from pObj).
static inline float GObj_GetDistance(CGObj* pObj, CGObj* pTarget)
{
    float vOffset[3];
    Region_GetOffset(vOffset, &pTarget->m_WorldContext.m_fX, &pObj->m_WorldContext.m_fX,
                     &pObj->m_WorldContext.m_wRegionID, &pTarget->m_WorldContext.m_wRegionID);
    return Vec3_Length(vOffset);
}

static inline BOOL GObj_IsRegionNear(CGObj* pObj, CGObj* pTarget)
{
    return Region_IsNear(&pObj->m_WorldContext.m_wRegionID,
                         &pTarget->m_WorldContext.m_wRegionID);
}

void SkillCells_Reserve()
{
    g_vecSkillCells.reserve(16);
}

// ---------------------------------------------------------------------------------------------
// CGSkillObject

CGSkillObject::CGSkillObject()
{
    m_byLifeState = 0;
    m_by171 = 0;
    ResetFields();
    m_pLifeState = &m_byLifeState;
}

CGSkillObject::~CGSkillObject()
{
}

void CGSkillObject::ResetFields()
{
    m_pAction = NULL;
    m_dwSkillID = 0;
    m_pSkill = NULL;
    m_dwLastUpdate = 0;
    m_dwPartyID = 0;
    m_byLifeState = 0;
    m_by171 = 0;
    m_dwLastFire = 0;
    m_dwCasterID = 0;
    m_byMode = 0;
}

void CGSkillObject::Reset()
{
    CGObj::Reset();
    ResetFields();
    m_Link.Link();
}

void CGSkillObject::vf213(CGObj** ppObj)
{
    if (!*ppObj)
        return;
    if ((*ppObj)->m_by140)
    {
        (*ppObj)->m_by140 = 0;
        (*ppObj)->Release();
        g_SkillObjectPool.Free((CGSkillObject*)*ppObj);
        *ppObj = NULL;
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
                  "CGSkillObject");
        BSAssertFail();
        *ppObj = NULL;
    }
}

// sub_48C950 (sub_489DE0, TypeID 5-2): a skill object from the pool, Reset (slot 0) and taken
// (+0x140).
CGObj* GObjPool_New5_2()
{
    CGSkillObject* pObj = g_SkillObjectPool.Alloc();
    pObj->Reset();
    pObj->m_by140 = 1;
    return pObj;
}

// CGSkillObject::vf212 (0x48CCC0)
BOOL CGSkillObject::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                               DWORD dwArg4, DWORD dwArg5)
{
    if (!CGObj::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5))
        return FALSE;
    const SKILLOBJ_SPAWN* pSpawn = (const SKILLOBJ_SPAWN*)dwArg5;
    m_dwSkillID = pSpawn->dwSkillID;
    m_dwCreateTime = GetTickCount();

    // sub_46C1F0: find in the skill map +0x888, NULL for an unknown ID.
    const CReferenceData::RefSkillMap& skills =
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapSkill;
    CReferenceData::RefSkillMap::const_iterator it = skills.find(m_dwSkillID);
    m_pSkill = it == skills.end() ? NULL : (CSkillData*)it->second;
    if (!m_pSkill)
        return FALSE;

    m_dwCasterID = GObj_Cast(pSpawn->pCaster)->m_dwGameID;
    if (SkillData_GetTrapTargets(m_pSkill))
    {
        m_byMode = SKILLOBJ_MODE_TRAP;
    }
    else if (SkillData_589D20(m_pSkill))
    {
        m_byMode = SKILLOBJ_MODE_ATTACK;
        m_pAction = SkillAction_New();
        SkillAction_Block(m_pAction, 0x1C) = SkillTargetBlock_New();
        SkillAction_Block(m_pAction, 0x20) = SkillParamBlock_New();
    }
    else
    {
        m_byMode = SKILLOBJ_MODE_BUFF;
    }

    // The place of the caster twice (its WORD +0x0A is not copied in the original).
    GOBJ_PLACE place = *(GOBJ_PLACE*)&GObj_Cast(pSpawn->pCaster)->m_WorldContext.m_dw08;
    if (!EnterWorld(dwWorldLayer, place, place, 0.0f, 1))
        return FALSE;
    if (GObj_Cast(pSpawn->pCaster)->IsPC())
        m_dwPartyID = GObjPC_GetPartyID(GObj_Cast(pSpawn->pCaster));
    return TRUE;
}

// CGSkillObject::vf214 (0x48CB90)
void CGSkillObject::Release()
{
    if (m_pAction)
    {
        SkillAction_Delete(&m_pAction);
        m_pAction = NULL;
    }
    for (std::set<DWORD>::iterator it = m_setTarget.begin(); it != m_setTarget.end(); ++it)
    {
        CGObjChar* pTarget = Game_FindObjectByID(*it);
        if (pTarget)
        {
            void* pBuff = SkillBlock_FindBuff(GObjChar_GetSkillBlock(pTarget),
                                              SkillData_GetID(m_pSkill), 0);
            if (pBuff)
                Buff_End(pBuff, 1);
        }
    }
    m_setTarget.clear();
    m_byLifeState = 0;
    m_by171 = 0;
    m_Link.Unlink();
    CGObj::Release();
}

// CGSkillObject::vf294 (0x48CE60)
void CGSkillObject::WriteToStream(CByteStream* pStream, int nMode)
{
    m_pRecord->Write(pStream, nMode);
    pStream->Write<WORD>(0x54);
    pStream->Write<DWORD>(m_dwSkillID);
    vf293(pStream, nMode);
}

// CGSkillObject::vf211 (0x48CEA0)
void CGSkillObject::Update(float fElapsed)
{
    CGObjChar* pCaster = Game_FindObjectByID(m_dwCasterID);
    const DWORD* pdwDuration = pCaster ? SkillData_GetDuration(m_pSkill) : NULL;
    if (!pCaster || (pdwDuration && GetTickCount() - m_dwCreateTime > *pdwDuration) ||
        GObj_Cast(pCaster)->GetLifeState() == 2 || GObj_Cast(pCaster)->GetLifeState() == 3)
    {
        SetLifeState(3, 0xFF, 0.0f);
        return;
    }

    if ((GObj_Cast(pCaster)->vf250() || GObj_Cast(pCaster)->vf252()) &&
        GObjChar_Slot405(pCaster) == 1)
    {
        // The caster cannot keep the object up: the buffs of the targets end.
        if (!m_setTarget.empty())
        {
            for (std::set<DWORD>::iterator it = m_setTarget.begin(); it != m_setTarget.end();
                 ++it)
            {
                CGObjChar* pTarget = Game_FindObjectByID(*it);
                if (pTarget)
                {
                    void* pBuff = SkillBlock_FindBuff(GObjChar_GetSkillBlock(pTarget),
                                                      SkillData_GetID(m_pSkill), 0);
                    if (pBuff)
                        Buff_End(pBuff, 1);
                }
            }
            m_setTarget.clear();
        }
        return;
    }

    if (GetTickCount() - m_dwLastUpdate < 300)
        return;
    m_dwLastUpdate = GetTickCount();

    if (m_byMode == SKILLOBJ_MODE_BUFF)
    {
        // The targets that left the radius lose the buff; the ones without it are dropped.
        std::set<DWORD>::iterator it = m_setTarget.begin();
        while (it != m_setTarget.end())
        {
            CGObjChar* pTarget = Game_FindObjectByID(*it);
            if (pTarget && GObj_Cast(pTarget)->IsChar())
            {
                // BUG(GS-410): a target whose region is not next to the object's counts as in
                // range, so it keeps the buff however far away it is.
                bool bOut = false;
                if (GObj_IsRegionNear(this, GObj_Cast(pTarget)))
                {
                    double fDistance = GObj_GetDistance(this, GObj_Cast(pTarget));
                    bOut = SkillArea_GetRadius(SkillData_GetArea(m_pSkill)) < fDistance;
                }
                void* pBuff = SkillBlock_FindBuff(GObjChar_GetSkillBlock(pTarget),
                                                  SkillData_GetID(m_pSkill), 0);
                if (bOut)
                {
                    if (pBuff)
                        Buff_End(pBuff, 1);
                }
                else if (pBuff)
                {
                    ++it;
                    continue;
                }
            }
            m_setTarget.erase(it++);
        }
    }

    SkillCells_Reserve();
    double fRadius = SkillArea_GetRadius(SkillData_GetArea(m_pSkill));
    Map_CollectCells(&g_vecSkillCells, (const GOBJ_PLACE*)&m_WorldContext.m_dw08,
                     (const DWORD*)&m_WorldContext.m_wWorldID, (float)fRadius);

    // The party flag is cleared for good by the first object that is not in the caster's
    // relation the flags ask for (the original keeps it in one local for the whole search).
    BOOL bParty = (SkillData_GetArea(m_pSkill)->dwFlags & SKILL_AREA_PARTY) != 0;
    BOOL bContinue = TRUE;
    for (DWORD i = 0; i < g_vecSkillCells.size(); ++i)
    {
        void* pCell = g_vecSkillCells[i];
        if (!pCell)
            continue;
        if (!bContinue)
            break;

        GObjUserMap::iterator itChar;
        GObjUserMap::iterator itObj;
        DWORD dwChars;
        DWORD dwObjs;
        itChar = *RegionCell_GetChars(this, pCell, &itChar, &dwChars);
        itObj = *RegionCell_GetObjects(this, pCell, &itObj, &dwObjs);

        for (DWORD n = 0; n < dwChars; ++n, ++itChar)
        {
            if (!bContinue)
                break;
            BOOL bRelA = FALSE;     // sub_5A1AD0
            BOOL bRelB = FALSE;     // sub_5A1B70
            BOOL bRelC = FALSE;     // sub_5A1BB0
            CGObjChar* pObj = (CGObjChar*)itChar->second;
            if (GObj_Cast(pObj)->GetLifeState() == 2)
                continue;

            const SKILL_AREA* pArea = SkillData_GetArea(m_pSkill);
            BOOL bApply = FALSE;
            if (pObj == pCaster && (pArea->dwFlags & SKILL_AREA_CASTER))
            {
                bApply = TRUE;
            }
            else if (bParty)
            {
                if (SkillData_589D20(m_pSkill))
                {
                    bRelA = SkillBlock_5A1AD0(GObjChar_GetSkillBlock(pCaster), pObj);
                    if (bRelA)
                    {
                        if (SkillData_GetArea(m_pSkill)->dwFlags & SKILL_AREA_08)
                            goto test_party;
                        bRelA = FALSE;
                        bParty = FALSE;
                    }
                }
                bRelB = SkillBlock_5A1B70(pObj, GObjChar_GetSkillBlock(pCaster));
                if (bRelB && !(SkillData_GetArea(m_pSkill)->dwFlags & SKILL_AREA_04))
                {
                    bParty = FALSE;
                    bApply = bRelA || bRelC;
                }
                else
                {
            test_party:
                    bApply = bParty || bRelB || bRelA || bRelC;
                }
            }
            else
            {
                if ((pArea->dwFlags & SKILL_AREA_08) && SkillData_589D20(m_pSkill))
                {
                    bRelA = SkillBlock_5A1AD0(GObjChar_GetSkillBlock(pCaster), pObj);
                    if (bRelA)
                        bApply = TRUE;
                }
                if (!bApply)
                {
                    if (SkillData_GetArea(m_pSkill)->dwFlags & SKILL_AREA_04)
                        bRelB = SkillBlock_5A1B70(pObj, GObjChar_GetSkillBlock(pCaster));
                    if (SkillData_GetArea(m_pSkill)->dwFlags & SKILL_AREA_20)
                        bRelC = SkillBlock_5A1BB0(GObjChar_GetSkillBlock(pCaster), pObj);
                    bApply = bRelB || bRelA || bRelC;
                }
            }

            if (bApply && GObj_IsRegionNear(this, GObj_Cast(pObj)))
            {
                double fDistance = GObj_GetDistance(this, GObj_Cast(pObj));
                if (SkillArea_GetRadius(SkillData_GetArea(m_pSkill)) > fDistance)
                    bContinue = ApplyTo(pObj);
            }
        }

        if (!bContinue || !(SkillData_GetArea(m_pSkill)->dwFlags & SKILL_AREA_OBJECTS))
            continue;
        for (DWORD n = 0; n < dwObjs; ++n, ++itObj)
        {
            if (!bContinue)
                break;
            CGObj* pObj = itObj->second;
            if (!pObj->IsChar() || pObj->GetLifeState() == 2)
                continue;
            CGObjChar* pTarget = (CGObjChar*)itObj->second;
            BOOL bApply;
            bool bOut;
            if (SkillData_589D20(m_pSkill) && GObjChar_Slot355(pCaster, pTarget, 1))
            {
                // The original calls slot 10 of a caster that is no player and drops the result.
                if (!GObj_Cast(pCaster)->IsPC())
                    GObj_Cast(pCaster)->IsMonster();
                bApply = GObjChar_Slot393(pCaster, pTarget, 1, &bOut);
            }
            else if (SkillData_Get3D0(m_pSkill))
            {
                bApply = GObj_Cast(pTarget)->IsMonster();
            }
            else
            {
                continue;
            }
            if (bApply && GObj_IsRegionNear(this, GObj_Cast(pTarget)))
            {
                double fDistance = GObj_GetDistance(this, GObj_Cast(pTarget));
                if (SkillArea_GetRadius(SkillData_GetArea(m_pSkill)) > fDistance)
                    bContinue = ApplyTo(pTarget);
            }
        }
    }

    if (m_byMode == SKILLOBJ_MODE_ATTACK)
        FireAttack();
}

// sub_48D690
BOOL CGSkillObject::ApplyTo(CGObjChar* pTarget)
{
    switch (m_byMode)
    {
    case SKILLOBJ_MODE_TRAP:
        if (GObj_Cast(pTarget)->IsMonster())
        {
            for (int i = 0; i < 12; i += 4)
            {
                const DWORD* pTrap = SkillData_GetTrapTargets(m_pSkill);
                DWORD dwRefObjID = *(const DWORD*)((const BYTE*)pTrap + i + 4);
                if (!dwRefObjID)
                    break;
                if (GObj_Cast(pTarget)->GetRefObjID() != dwRefObjID)
                    continue;
                const BYTE* p188 = GObjMonster_Get188(pTarget);
                if (!p188)
                    continue;
                DWORD dwOwner = *(const DWORD*)(p188 + 0xBC);
                if (dwOwner && dwOwner != m_dwCasterID)
                    continue;
                CGObjChar* pCaster = Game_FindObjectByID(m_dwCasterID);
                if (!pCaster)
                    continue;
                GObj_Cast(pCaster)->RaiseEvent2(0x1D, m_dwGameID, pTarget);
                SetLifeState(3, 0xFF, 0.0f);
                return FALSE;
            }
        }
        break;

    case SKILLOBJ_MODE_ATTACK:
    {
        if (SkillData_Get28C(m_pSkill))
        {
            CGObjChar* pCaster = Game_FindObjectByID(m_dwCasterID);
            if (pCaster)
                SkillAttack_58CB70(pCaster, SkillAction_Block(m_pAction, 0x1C), m_pSkill,
                                   SkillData_Get28C(m_pSkill), 0);
        }
        DWORD dwMax = SkillData_GetArea(m_pSkill)->dwMaxCount;
        SkillTargetVector& vec = SkillTargetBlock_GetTargets(SkillAction_Block(m_pAction, 0x1C));
        if (!dwMax || vec.size() < dwMax)
        {
            SKILLOBJ_TARGET target;
            target.dwGameID = GObj_Cast(pTarget)->m_dwGameID;
            target.by04 = 0;
            target.by05 = 100;
            vec.push_back(target);
        }
        break;
    }

    case SKILLOBJ_MODE_BUFF:
    {
        DWORD dwMax = SkillData_GetArea(m_pSkill)->dwMaxCount;
        if (dwMax && m_setTarget.size() >= dwMax)
            break;
        BYTE* pBlock = GObjChar_GetSkillBlock(pTarget);
        if (SkillBlock_FindBuff(pBlock, m_dwSkillID, 0) ||
            SkillBlock_HasOverlap(pBlock, SkillData_GetOverlap(m_pSkill)))
        {
            break;
        }
        CSkillAction* pAction = SkillAction_New();
        *(DWORD*)((BYTE*)pAction + 0xC) = 1;
        SkillAction_Block(pAction, 0x14) = SkillTargetBlock_New();
        SkillAction_Block(pAction, 0x18) = SkillParamBlock_New();
        BYTE* pTargets = SkillAction_Block(pAction, 0x14);
        pTargets[0xC] = 0;
        *(DWORD*)(pTargets + 0x14) = 0;
        *(DWORD*)(pTargets + 0x10) = 0;
        *(DWORD*)(pTargets + 8) = SkillData_GetID(m_pSkill);
        BYTE* pParams = SkillAction_Block(pAction, 0x18);
        *(const CSkillData**)(pParams + 8) = m_pSkill;
        *(DWORD*)(pParams + 0x10) = 0;
        *(DWORD*)(pParams + 0x14) = 0;
        pParams[0x18] = 0;
        pParams[0x20] = 2;
        if (SkillData_Get324(m_pSkill))
        {
            *(DWORD*)(pParams + 0x70) = SkillData_5A9DF0(m_pSkill);
            SkillBlock_5A09F0(pBlock, m_pSkill, pTarget, *(DWORD*)(pParams + 0x70));
        }
        SkillBlock_AddAction(pBlock, pAction);
        DWORD dwGameID = GObj_Cast(pTarget)->m_dwGameID;
        if (m_setTarget.find(dwGameID) != m_setTarget.end())
            BSAssertFail();
        m_setTarget.insert(GObj_Cast(pTarget)->m_dwGameID);
        break;
    }
    }
    return SkillData_GetOneShot(m_pSkill) == 0;
}

// sub_48D9B0
void CGSkillObject::FireAttack()
{
    BYTE* pTargets = SkillAction_Block(m_pAction, 0x1C);
    SkillTargetVector& vec = SkillTargetBlock_GetTargets(pTargets);
    if (vec.empty())
        return;
    CGObjChar* pCaster = Game_FindObjectByID(m_dwCasterID);
    if (pCaster)
    {
        const DWORD* pdwInterval = SkillData_GetInterval(m_pSkill);
        if (pdwInterval)
        {
            if (GetTickCount() - m_dwLastFire < *pdwInterval)
                goto clear;
            m_dwLastFire = GetTickCount();
        }
        pTargets[0xC] = 0;
        *(DWORD*)(pTargets + 0x10) = 0;
        *(DWORD*)(pTargets + 0x14) = 0;
        *(DWORD*)(pTargets + 8) = SkillData_GetID(m_pSkill);
        BYTE* pParams = SkillAction_Block(m_pAction, 0x20);
        *(const CSkillData**)(pParams + 8) = m_pSkill;
        *(DWORD*)(pParams + 0x10) = 0;
        *(DWORD*)(pParams + 0x14) = 0;
        pParams[0x18] = 0;
        SkillAttack_58E5F0(pCaster, pTargets, pParams);
        SkillAttack_593800(pParams, pCaster, pTargets);
        if (SkillData_GetOneShot(m_pSkill))
        {
            SkillBlock_59B2A0(GObjChar_GetSkillBlock(pCaster), m_dwGameID,
                              *(DWORD*)(pParams + 0x50));
            SetLifeState(3, 0xFF, 0.0f);
        }
        else
        {
            SkillBlock_59B220(GObjChar_GetSkillBlock(pCaster), *(DWORD*)(pParams + 0x50),
                              m_pSkill);
        }
    }
clear:
    vec.erase(vec.begin(), vec.end());
}
