#include "GameServer/GCharSkillBlock.h"

#include <algorithm>
#include <math.h>
#include <list>
#include <map>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "GameServer/AITactics.h"               // AI::CTactics (m_pOwner)
#include "GameServer/AQCharData.h"              // GObjPC_GetGuildID
#include "GameServer/CmdSource.h"
#include "GameServer/FleaMarket.h"              // GObj_SendToRegion
#include "GameServer/Formulae.h"                // g_pFormulae
#include "GameServer/GCharAutoCommandActor.h"   // GObjChar_GetWeaponTypeID
#include "GameServer/GameAI.h"                  // CGameAI::m_pSquadManager, AI::CSquad
#include "GameServer/GameExtern.h"              // GetSingleton_CGameAI
#include "GameServer/GameNet.h"                 // GameMsg_Alloc
#include "GameServer/GameMath.h"                // Region_GetOffset, Vec3_Length
#include "GameServer/GameServerExtern.h"        // Game_FindObjectByID
#include "GameServer/GCharAbnormalStatusMgr.h"
#include "GameServer/GObjChar.h"
#include "GameServer/GObjCOS.h"                 // SkillBlock_RemoveOwnerBuffs
#include "GameServer/GObjPC.h"                  // GObjPC_GetParty
#include "GameServer/GObjSiegeObject.h"
#include "GameServer/GObjSiegeStruct.h"
#include "GameServer/GSkillObject.h"
#include "GameServer/GStorageOPPool.h"          // GObjPC_59DEB0
#include "GameServer/SkillAction.h"             // SkillBlock_59DE00
#include "GameServer/SkillAttack.h"             // SkillAttack_ApplyAbnormalStates
#include "GameServer/SkillData.h"
#include "GameServer/SkillGlobal.h"

// GCharSkillBlock.cpp: the leaf functions of the skill block of a character (GCharSkillBlock.h
// lists the members they use).

namespace
{

typedef CGCharSkillBlock::ActionList SkillBlockList;
typedef std::map<DWORD, BYTE*> SkillBlockMap;
typedef std::map<CGItem*, DWORD> SkillItemMap;     // the mapped type is not known yet

// The block behind the BYTE* views of the free functions.
inline CGCharSkillBlock* AsBlock(BYTE* pBlock)
{
    return (CGCharSkillBlock*)pBlock;
}
inline DWORD& Data_DWORD(BYTE* p, DWORD dwOffset)
{
    return *(DWORD*)(p + dwOffset);
}
inline BYTE* Data_Ptr(BYTE* p, DWORD dwOffset)
{
    return *(BYTE**)(p + dwOffset);
}
inline const CSkillData* Actor_Skill(BYTE* pActor)
{
    return *(const CSkillData**)(pActor + 8);
}

// The argument of event 2 of the command source (a damage taken).
struct SKILL_DAMAGE_EVENT
{
    DWORD   dwSourceID;     // +00
    DWORD   dwDamage;       // +04
    DWORD   dwDamage2;      // +08
    DWORD   dw0C;           // +0C
    DWORD   dw10;           // +10
    BYTE    by14;           // +14
};

} // namespace

// sub_59AFF0
BOOL __stdcall SkillBlock_SendLinkData(BYTE* pBlock, const CSkillData* pSkill,
                                       const Skill::sLinkSkillData* pLink)
{
    CGObjChar* pOwner = AsBlock(pBlock)->m_pOwner;
    CMsg* pMsg = pOwner->AllocMsgForPeer(0xB0BE);
    const char* pszName = pLink->strName.c_str();
    pMsg->WriteBytes((const BYTE*)pSkill + 4, 4);
    pMsg->WriteBytes(&pLink->dw14, 4);
    pMsg->WriteBytes(&pLink->dw10, 4);
    *pMsg << pszName;
    return AsBlock(pBlock)->m_pOwner->SendMsgToPeer(pMsg);
}

// sub_59B300: the status' value (+0x1C) is the damage; a character with no more HP than that
// takes all of it and the flag 0x80 goes out with 0xB0BC. The binary leaves the eax of
// GObj_SendToRegion (the caller ignores it).
void SkillBlock_OnStatus24End(sGCharAbnormalStatus* pStatus, void* pBlockArg)
{
    BYTE* pBlock = (BYTE*)pBlockArg;
    BYTE byFlag = 0;
    CGObjChar* pAttacker;
    if (AsBlock(pBlock)->m_pOwner->GetCurHP() > (int)pStatus->dw1C)
    {
        pAttacker = Game_FindObjectByID(pStatus->dwCasterID);
        GObjChar_TakeDamage(AsBlock(pBlock)->m_pOwner, pAttacker, pStatus->dw1C, pStatus->dw1C, 1,
                            pStatus);
        if (GObjChar_589C60(AsBlock(pBlock)->m_pOwner))
        {
            SKILL_DAMAGE_EVENT ev;
            ev.dwDamage2 = 0;
            ev.dw0C = 0;
            ev.by14 = 0;
            ev.dw10 = 0;
            ev.dwSourceID = pStatus->dwCasterID;
            ev.dwDamage = pStatus->dw1C;
            if (GObjChar_589CC0(AsBlock(pBlock)->m_pOwner))
            {
                ev.dwDamage2 = pStatus->dw1C;
                if (pAttacker && GObj_Cast(pAttacker)->IsPC())
                {
                    SkillBlock_ShareDamageWithLink(pBlock, AsBlock(pBlock)->m_pOwner,
                                                   (int*)&ev.dwDamage2);
                }
            }
            AsBlock(pBlock)->m_pOwner->m_pCmdSource->OnEvent(2, (DWORD)&ev, 0);
        }
    }
    else
    {
        CGObjChar* pOwner = AsBlock(pBlock)->m_pOwner;
        int nHP2 = pOwner->GetCurHP();
        int nHP = pOwner->GetCurHP();
        pAttacker = Game_FindObjectByID(pStatus->dwCasterID);
        GObjChar_TakeDamage(AsBlock(pBlock)->m_pOwner, pAttacker, nHP, nHP2, 1, pStatus);
        byFlag = 0x80;
    }

    CMsg* pMsg = GameMsg_Alloc(0xB0BC);
    DWORD dwValue = (WORD)pStatus->dw1C;
    DWORD dwGameID = GObj_Cast(AsBlock(pBlock)->m_pOwner)->m_dwGameID;
    BYTE byKind = 4;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&byFlag, 1);
    pMsg->WriteBytes(&dwGameID, 4);
    pMsg->WriteBytes(&dwValue, 2);
    GObj_SendToRegion(AsBlock(pBlock)->m_pOwner, pMsg);
}

// sub_59DB10 (block in edi): the bytes 0 .. 2 of dwOverlap (0, 29 and 35 skipped) against the
// overlap bits of the block and against the overlap bytes (Action_Overlap, the first 'ovl2'
// value) of the skill being cast.
BOOL SkillBlock_HasOverlap(BYTE* pBlock, DWORD dwOverlap)
{
    DWORD dwCastOverlap = 0;
    DWORD dwCastOverlap2 = 0;
    BYTE* pCasting = (BYTE*)AsBlock(pBlock)->m_pCasting;
    if (pCasting)
    {
        BYTE* pActor = Data_Ptr(pCasting, 0x18);
        if (pActor && Actor_Skill(pActor))
        {
            const CSkillData* pSkill =
                Actor_Skill(Data_Ptr((BYTE*)AsBlock(pBlock)->m_pCasting, 0x18));
            dwCastOverlap = SkillData_GetOverlap(pSkill);
            if (SkillData_Ptr(pSkill, SKILLPTR_ovl2))
                dwCastOverlap2 = *SkillData_Ptr(Actor_Skill(pActor), SKILLPTR_ovl2);
        }
    }
    for (int nShift = 0; nShift < 24; nShift += 8)
    {
        BYTE byOverlap = (BYTE)(dwOverlap >> nShift);
        if (!byOverlap || byOverlap == 29 || byOverlap == 35)
            continue;
        const unsigned __int64* pBits = AsBlock(pBlock)->m_aqwOverlap;
        if (pBits[byOverlap >> 6] & ((unsigned __int64)1 << (byOverlap & 0x3F)))
            return TRUE;
        if (!dwCastOverlap && !dwCastOverlap2)
            continue;
        for (int n = 0; n < 24; n += 8)
        {
            if ((BYTE)(dwCastOverlap >> n) == byOverlap || (BYTE)(dwCastOverlap2 >> n) == byOverlap)
                return TRUE;
        }
    }
    return FALSE;
}

// sub_59DE00 (block in edx, value in edi, parameter block in esi): with a parameter block every
// byte 1 of dwValue sets bit 0 of the block flags (+0x1D0) and of the parameter block (+0x3C)
// while the block's bit is clear; without one the bits of dwValue leave the block flags when
// any of them is set. eax: not used by the callers.
void SkillBlock_59DE00(BYTE* pBlock, DWORD dwValue, BYTE* pParams)
{
    DWORD& dwFlags = AsBlock(pBlock)->m_dwFlags;
    if (pParams)
    {
        for (int nShift = 0; nShift < 32; nShift += 8)
        {
            BYTE by = (BYTE)(dwValue >> nShift);
            if (by && by == 1 && !(*(BYTE*)&dwFlags & 1))
            {
                Data_DWORD(pParams, 0x3C) |= 1;
                dwFlags |= 1;
            }
        }
    }
    else if (dwFlags & dwValue)
    {
        dwFlags ^= dwValue;
    }
}

// sub_59DEB0 (item in eax, block in ecx): the item leaves the 17 maps of the block. The binary
// leaves the last find / erase result in eax (the callers ignore it).
void GObjPC_59DEB0(void* pBlockArg, CGItem* pItem)
{
    BYTE* pBlock = (BYTE*)pBlockArg;
    for (int i = 0; i < 17; ++i)
    {
        SkillItemMap& map = AsBlock(pBlock)->m_aStatusResist[i].mapByItem;
        SkillItemMap::iterator it = map.find(pItem);
        if (it != map.end())
            map.erase(it);
    }
}

// sub_59E7C0
int SkillBlock_SumMap234(BYTE* pBlock)
{
    int nSum = 0;
    SkillBlockMap& map = AsBlock(pBlock)->m_mapMastery;
    for (SkillBlockMap::iterator it = map.begin(); it != map.end(); ++it)
    {
        BYTE* pEntry = it->second;
        if (pEntry[0x0C] != 3)
            nSum += Data_Ptr(pEntry, 8)[0x20];
    }
    return nSum;
}

// sub_59EF90 (block in eax, skill ID in ebx, caster in edi): the buff of the skill in state 1 or
// 2 (of the caster when dwCasterID is not 0), NULL without one.
void* SkillBlock_FindBuff(BYTE* pBlock, DWORD dwSkillID, DWORD dwCasterID)
{
    SkillBlockList& list = AsBlock(pBlock)->m_listBuff;
    for (SkillBlockList::iterator it = list.begin(); it != list.end(); ++it)
    {
        BYTE* pBuff = (BYTE*)*it;
        if (Data_DWORD(Data_Ptr(pBuff, 0x14), 8) != dwSkillID)
            continue;
        DWORD dwState = Data_DWORD(pBuff, 0x0C);
        if ((dwState == 1 || dwState == 2)
            && (!dwCasterID || Data_DWORD(Data_Ptr(pBuff, 0x18), 0x0C) == dwCasterID))
        {
            return pBuff;
        }
    }
    return NULL;
}

// sub_59EFF0 (__thiscall buff): the buff stops (+0x10 cleared) when a reason is given, without a
// skill, for a skill without 'nbuf' and when BYTE +0x20 of the actor is 1.
void Buff_End(void* pBuffArg, int nReason)
{
    BYTE* pBuff = (BYTE*)pBuffArg;
    if (nReason)
    {
        Data_DWORD(pBuff, 0x10) = 0;
        return;
    }
    BYTE* pActor = Data_Ptr(pBuff, 0x18);
    const CSkillData* pSkill = Actor_Skill(pActor);
    if (!pSkill || !SkillData_Ptr(pSkill, SKILLPTR_nbuf) || pActor[0x20] == 1)
        Data_DWORD(pBuff, 0x10) = 0;
}

// sub_59F7B0
WORD SkillBlock_DeleteItems(BYTE* pBlock, const char* pszCodeName, int nCount, DWORD dwValue)
{
    CGObj* pOwner = GObj_Cast(AsBlock(pBlock)->m_pOwner);
    if (pOwner->InquireSameItem(0, (DWORD)pszCodeName, 2, (DWORD)-1, 1) < nCount)
        return 0x7805;
    DWORD dwResult = 2;
    DWORD dwSlot = 13;
    while (nCount > 0)
    {
        int nFound = pOwner->InquireSameItem(0, (DWORD)pszCodeName, 1, dwSlot, 1);
        dwSlot = pOwner->InquireSameItem(0, (DWORD)pszCodeName, 0, dwSlot, 1);
        if (nFound < nCount)
        {
            pOwner->DelItem_EXT(0, dwSlot, nFound, (DWORD)&dwResult, 3, dwValue);
            if ((WORD)dwResult != 1)
                return 0x7803;
            nCount -= nFound;
        }
        else
        {
            pOwner->DelItem_EXT(0, dwSlot, nCount, (DWORD)&dwResult, 3, dwValue);
            if ((WORD)dwResult != 1)
                return 0x7803;
            nCount = 0;
        }
    }
    return 0x7800;
}

// sub_5A0240 (block in eax, owner pushed): every buff of the block leaves the parameters of the
// owner. The binary leaves the last result in al (the caller ignores it).
void SkillBlock_RemoveOwnerBuffs(CGCharSkillBlock* pBlockArg, CGObjChar* pOwner)
{
    SkillBlockList& list = pBlockArg->m_listBuff;
    for (SkillBlockList::iterator it = list.begin(); it != list.end(); ++it)
        pOwner->m_Param.RemoveFromAllAndNotify((DWORD)*it);
}

// sub_5A03A0: an active link without a partner link is switched off and logged. The binary
// leaves the eax of the last call in eax (the callers ignore it).
void __stdcall SkillBlock_ShareDamageWithLink(BYTE* pBlock, CGObjChar* pOwner, int* pnDamage)
{
    BYTE* pLink = (BYTE*)AsBlock(pBlock)->m_pLink;
    if (!pLink || !Data_DWORD(pLink, 0x10))
        return;
    BYTE* pPartner = Data_Ptr(Data_Ptr(pLink, 0x18), 0x68);
    if (!pPartner)
    {
        Data_DWORD((BYTE*)AsBlock(pBlock)->m_pLink, 0x10) = 0;
        LogPrintf(0x2000001, "Empty LinkSkillactor [%d]",
                  SkillData_GetID(Actor_Skill(Data_Ptr((BYTE*)AsBlock(pBlock)->m_pLink, 0x18))));
        return;
    }
    CGObjChar* pTarget = Game_FindObjectByID(Data_DWORD(pPartner, 0x0C));
    if (!pTarget)
        return;
    int nDamage = *pnDamage;
    const CSkillData* pSkill = Actor_Skill(Data_Ptr((BYTE*)AsBlock(pBlock)->m_pLink, 0x18));
    // BUG(GS-1210): neither the skill nor its 'lkag' pointer is checked (sub_5A04A0 checks both).
    DWORD dwRate = *SkillData_Ptr(pSkill, SKILLPTR_lkag);
    int nShare = (int)((double)dwRate / 100.0 * (double)nDamage);
    *pnDamage = nDamage - nShare;
    SKILL_DAMAGE_EVENT ev;
    ev.dwSourceID = GObj_Cast(pTarget)->m_dwGameID;
    ev.dwDamage2 = nShare;
    ev.dw0C = 0;
    ev.dw10 = 0;
    ev.dwDamage = 0;
    ev.by14 = 0;
    pOwner->m_pCmdSource->OnEvent(2, (DWORD)&ev, 0);
}

// sub_5A04A0: the share is amount / count of the list (a float); the two percentages of 'lkdh'
// of it are truncated by fistp and capped by its third value. The binary leaves the last result
// in al (the caller ignores it).
void SkillBlock_RecoverLinks(DWORD dwAmount, BYTE* pBlock)
{
    DWORD dwCount = (DWORD)AsBlock(pBlock)->m_listPartyLink.size();
    if (!dwCount)
        return;
    DWORD dwPer = dwAmount / dwCount;
    if (!dwPer)
        return;
    SkillBlockList& list = AsBlock(pBlock)->m_listPartyLink;
    for (SkillBlockList::iterator it = list.begin(); it != list.end(); ++it)
    {
        BYTE* pLink = (BYTE*)*it;
        if (!Data_DWORD(pLink, 0x10))
            continue;
        BYTE* pActor = Data_Ptr(pLink, 0x18);
        BYTE* pPartner = Data_Ptr(pActor, 0x68);
        if (!pPartner)
        {
            Data_DWORD(pLink, 0x10) = 0;
            LogPrintf(0x2000001, "Empty LinkSkillactor [%d]", SkillData_GetID(Actor_Skill(pActor)));
            continue;
        }
        CGObjChar* pTarget = Game_FindObjectByID(Data_DWORD(pPartner, 0x0C));
        if (!pTarget)
            continue;
        const CSkillData* pSkill = Actor_Skill(Data_Ptr(pLink, 0x18));
        const DWORD* pdwRates = pSkill ? SkillData_Ptr(pSkill, SKILLPTR_lkdh) : NULL;
        if (!pdwRates)
        {
            Data_DWORD(pLink, 0x10) = 0;
            LogPrintf(0x2000001, "Empty LinkRefSkill [%d]", Data_DWORD(Data_Ptr(pLink, 0x14), 8));
            continue;
        }
        float fPer = (float)dwPer;
        DWORD dwHP = (DWORD)(int)((double)pdwRates[0] / 100.0 * fPer);
        DWORD dwMP = (DWORD)(int)(fPer * ((double)pdwRates[1] / 100.0));
        if (dwHP >= pdwRates[2])
            dwHP = pdwRates[2];
        if (dwMP >= pdwRates[2])
            dwMP = pdwRates[2];
        pTarget->Recover(dwHP, dwMP, 0x40);
    }
}

// sub_5A1840
BYTE SkillData_IsOverlap29Or35(const CSkillData* pSkill, const CSkillData* pOther)
{
    if (!pOther || !pSkill)
        return 0;
    DWORD dwOther = SkillData_GetOverlap(pOther);
    DWORD dwOverlap = SkillData_GetOverlap(pSkill);
    for (int nShift = 0; nShift < 24; nShift += 8)
    {
        BYTE byOther = (BYTE)(dwOther >> nShift);
        BYTE by = (BYTE)(dwOverlap >> nShift);
        if (byOther == 29)
        {
            if (by == 29)
                return 1;
        }
        else if (byOther == 35)
        {
            if (by == byOther || by == 29)
                return 1;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// CGCharSkillBlock (chunk 6)

namespace
{

typedef std::vector<DWORD> SkillIDVector;
typedef std::vector<BYTE*> MasteryVector;

inline const RefSkill* Row(const CSkillData* pSkill)
{
    return reinterpret_cast<const RefSkill*>(pSkill);
}
// The level of a mastery entry of the map +0x234 (+8 the mastery: +0x1C ID, +0x20 level).
inline BYTE Mastery_Level(BYTE* pEntry)
{
    return Data_Ptr(pEntry, 8)[0x20];
}

// The predicate of the sort of sub_5A1890 (inlined into its std::sort, sub_5A8470).
struct MasteryLevelGreater
{
    bool operator()(BYTE* pLeft, BYTE* pRight) const
    {
        return Mastery_Level(pLeft) > Mastery_Level(pRight);
    }
};

} // namespace

// sub_59D760
const CSkillData* CGCharSkillBlock::FindTopSkillOfGroup(DWORD dwGroupID)
{
    SkillIDVector& vecSkill = m_vecSkillID;
    DWORD dwTopLevel = 0;
    const CSkillData* pTop = NULL;
    for (SkillIDVector::iterator it = vecSkill.begin(); it != vecSkill.end(); ++it)
    {
        const CReferenceData::RefSkillMap& skills =
            reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapSkill;
        CReferenceData::RefSkillMap::const_iterator itSkill = skills.find(*it);
        const RefSkill* pSkill = itSkill == skills.end() ? NULL : itSkill->second;
        // BUG(GS-1310): a learned skill ID the reference data does not know is read through NULL.
        if ((DWORD)pSkill->GroupID == dwGroupID && pSkill->Basic_Level > dwTopLevel)
        {
            pTop = reinterpret_cast<const CSkillData*>(pSkill);
            dwTopLevel = pSkill->Basic_Level;
        }
    }
    return pTop;
}

// sub_59E430: list::remove (sub_5A2AA0); eax is left at the end node, the callers ignore it.
void CGCharSkillBlock::RemovePartyLink(CSkillAction* pAction)
{
    m_listPartyLink.remove(pAction);
}

// sub_59E450. The early 'mov ax, error' returns leave the upper half of eax as it was (0 or the
// mastery entry); only ax is reproduced.
WORD CGCharSkillBlock::CanLearnSkill(DWORD dwSkillID)
{
    const CReferenceData::RefSkillMap& skills =
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapSkill;
    CReferenceData::RefSkillMap::const_iterator itSkill = skills.find(dwSkillID);
    const RefSkill* pSkill = itSkill == skills.end() ? NULL : itSkill->second;
    if (!pSkill)
    {
        BSAssertFail();
        return 0x3409;
    }
    CGObjChar* pOwner = m_pOwner;
    if (!GObj_Cast(pOwner)->IsPC() || !pSkill->ReqLearn_SP)
        return 0x3409;

    const int* pnMastery = &pSkill->ReqCommon_Mastery1;
    const BYTE* pbyMasteryLevel = &pSkill->ReqCommon_MasteryLevel1;
    for (int i = 0; i < 2; ++i)
    {
        if (pnMastery[i])
        {
            BYTE* pEntry = FindMastery(pnMastery[i]);
            if (!pEntry)
                return 0x3401;
            if (pbyMasteryLevel[i] > Mastery_Level(pEntry))
                return 0x3402;
        }
    }
    // The parameters (slot 65) are truncated with _ftol2 and compared signed.
    if (pSkill->ReqCommon_Str &&
        (int)(unsigned short)pSkill->ReqCommon_Str > (int)pOwner->GetParam(1))
        return 0x3403;
    if (pSkill->ReqCommon_Int &&
        (int)(unsigned short)pSkill->ReqCommon_Int > (int)pOwner->GetParam(2))
        return 0x3404;

    BYTE byRace = pSkill->ReqLearn_Race;
    if (byRace != 3 && byRace != GObj_Cast(pOwner)->m_pRecord->m_pRefObj->Country)
        return 0x3405;

    const CSkillData* pLearned = FindTopSkillOfGroup(pSkill->GroupID);
    if (pLearned)
    {
        if (Row(pLearned)->Basic_Level + 1 != pSkill->Basic_Level)
            return 0x3406;
    }
    else if (pSkill->Basic_Level != 1)
    {
        return 0x340C;
    }

    const int* pnReqSkill = &pSkill->ReqLearn_Skill1;
    const BYTE* pbyReqLevel = &pSkill->ReqLearn_SkillLevel1;
    for (int i = 0; i < 3; ++i)
    {
        if (pnReqSkill[i])
        {
            const CSkillData* pReq = FindTopSkillOfGroup(pnReqSkill[i]);
            if (!pReq)
                return 0x3406;
            if (pbyReqLevel[i] > Row(pReq)->Basic_Level)
                return 0x3407;
        }
    }
    // Unsigned compare (sbb); eax is the full 0x3400 / 0x340A here.
    CInstancePC* pRecord = (CInstancePC*)GObj_Cast(pOwner)->m_pRecord;
    if ((unsigned int)pRecord->RemainSkillPoint < (unsigned int)pSkill->ReqLearn_SP)
        return 0x340A;
    return 0x3400;
}

// sub_59E710. The binary passes ecx to slot 7 unused. 0 (the result of slot 7) for a non-player.
DWORD CGCharSkillBlock::GetBasicAttackSkillID()
{
    CGObjChar* pOwner = m_pOwner;
    BOOL bPC = GObj_Cast(pOwner)->IsPC();
    if (!bPC)
        return bPC;
    WORD wTypeID;
    return GetWeaponSkillID(*GObjChar_GetWeaponTypeID(&wTypeID, pOwner) & 0xF800);
}

// sub_59E750: al only (the upper bits of eax hold the entry or 0).
BYTE CGCharSkillBlock::GetMasteryLevel(DWORD dwMasteryID)
{
    BYTE* pEntry = FindMastery(dwMasteryID);
    if (pEntry)
        return Mastery_Level(pEntry);
    return 0;
}

// sub_59E770: 0 without the skill or its GET_MAAT parameter; a missing mastery counts as 1.
BYTE CGCharSkillBlock::GetSkillMasteryLevel(const CSkillData* pSkill)
{
    BYTE byResult = 0;
    if (pSkill && SkillData_Ptr(pSkill, SKILLPTR_GET_MAAT))
    {
        BYTE byLevel2 = 1;
        BYTE byLevel1 = 1;
        if (Row(pSkill)->ReqCommon_Mastery1)
            byLevel1 = GetMasteryLevel(Row(pSkill)->ReqCommon_Mastery1);
        if (Row(pSkill)->ReqCommon_Mastery2)
            byLevel2 = GetMasteryLevel(Row(pSkill)->ReqCommon_Mastery2);
        byResult = byLevel1;
        if (byLevel1 <= byLevel2)
            return byLevel2;
    }
    return byResult;
}

// sub_5A02A0: the up to five 'setv' parameters of the skill. eax: NULL without the skill, the
// skill without parameters, else 0 (the empty slot or the last sub_5A2940 result).
INT_PTR CGCharSkillBlock::RemoveSkillParams(const CSkillData* pSkill)
{
    if (!pSkill)
        return 0;
    const DWORD* const* ppParam = (const DWORD* const*)((const BYTE*)pSkill + SKILLPTR_setv);
    if (!ppParam[0])
        return (INT_PTR)pSkill;
    INT_PTR nResult = 0;
    for (int i = 0; i < 5; ++i)
    {
        if (!ppParam[i])
            return 0;
        nResult = SkillBlock_RemoveParam((BYTE*)&m_mapParam, ppParam[i]);
    }
    return nResult;
}

// sub_5A16C0 (CGObjChar::vf377 (1, NULL), the COS owner (2, NULL), a skill request (4, NULL)):
// every active buff (+0x18 the actor: BYTE +0x20 == 1, the skill's Basic_Activity set) whose
// 'skc' block shares a bit with byFlags, or that overlaps pOther, is ended: event 6 of its
// action handler (3: 0xB072 to the region), its parameters, its keeper entries and the action.
// The binary returns a leftover byte in al; every caller ignores it.
void CGCharSkillBlock::EndBuffsByFlags(BYTE byFlags, const CSkillData* pOther)
{
    CGObjChar* pOwner = m_pOwner;
    SkillBlockList& list = m_listBuff;
    SkillBlockList::iterator it = list.begin();
    while (it != list.end())
    {
        BYTE* pBuff = (BYTE*)*it;
        BYTE* pActor = Data_Ptr(pBuff, 0x18);
        const CSkillData* pSkill = Actor_Skill(pActor);
        if (!Row(pSkill)->Basic_Activity || pActor[0x20] != 1)
        {
            ++it;
            continue;
        }
        const BYTE* pSkc = (const BYTE*)SkillData_Ptr(pSkill, SKILLPTR_skc);
        if ((!pSkc || !(byFlags & pSkc[4])) && !SkillData_IsOverlap29Or35(pSkill, pOther))
        {
            ++it;
            continue;
        }
        if (SkillActionHandler(6, pOwner, (CSkillAction*)pBuff) == 3)
        {
            CMsg* pMsg = GameMsg_Alloc(0xB072);
            BYTE byOne = 1;
            pMsg->WriteBytes(&byOne, 1);
            pMsg->WriteBytes(Data_Ptr(pBuff, 0x18) + 0x0C, 4);
            GObj_SendToRegion(pOwner, pMsg);
        }
        RemoveSkillParams(pSkill);
        pOwner->m_Param.RemoveFromAllAndNotify((DWORD)pBuff);
        CSkillAction* pAction = (CSkillAction*)pBuff;
        SkillAction_Delete(&pAction);
        it = list.erase(it);
    }
}

// sub_5A1890 (ecx unused)
void CGCharSkillBlock::GetTopMasteries(DWORD* pdwFirst, DWORD* pdwSecond)
{
    *pdwSecond = 0;
    *pdwFirst = 0;
    MasteryVector vecMastery;
    SkillBlockMap& map = m_mapMastery;
    for (SkillBlockMap::iterator it = map.begin(); it != map.end(); ++it)
    {
        BYTE* pEntry = it->second;
        if (pEntry[0x0C] != 3 && Mastery_Level(pEntry))
            vecMastery.push_back(pEntry);
    }
    std::sort(vecMastery.begin(), vecMastery.end(), MasteryLevelGreater());
    if (vecMastery.size())
        *pdwFirst = Data_DWORD(Data_Ptr(vecMastery[0], 8), 0x1C);
    if (vecMastery.size() > 1)
        *pdwSecond = Data_DWORD(Data_Ptr(vecMastery[1], 8), 0x1C);
}

// sub_5A1A20: the roll map +0x04 (sub_599CC0) for a positive chance.
BOOL CGCharSkillBlock::Roll(int nChance, DWORD dwFlags)
{
    if (nChance > 0)
        return SkillBlock_RollMap(nChance, m_abRollMap, dwFlags);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Chunk 7

// sub_59B220
void CGCharSkillBlock::SendSkillResult(BYTE* pResult, const CSkillData* pSkill)
{
    CGObjChar* pOwner = m_pOwner;
    CMsg* pMsg = GameMsg_Alloc(0xB0BC);
    DWORD dwGameID = GObj_Cast(pOwner)->m_dwGameID;
    BYTE byKind = 2;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&dwGameID, 4);
    pMsg->WriteBytes((const BYTE*)pSkill + 4, 4);
    SkillResult_Write(pResult, pMsg);
    GObj_SendToRegion(pOwner, pMsg);
}

// sub_59B2A0
void CGCharSkillBlock::SendObjectResult(DWORD dwObjectID, BYTE* pResult)
{
    CMsg* pMsg = GameMsg_Alloc(0xB0BC);
    BYTE byKind = 3;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&dwObjectID, 4);
    SkillResult_Write(pResult, pMsg);
    GObj_SendToRegion(m_pOwner, pMsg);
}

// sub_5A09F0: the percent amounts are read through the skill's pointer again (as the original).
INT_PTR CGCharSkillBlock::ApplyHeal(const CSkillData* pSkill, CGObjChar* pChar, BYTE* pHeal)
{
    CGObjChar* pOwner = m_pOwner;
    const DWORD* pdwHeal = SkillData_Ptr(pSkill, SKILLPTR_heal);
    int nHP = (int)pdwHeal[0];
    int nMP = (int)pdwHeal[2];
    if (pdwHeal[1])
    {
        nHP = (int)((double)pOwner->GetMaxHP()
                    * ((double)SkillData_Ptr(pSkill, SKILLPTR_heal)[1] / 100.0));
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_heal)[3])
    {
        DWORD dwMP = SkillData_Ptr(pSkill, SKILLPTR_heal)[3] * (DWORD)pOwner->GetMaxMP();
        nMP = (int)((double)dwMP / 100.0);
    }
    int nTotalHP = (int)((pOwner->m_Param.GetValue(170) / 100.0 + 1.0) * (double)nHP);
    int nTotalMP = (int)((pOwner->m_Param.GetValue(171) / 100.0 + 1.0) * (double)nMP);
    if (SkillData_Ptr(pSkill, SKILLPTR_mwhh))
    {
        if (!g_pFormulae)
            BSAssertFail();
        nTotalHP += g_pFormulae->CalcWeaponMagValue(pChar, *SkillData_Ptr(pSkill, SKILLPTR_mwhh));
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_mwmh))
    {
        if (!g_pFormulae)
            BSAssertFail();
        nTotalMP += g_pFormulae->CalcWeaponMagValue(pChar, *SkillData_Ptr(pSkill, SKILLPTR_mwmh));
    }
    if (pHeal)
    {
        *(int*)(pHeal + 0x0C) = nTotalHP;
        *(int*)(pHeal + 0x10) = nTotalMP;
        return (INT_PTR)pHeal;
    }
    pOwner->Recover(nTotalHP, nTotalMP, 0x40);
    INT_PTR nResult = GObj_Cast(pChar)->IsPC();
    if (nResult)
        return OnHeal(pChar, pSkill, nTotalMP + nTotalHP);
    return nResult;
}

// sub_5A1AD0: the slot 10 / slot 11 results are not used.
int CGCharSkillBlock::IsAttackableTarget(CGObjChar* pChar)
{
    CGObjChar* pOwner = m_pOwner;
    if (!pOwner->IsEnemy((int)(DWORD_PTR)pChar, 0))
        return 0;
    DWORD dwOut = 0;
    int nResult;
    if (GObj_Cast(pOwner)->IsPC())
    {
        nResult = pOwner->CheckAttackable((int)(DWORD_PTR)pChar, 3, (int)(DWORD_PTR)&dwOut);
    }
    else
    {
        GObj_Cast(pOwner)->IsMonster();
        nResult = pOwner->CheckAttackable((int)(DWORD_PTR)pChar, 1, (int)(DWORD_PTR)&dwOut);
    }
    if (nResult)
    {
        if (GObj_Cast(pChar)->IsPC())
        {
            if (pChar->IsRiding())
                return 0;
        }
        else
        {
            GObj_Cast(pChar)->IsCOS();
        }
    }
    return nResult;
}

// sub_5A1B70: the party pointers (+0x1CB8) are tested before the IDs are compared.
BOOL CGCharSkillBlock::IsPartyMember(CGObjChar* pChar)
{
    CGObjChar* pOwner = m_pOwner;
    if (!GObj_Cast(pOwner)->IsPC())
        return FALSE;
    // BUG(GS-1331): pChar need not be a player; its +0x1CB8 is read as a party all the same.
    if (!GObjPC_GetParty(pOwner) || !GObjPC_GetParty(pChar))
        return FALSE;
    DWORD dwPartyID = GObjPC_GetPartyID(GObj_Cast(pOwner));
    return dwPartyID == GObjPC_GetPartyID(GObj_Cast(pChar));
}

// sub_5A1BB0
BOOL CGCharSkillBlock::IsOwnGuildSiegeObject(CGObjChar* pChar)
{
    CGObjChar* pOwner = m_pOwner;
    DWORD dwGuildID;
    if (GObj_Cast(pOwner)->IsSiegeObjectType2())
    {
        dwGuildID = ((CGObjSiegeObject*)pOwner)->GetOwnerGuildID();
    }
    else
    {
        if (!GObj_Cast(pOwner)->IsSiegeStructType4())
            return FALSE;
        dwGuildID = ((CGObjSiegeStruct*)pOwner)->GetOwnerGuildID();
    }
    if (dwGuildID && dwGuildID == GObjPC_GetGuildID((CGObjPC*)pChar))
        return TRUE;
    return FALSE;
}

// ---------------------------------------------------------------------------------------------
// Chunk 7b: the resistances against the abnormal states (sub_590680 reads them)

// sub_599740
DWORD SKILL_STATUS_RESIST_ENTRY::GetTopValue()
{
    if (mapValue.empty())
        return 0;
    std::multimap<DWORD, DWORD>::iterator it = mapValue.end();
    --it;
    return it->first;
}

// sub_5999E0
void SKILL_STATUS_RESIST::Query(int* pnItemSum, int* pnLevel, int* pnValue)
{
    int nSum = 0;
    *pnValue = 0;
    *pnLevel = 0;
    *pnItemSum = 0;
    if (!mapByLevel.empty())
    {
        std::map<DWORD, SKILL_STATUS_RESIST_ENTRY*>::iterator it = mapByLevel.end();
        --it;
        *pnLevel = (int)it->first;
        it = mapByLevel.end();
        --it;
        *pnValue = (int)it->second->GetTopValue();
    }
    for (std::map<CGItem*, DWORD>::iterator it = mapByItem.begin(); it != mapByItem.end(); ++it)
        nSum += it->second;
    *pnItemSum = nSum;
}

// sub_59DE50
void CGCharSkillBlock::GetStatusResist(int nIndex, int* pnLevel, int* pnValue, int* pnItemSum)
{
    m_aStatusResist[nIndex].Query(pnItemSum, pnLevel, pnValue);
}

// ---------------------------------------------------------------------------------------------
// Chunk 7c: the buffs of a hit character that answer the hit.

namespace
{

typedef std::list<Skill::sTargetHitResult*> SkillHitList;
typedef std::list<BYTE*> PartyMemberList;

// The roll kinds (top byte of the flags of CGCharSkillBlock::Roll).
const DWORD SKILL_ROLL_DAMAGE_RETURN    = 70 << 24;     // 'dmgr'
const DWORD SKILL_ROLL_BUFF_BREAK       = 75 << 24;     // the buffs +0x2D4 ('skc')
// The radius of 'lkdd' around the block's character (X / Z).
const double SKILL_PARTY_SPLIT_RANGE    = 1000.0;
// 'dgmp': one point of damage is 1.5 MP.
const double SKILL_DAMAGE_TO_MP_RATE    = 1.5;

inline GOBJ_PLACE* Obj_Place(CGObj* pObj)
{
    return (GOBJ_PLACE*)((BYTE*)pObj + 0x7C);
}
inline GOBJ_PLACE* Char_Place(CGObjChar* pChar)
{
    return Obj_Place(GObj_Cast(pChar));
}
inline const CSkillData* Buff_Skill(BYTE* pBuff)
{
    return Actor_Skill(Data_Ptr(pBuff, 0x18));
}

// The distance from pFrom to pTo as the binary computes it for 'dmgr' / 'bldr': Vec3_Length of
// Region_GetOffset, the places +0x84 / +0x88 read directly.
float Char_Distance(CGObjChar* pTo, CGObjChar* pFrom)
{
    GOBJ_PLACE* pToPlace = Char_Place(pTo);
    GOBJ_PLACE* pFromPlace = Char_Place(pFrom);
    float vOffset[3];
    Region_GetOffset(vOffset, &pToPlace->x, &pFromPlace->x, &pFromPlace->wRegionID,
                     &pToPlace->wRegionID);
    return Vec3_Length(vOffset);
}

// A damage return block of a hit: the attacking skill, who takes the damage, who passes it on.
Skill::sDamageReturnData* NewDamageReturn(const CSkillData* pSkill, DWORD dwTargetID,
                                          DWORD dwSourceID)
{
    Skill::sDamageReturnData* pData = SkillDamageReturnData_New();
    pData->dwSkillID = SkillData_GetID(pSkill);
    pData->dwTargetID = dwTargetID;
    pData->dwSourceID = dwSourceID;
    return pData;
}

// One amount more for a damage return block.
inline void AddReturnedDamage(Skill::sDamageReturnData* pData, DWORD dwDamage)
{
    pData->dwDamage += dwDamage;
    pData->listDamage.push_back(dwDamage);
}

// 'dmgr' / 'bldr': [2] / [1] percent of the magical / physical damage go back to the attacker
// (the damage of the hit stays as it is). The conversions are the binary's 64-bit truncations.
void ReturnDamage(Skill::sTargetHitResult* pHit, Skill::sSingleHitResult* pSingle,
                  const DWORD* pValue, CGObjChar* pAttacker, const CSkillData* pSkill,
                  CGObjChar* pOwner)
{
    int nMag = (int)(__int64)((double)pValue[2] / 100.0 * (double)pSingle->dwMagDamage);
    int nPhy = (int)(__int64)((double)pValue[1] / 100.0 * (double)pSingle->dwPhyDamage);
    DWORD dwReturn = (DWORD)(nPhy + nMag);
    if (!dwReturn)
        return;
    if (!pHit->pDamageReturn)
    {
        pHit->pDamageReturn = NewDamageReturn(pSkill, GObj_Cast(pAttacker)->m_dwGameID,
                                              GObj_Cast(pOwner)->m_dwGameID);
    }
    AddReturnedDamage(pHit->pDamageReturn, dwReturn);
}

} // namespace

// sub_5A0B80
void CGCharSkillBlock::ApplyDefenderBuffs(CGObjChar* pAttacker, const CSkillData* pSkill,
                                          Skill::sTargetHitResult* pHit,
                                          Skill::sSingleHitResult* pSingle, BOOL bBlocked)
{
    CGObjChar* pOwner = m_pOwner;
    if (pSingle->dwDamage && (pSingle->dwPhyDamage || pSingle->dwMagDamage))
    {
        // 'dmgr': the active buff +0x204, else +0x208; a roll (kind 70) on [0], range [3].
        BYTE* pReturnBuff = (BYTE*)m_pDamageReturnBuff;
        if (!pReturnBuff || Data_DWORD(pReturnBuff, 0x10) != 1)
            pReturnBuff = (BYTE*)m_pDamageReturnBuff2;
        if (pReturnBuff && !GObj_Cast(pAttacker)->IsSiegeStruct())
        {
            const CSkillData* pBuffSkill = Buff_Skill(pReturnBuff);
            if (Region_IsNear(&Char_Place(pAttacker)->wRegionID, &Char_Place(pOwner)->wRegionID))
            {
                const DWORD* pDmgr = SkillData_Ptr(pBuffSkill, SKILLPTR_dmgr);
                float fDistance = Char_Distance(pOwner, pAttacker);
                if ((double)pDmgr[3] > fDistance
                    && Roll((int)pDmgr[0], SKILL_ROLL_DAMAGE_RETURN))
                {
                    ReturnDamage(pHit, pSingle, SkillData_Ptr(pBuffSkill, SKILLPTR_dmgr),
                                 pAttacker, pSkill, pOwner);
                }
            }
        }

        // 'bldr' (a blocked hit only; such a hit goes on only with this buff): no roll, range [0].
        BYTE* pBladeBuff = (BYTE*)m_pBlockReturnBuff;
        if (pBladeBuff && bBlocked)
        {
            const CSkillData* pBuffSkill = Buff_Skill(pBladeBuff);
            if (Region_IsNear(&Char_Place(pAttacker)->wRegionID, &Char_Place(pOwner)->wRegionID))
            {
                float fDistance = Char_Distance(pOwner, pAttacker);
                const DWORD* pBldr = SkillData_Ptr(pBuffSkill, SKILLPTR_bldr);
                if ((double)pBldr[0] > fDistance)
                    ReturnDamage(pHit, pSingle, pBldr, pAttacker, pSkill, pOwner);
            }
        }

        // 'lkdr': the links of the character pass a share to their partners.
        SkillBlockList& links = m_listLink;
        if (!links.empty())
        {
            for (SkillBlockList::iterator it = links.begin(); it != links.end(); ++it)
            {
                BYTE* pLink = (BYTE*)*it;
                if (!Data_DWORD(pLink, 0x10))
                    continue;
                BYTE* pActor = Data_Ptr(pLink, 0x18);
                BYTE* pPartnerLink = Data_Ptr(pActor, 0x68);
                if (!pPartnerLink)
                {
                    Data_DWORD(pLink, 0x10) = 0;
                    LogPrintf(0x2000001, "Empty LinkSkillactor [%d]",
                              SkillData_GetID(Actor_Skill(pActor)));
                    continue;
                }
                const CSkillData* pLinkSkill = Actor_Skill(pActor);
                CGObjChar* pPartner = Game_FindObjectByID(Data_DWORD(pPartnerLink, 0x0C));
                if (!pPartner)
                    continue;
                int nPhy = 0;
                int nMag = 0;
                int nShare;
                const DWORD* pLkdr = SkillData_Ptr(pLinkSkill, SKILLPTR_lkdr);
                DWORD dwRate = pLkdr[1];
                if (dwRate == 100)
                {
                    nShare = (int)pSingle->dwDamage;
                }
                else
                {
                    // [0]: 4 physical / 8 magical, each with bit 1 or 2.
                    DWORD dwFlags = pLkdr[0];
                    if ((dwFlags & 4) && (dwFlags & 1))
                        nPhy = (int)((double)dwRate / 100.0 * (double)pSingle->dwPhyDamage);
                    if ((dwFlags & 4) && (dwFlags & 2))
                        nPhy = (int)((double)dwRate / 100.0 * (double)pSingle->dwPhyDamage);
                    if ((dwFlags & 8) && (dwFlags & 1))
                        nMag = (int)((double)dwRate / 100.0 * (double)pSingle->dwMagDamage);
                    if ((dwFlags & 8) && (dwFlags & 2))
                        nMag = (int)((double)dwRate / 100.0 * (double)pSingle->dwMagDamage);
                    nShare = nMag + nPhy;
                }
                if (!nShare)
                    continue;
                if (!pHit->pLinkShare)
                {
                    pHit->pLinkShare = NewDamageReturn(pSkill, GObj_Cast(pPartner)->m_dwGameID,
                                                       GObj_Cast(pAttacker)->m_dwGameID);
                    if (!pHit->pLinkShare)
                        continue;
                }
                pSingle->dwPhyDamage -= nPhy;
                pSingle->dwMagDamage -= nMag;
                int nDamage = (int)pSingle->dwDamage;
                if (nShare > nDamage)
                    nShare = nDamage;
                pSingle->dwDamage = nDamage - nShare;
                AddReturnedDamage(pHit->pLinkShare, nShare);
                // [2]: the link ends after that many shares (the counter +0x3C of the partner's
                // link).
                if (SkillData_Ptr(pLinkSkill, SKILLPTR_lkdr)[2])
                {
                    DWORD& dwCount = Data_DWORD(Data_Ptr(Data_Ptr(pLink, 0x18), 0x68), 0x3C);
                    ++dwCount;
                    if (dwCount >= SkillData_Ptr(pLinkSkill, SKILLPTR_lkdr)[2])
                        Data_DWORD(pLink, 0x10) = 0;
                }
            }
        }

        // 'lkdd': the party members within range split what the character does not keep ([0]
        // percent). The party is read at +0x1CB8 without a player check.
        BYTE* pSplitBuff = (BYTE*)m_pPartySplitBuff;
        if (pSplitBuff)
        {
            BYTE* pParty = GObjPC_GetParty(pOwner);
            if (pParty && (pParty[0x10] & 1))
            {
                const DWORD* pLkdd = SkillData_Ptr(Buff_Skill(pSplitBuff), SKILLPTR_lkdd);
                int nKept = (int)((double)(DWORD)(100 - pLkdd[0]) / 100.0
                                  * (double)pSingle->dwDamage);
                if (!pHit->pPartySplit)
                {
                    PartyMemberList& members = *(PartyMemberList*)(pParty + 0x14);
                    DWORD dwCount = 0;
                    for (PartyMemberList::iterator it = members.begin(); it != members.end();
                         ++it)
                    {
                        CGObjPC* pMember = Game_FindPCByJID(*(DWORD*)(*it + 4));
                        if (!pMember)
                            continue;
                        CGObj* pMemberObj = GObj_Cast(pMember);
                        if (pMemberObj->GetLifeState() != 1)
                            continue;
                        CGObj* pOwnerObj = GObj_Cast(m_pOwner);
                        if (pMemberObj == pOwnerObj)
                            continue;
                        float vMember[3] = { Obj_Place(pMemberObj)->x, Obj_Place(pMemberObj)->y,
                                             Obj_Place(pMemberObj)->z };
                        float vOwner[3] = { Obj_Place(pOwnerObj)->x, Obj_Place(pOwnerObj)->y,
                                            Obj_Place(pOwnerObj)->z };
                        WORD wMemberRegion;
                        WORD wOwnerRegion;
                        const WORD* pMemberRegion = pMemberObj->GetRegionID(&wMemberRegion);
                        const WORD* pOwnerRegion = pOwnerObj->GetRegionID(&wOwnerRegion);
                        float vOffset[3];
                        Region_GetOffsetXZ(vOffset, vOwner, vMember, pOwnerRegion, pMemberRegion);
                        if (Vec3_Length(vOffset) > SKILL_PARTY_SPLIT_RANGE)
                            continue;
                        if (++dwCount == 1)
                        {
                            pHit->pPartySplit = SkillDamageReturnData_New();
                            pHit->pPartySplit->dwSkillID = SkillData_GetID(pSkill);
                            pHit->pPartySplit->dwSourceID = GObj_Cast(pAttacker)->m_dwGameID;
                        }
                        if (pHit->pPartySplit)
                            pHit->pPartySplit->listJID.push_back(pMemberObj->GetJID());
                    }
                    // dwTargetID holds the count here.
                    if (dwCount)
                        pHit->pPartySplit->dwTargetID = dwCount;
                }
                Skill::sDamageReturnData* pSplit = pHit->pPartySplit;
                if (pSplit && pSplit->dwTargetID)
                {
                    int nEach = (int)((pSingle->dwDamage - nKept) / pSplit->dwTargetID);
                    if (nEach > 0)
                    {
                        pSingle->dwDamage = nKept;
                        AddReturnedDamage(pHit->pPartySplit, nEach);
                    }
                }
            }
        }

        // 'dgmp': [0] percent of the damage is taken from the MP (1.5 MP a point); what the MP
        // cannot pay stays damage.
        BYTE* pManaBuff = (BYTE*)m_pManaShieldBuff;
        if (pManaBuff)
        {
            const DWORD* pDgmp = SkillData_Ptr(Buff_Skill(pManaBuff), SKILLPTR_dgmp);
            DWORD dwDamage = pSingle->dwDamage;
            int nAbsorbed = (int)((double)pDgmp[0] / 100.0 * (double)dwDamage);
            pSingle->dwDamage = dwDamage - nAbsorbed;
            int nMP = (int)((double)nAbsorbed * SKILL_DAMAGE_TO_MP_RATE);
            if (pOwner->GetCurMP() < nMP)
            {
                int nOver = nMP - pOwner->GetCurMP();
                pSingle->dwDamage += (int)(__int64)((double)nOver / SKILL_DAMAGE_TO_MP_RATE);
                nMP = pOwner->GetCurMP();
            }
            pOwner->ConsumeHpMp(0, nMP, 4);
        }

        // 'abnb': the attacker within range [0] gets the abnormal states of the buff (a new
        // target hit result in the attacker's block).
        if ((BYTE*)m_pAbnormalReturnBuff
            && Region_IsNear(&Char_Place(pAttacker)->wRegionID, &Char_Place(pOwner)->wRegionID))
        {
            const CSkillData* pBuffSkill = Buff_Skill((BYTE*)m_pAbnormalReturnBuff);
            GOBJ_PLACE* pOwnerPlace = Char_Place(pOwner);
            GOBJ_PLACE* pAttackerPlace = Char_Place(pAttacker);
            float vOffset[3];
            Region_GetOffset(vOffset, &pOwnerPlace->x, &pAttackerPlace->x,
                             &pAttackerPlace->wRegionID, &pOwnerPlace->wRegionID);
            float fSquare = vOffset[1] * vOffset[1] + vOffset[0] * vOffset[0]
                            + vOffset[2] * vOffset[2];
            // The x87 square root is compared without a float store.
            if ((double)*SkillData_Ptr(pBuffSkill, SKILLPTR_abnb) > (double)sqrtf(fSquare))
            {
                Skill::sTargetHitResult* pNewHit = SkillTargetHitResult_New();
                // The shield of the attacker (block +0x1DC): its 'pw'.
                BYTE* pShieldBuff = (BYTE*)pAttacker->m_SkillBlock.m_pShieldBuff;
                const DWORD* pdwShield = NULL;
                if (pShieldBuff)
                    pdwShield = SkillData_Ptr(Buff_Skill(pShieldBuff), SKILLPTR_pw);
                SkillAttack_ApplyAbnormalStates(pNewHit, pAttacker, m_pOwner,
                                                pBuffSkill, pdwShield);
                pAttacker->m_SkillBlock.AddReturnedHit(pNewHit);
            }
        }
    }

    // The buffs +0x2D4 break on a hit of a skill whose 'att' matches their 'skc' [0]: a roll
    // (kind 75) on 100 less 'skc' [2] and the parameters of GET_MUCR / GET_DSER.
    SkillBlockList& breakable = m_listBreakable;
    if (!breakable.empty())
    {
        for (SkillBlockList::iterator it = breakable.begin(); it != breakable.end(); ++it)
        {
            const CSkillData* pBuffSkill = Buff_Skill((BYTE*)*it);
            const DWORD* pMucr = SkillData_Ptr(pBuffSkill, SKILLPTR_GET_MUCR);
            int nResist = (int)SkillData_Ptr(pBuffSkill, SKILLPTR_skc)[2];
            if (pMucr)
            {
                const DWORD* pParam = FindParam(*pMucr);
                if (pParam)
                    nResist += pParam[1];
            }
            const DWORD* pDser = SkillData_Ptr(pBuffSkill, SKILLPTR_GET_DSER);
            if (pDser)
            {
                const DWORD* pParam = FindParam(*pDser);
                if (pParam)
                    nResist += pParam[1];
            }
            const DWORD* pAtt = SkillData_Ptr(pSkill, SKILLPTR_att);
            if (pAtt && (*SkillData_Ptr(pBuffSkill, SKILLPTR_skc) & *pAtt)
                && Roll(100 - nResist, SKILL_ROLL_BUFF_BREAK))
            {
                Buff_End(*it, 0);   // only clears the buff's active flag
            }
        }
    }
}

// sub_59EC90
void CGCharSkillBlock::AddReturnedHit(Skill::sTargetHitResult* pHit)
{
    m_listReturnedHit.push_back(pHit);
}

// ---------------------------------------------------------------------------------------------
// Chunk 8

namespace
{

// sub_404CA0 (asserts) + sub_46C1F0 on the skill map +0x888 of the reference data: NULL for an
// unknown ID.
const CSkillData* FindRefSkill(DWORD dwSkillID)
{
    const CReferenceData::RefSkillMap& skills =
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapSkill;
    CReferenceData::RefSkillMap::const_iterator it = skills.find(dwSkillID);
    return it == skills.end() ? NULL : reinterpret_cast<const CSkillData*>(it->second);
}

// The resistances of sub_59DF20 by their mask bit (0x1000 and 0x800000 have none).
const DWORD s_adwStatusResistMask[17] =
{
    0x40, 0x80, 0x100, 0x200, 0x400, 0x800, 0x2000, 0x4000, 0x8000, 0x10000, 0x20000, 0x40000,
    0x80000, 0x100000, 0x200000, 0x400000, 0x1000000,
};

// The parameter block of an action (+0x18).
inline BYTE* Action_Params(CSkillAction* pAction)
{
    return Data_Ptr((BYTE*)pAction, 0x18);
}

// sub_59E220 / sub_59E300 / sub_59E370 / sub_59E3E0: only an action with a target block (+0x14)
// and a parameter block (+0x18) is listed.
inline void PushAction(CGCharSkillBlock::ActionList& list, CSkillAction* pAction)
{
    if (Data_DWORD((BYTE*)pAction, 0x14) && Data_DWORD((BYTE*)pAction, 0x18))
        list.push_back(pAction);
}

} // namespace

// sub_599840 (__stdcall). The value list of an entry is a multimap; the removal erases the first
// node with both the value and the action ID. The binary's eax is the address of a stack
// temporary of the insert helpers or the Free result; 0 here (SkillAction_587210's caller drops
// it).
INT_PTR SKILL_STATUS_RESIST::Update(DWORD dwActionID, DWORD dwLevel, DWORD dwValue,
                                    BOOL bRemove)
{
    std::map<DWORD, SKILL_STATUS_RESIST_ENTRY*>::iterator it = mapByLevel.find(dwLevel);
    if (!bRemove)
    {
        if (it == mapByLevel.end())
        {
            SKILL_STATUS_RESIST_ENTRY* pEntry = SkillRecoveryStatus_New();
            if (pEntry)
                pEntry->mapValue.insert(std::make_pair(dwValue, dwActionID));
            mapByLevel.insert(std::make_pair(dwLevel, pEntry));
        }
        else
        {
            it->second->mapValue.insert(std::make_pair(dwValue, dwActionID));
        }
        return 0;
    }
    if (it == mapByLevel.end())
        return 0;
    SKILL_STATUS_RESIST_ENTRY* pEntry = it->second;
    std::multimap<DWORD, DWORD>::iterator itValue = pEntry->mapValue.begin();
    for (; itValue != pEntry->mapValue.end(); ++itValue)
    {
        if (itValue->first == dwValue && itValue->second == dwActionID)
        {
            pEntry->mapValue.erase(itValue);
            break;
        }
    }
    if (pEntry->mapValue.empty())
    {
        mapByLevel.erase(dwLevel);
        SkillRecoveryStatus_Delete(&pEntry);
    }
    return 0;
}

// sub_59AD90
int CGCharSkillBlock::SendError(WORD wError)
{
    if (!GObj_Cast(m_pOwner)->IsPC())
        return m_pOwner->m_pCmdSource->OnEvent(4, (DWORD)-1, 0);
    CGObjChar* pOwner = m_pOwner;
    CMsg* pMsg = pOwner->AllocMsgForPeer(0xB070);
    BYTE byKind = 2;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&wError, 2);
    return pOwner->SendMsgToPeer(pMsg);
}

// sub_59AE10. eax (the region send or the slot result that stopped it) is not used by the
// callers.
void CGCharSkillBlock::SendResult(BYTE byKind, WORD wError, DWORD dwActionID, int bForce)
{
    DWORD dwZero = 0;
    if (!GObj_Cast(m_pOwner)->IsPC())
    {
        m_pOwner->m_pCmdSource->OnEvent(5, byKind, 0);
        if ((GObj_Cast(m_pOwner)->IsGoldPet() || GObj_Cast(m_pOwner)->IsMonster()) && !bForce)
            return;
    }
    CMsg* pMsg = GameMsg_Alloc(0xB071);
    pMsg->WriteBytes(&byKind, 1);
    if (byKind == 1)
    {
        pMsg->WriteBytes(&dwActionID, 4);
        pMsg->WriteBytes(&dwZero, 4);
        byKind = 0;
        pMsg->WriteBytes(&byKind, 1);
    }
    else
    {
        pMsg->WriteBytes(&wError, 2);
        pMsg->WriteBytes(&dwActionID, 4);
    }
    GObj_SendToRegion(m_pOwner, pMsg);
}

// sub_59AF00. eax (the region send result) is not used by the callers.
void CGCharSkillBlock::SendBuffData(BYTE* pParams, const CSkillData* pSkill)
{
    if (!pSkill)
        BSAssertFail();
    if (!m_pOwner)
        BSAssertFail();
    CMsg* pMsg = GameMsg_Alloc(0xB0BD);
    DWORD dwActionID = 0;
    if (pParams)
        dwActionID = Data_DWORD(pParams, 0x0C);
    DWORD dwGameID = GObj_Cast(m_pOwner)->m_dwGameID;
    pMsg->WriteBytes(&dwGameID, 4);
    pMsg->WriteBytes(&Row(pSkill)->ID, 4);
    pMsg->WriteBytes(&dwActionID, 4);
    if (SkillData_Ptr(pSkill, SKILLPTR_efta))
        pMsg->WriteBytes(pParams + 0x20, 1);
    if (SkillData_Ptr(pSkill, SKILLPTR_GET_RPBU) || SkillData_Ptr(pSkill, SKILLPTR_GET_STDU)
        || SkillData_Ptr(pSkill, SKILLPTR_GET_DTDR))
    {
        pMsg->WriteBytes(pParams + 0x24, 4);
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_hitm))
        pMsg->WriteBytes(pParams + 0x28, 4);
    GObj_SendToRegion(m_pOwner, pMsg);
}

// sub_59D600: the transform buff is read through the owner's own block (m_pOwner->m_SkillBlock,
// the same object). Its 'msch' value is read without a NULL check (only 'msch' skills are put
// there).
const CSkillData* CGCharSkillBlock::FindUsableSkill(DWORD dwSkillID)
{
    if (!m_pOwner->IsRiding())
    {
        BYTE* pTransform = (BYTE*)m_pOwner->m_SkillBlock.m_pTransformBuff;
        BYTE* pActor = pTransform ? Data_Ptr(pTransform, 0x18) : NULL;
        if (!pActor || *SkillData_Ptr(Actor_Skill(pActor), SKILLPTR_msch) != 1)
        {
            Skill::sSkill* pLearned = FindLearnedSkill(dwSkillID);
            if (!pLearned || pLearned->byState == 2)
                return 0;
        }
    }
    return FindRefSkill(dwSkillID);
}

// sub_59D680
Skill::sSkill* CGCharSkillBlock::FindLearnedSkill(DWORD dwSkillID)
{
    std::map<DWORD, Skill::sSkill*>::iterator it = m_mapSkill.find(dwSkillID);
    if (it == m_mapSkill.end())
        return NULL;
    return it->second->byState != 2 ? it->second : NULL;
}

// sub_59D870 (__stdcall). The '+0x370 and actor BYTE +0x20' test reads the actor from edx; after
// the sub_589D20 call of the 'efr2' test edx is whatever that function left (taken as the actor
// here).
BOOL CGCharSkillBlock::CanApplyBuff(const CSkillData* pSkill, CGObjChar* pCaster)
{
    const DWORD* pMsch = SkillData_Ptr(pSkill, SKILLPTR_msch);
    if (!(pMsch && *pMsch == 1) && Row(pSkill)->Param[0] == 3)
    {
        for (ActionList::iterator it = m_listBuff.begin(); it != m_listBuff.end(); ++it)
        {
            BYTE* pBuff = (BYTE*)*it;
            BYTE* pActor = Data_Ptr(pBuff, 0x18);
            const CSkillData* pOther = Actor_Skill(pActor);
            if (Row(pOther)->Param[0] != 3 || SkillData_Ptr(pOther, SKILLPTR_cbuf))
                continue;
            const DWORD* pGroup = SkillData_Ptr(pSkill, SKILLPTR_dttp);
            const DWORD* pOtherGroup = SkillData_Ptr(pOther, SKILLPTR_dttp);
            if (pGroup && pOtherGroup && pGroup[0] == pOtherGroup[0])
            {
                if (m_pOwner == pCaster)
                    return TRUE;
                if (pActor[0x20] == 1)
                    continue;
                if (pGroup[1] < pOtherGroup[1])
                    return FALSE;
                Data_DWORD(pBuff, 0x10) = 0;
                return TRUE;
            }
            if (SkillData_Ptr(pSkill, SKILLPTR_efr2) && !SkillData_589D20(pSkill))
            {
                if (Row(pOther)->Basic_Group.compare(Row(pSkill)->Basic_Group) == 0
                    && Row(pSkill)->Basic_Level >= Row(pOther)->Basic_Level
                    && SkillData_Ptr(pOther, SKILLPTR_efr2) && !SkillData_589D20(pOther)
                    && Data_Ptr(pActor, 0x6C))
                {
                    CGObjChar* pChar =
                        Game_FindObjectByID(Data_DWORD(Data_Ptr(pActor, 0x6C), 0x10));
                    if (pChar)
                    {
                        BYTE* pFound = (BYTE*)SkillBlock_FindBuff((BYTE*)&pChar->m_SkillBlock,
                                                                  (DWORD)Row(pOther)->ID, 0);
                        if (pFound)
                        {
                            Data_DWORD(pBuff, 0x10) = 0;
                            Data_DWORD(pFound, 0x10) = 0;
                            return TRUE;
                        }
                    }
                }
                continue;
            }
            if (SkillData_Ptr(pSkill, SKILLPTR_lks2))
                continue;
            if (SkillData_Ptr(pOther, SKILLPTR_lnks) && pActor[0x20] == 1)
                continue;
            if (Row(pSkill)->GroupID && Row(pSkill)->GroupID == Row(pOther)->GroupID)
            {
                if (Row(pSkill)->Basic_Level < Row(pOther)->Basic_Level)
                    return FALSE;
                Data_DWORD(pBuff, 0x10) = 0;
                return TRUE;
            }
        }
    }
    const DWORD* pOvl2 = SkillData_Ptr(pSkill, SKILLPTR_ovl2);
    if (pOvl2 && SkillBlock_HasOverlap((BYTE*)this, *pOvl2))
        return FALSE;
    return !SkillBlock_HasOverlap((BYTE*)this, (DWORD)Row(pSkill)->Action_Overlap);
}

// sub_59DC00
void CGCharSkillBlock::SetOverlapBits(DWORD dwOverlap, BOOL bClear)
{
    for (int nShift = 0; nShift < 24; nShift += 8)
    {
        BYTE byOverlap = (BYTE)(dwOverlap >> nShift);
        if (!byOverlap)
            continue;
        unsigned __int64 qwBit = (unsigned __int64)1 << (byOverlap & 0x3F);
        if (bClear)
            m_aqwOverlap[byOverlap >> 6] &= ~qwBit;
        else
            m_aqwOverlap[byOverlap >> 6] |= qwBit;
    }
}

// sub_59DC80: the buffs of the list +0x268 that are active links (Basic_Activity, actor BYTE
// +0x20 == 1, a partner block at actor +0x68) of the same 'lnks' kind. Only ax is reproduced.
WORD CGCharSkillBlock::CheckPartyLink(const CSkillData* pSkill, CGObjChar* pTarget)
{
    const DWORD* pLnks = SkillData_Ptr(pSkill, SKILLPTR_lnks);
    DWORD dwCount = 0;
    for (ActionList::iterator it = m_listBuff.begin(); it != m_listBuff.end(); ++it)
    {
        BYTE* pActor = Data_Ptr((BYTE*)*it, 0x18);
        const CSkillData* pOther = Actor_Skill(pActor);
        if (!Row(pOther)->Basic_Activity || pActor[0x20] != 1)
            continue;
        BYTE* pPartner = Data_Ptr(pActor, 0x68);
        if (!pPartner)
            continue;
        DWORD dwKind = *SkillData_Ptr(pOther, SKILLPTR_lnks);
        if (dwKind != *pLnks)
            continue;
        BOOL bSameTarget =
            pTarget && GObj_Cast(pTarget)->m_dwGameID == Data_DWORD(pPartner, 0x10);
        BOOL bOtherLks2 = SkillData_Ptr(pOther, SKILLPTR_lks2) != NULL;
        if (Row(pOther)->ID == Row(pSkill)->ID)
        {
            if (SkillData_Ptr(pSkill, SKILLPTR_lks2))
            {
                if (bOtherLks2 && bSameTarget)
                    return 0x300C;
            }
            else if (!bOtherLks2)
            {
                if (bSameTarget)
                    return 0x300C;
                ++dwCount;
            }
        }
        else if (SkillData_Ptr(pSkill, SKILLPTR_lks2))
        {
            if (!bOtherLks2)
                continue;
            if (bSameTarget)
                ++dwCount;
        }
        else
        {
            if (!bOtherLks2 && dwKind)
                return 0x300C;
            continue;
        }
        if (!pLnks[2] || dwCount != pLnks[2])
            continue;
        if (SkillData_Ptr(pSkill, SKILLPTR_qest) && SkillData_Ptr(pSkill, SKILLPTR_trap))
            return 0x3037;
        return 0x3029;
    }
    return 0;
}

// sub_59DDF0
int CGCharSkillBlock::IsFlag0Set()
{
    return *(BYTE*)&m_dwFlags & 1;
}

// sub_59DF20 (__stdcall). With no bit of the mask set the binary leaves eax as it was; 0 here.
INT_PTR CGCharSkillBlock::UpdateStatusResist(DWORD dwMask, DWORD dwActionID, DWORD dwLevel,
                                             DWORD dwValue, BOOL bRemove)
{
    INT_PTR nResult = 0;
    for (int i = 0; i < 17; ++i)
    {
        if (dwMask & s_adwStatusResistMask[i])
            nResult = m_aStatusResist[i].Update(dwActionID, dwLevel, dwValue, bRemove);
    }
    return nResult;
}

// sub_59E220
void CGCharSkillBlock::AddAction(CSkillAction* pAction)
{
    PushAction(m_listBuff, pAction);
}

// sub_59E300
void CGCharSkillBlock::AddLink(CSkillAction* pAction)
{
    PushAction(m_listLink, pAction);
}

// sub_59E370
void CGCharSkillBlock::AddBreakable(CSkillAction* pAction)
{
    PushAction(m_listBreakable, pAction);
}

// sub_59E3E0
void CGCharSkillBlock::AddPartyLink(CSkillAction* pAction)
{
    PushAction(m_listPartyLink, pAction);
}

// sub_59E350 (list::remove, sub_5A2AA0)
void CGCharSkillBlock::RemoveLink(CSkillAction* pAction)
{
    m_listLink.remove(pAction);
}

// sub_59E3C0 (list::remove, sub_5A2AA0)
void CGCharSkillBlock::RemoveBreakable(CSkillAction* pAction)
{
    m_listBreakable.remove(pAction);
}

// sub_59E8F0: the angle of the flag 0x40 of the target block is the CRT atan2 intrinsic
// (_CIatan2) of the owner's direction (+0x2C, +0x24), stored as a float. eax (the region send
// result) is not used by the callers.
void CGCharSkillBlock::SendCastStart(BYTE* pParams, WORD wState, BYTE* pTargets)
{
    if (!pTargets)
        BSAssertFail();
    if (!pParams)
        BSAssertFail();
    CMsg* pMsg = GameMsg_Alloc(0xB070);
    CGObj* pOwner = GObj_Cast(m_pOwner);
    DWORD dwGameID = pOwner->m_dwGameID;
    BYTE byKind = 1;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&wState, 2);
    pMsg->WriteBytes(pTargets + 0x08, 4);
    pMsg->WriteBytes(&dwGameID, 4);
    pMsg->WriteBytes(pParams + 0x0C, 4);
    pMsg->WriteBytes(pTargets + 0x14, 4);
    pMsg->WriteBytes(pParams + 0x4C, 1);
    if (pParams[0x4C] & 1)
    {
        if (!Data_Ptr(pParams, 0x50))
            BSAssertFail();
        SkillResult_Write(Data_Ptr(pParams, 0x50), pMsg);
    }
    if (pParams[0x4C] & 0x0A)
    {
        if (!Data_Ptr(pParams, 0x54))
            BSAssertFail();
        BYTE* pPlace = Data_Ptr(pParams, 0x54);
        pMsg->WriteBytes(pPlace + 6, 2);
        pMsg->WriteBytes(pPlace + 8, 12);
    }
    if (pTargets[0x0C] & 0x40)
    {
        float fAngle = (float)atan2(pOwner->m_vDir[2], pOwner->m_vDir[0]);
        pMsg->WriteBytes(&fAngle, 4);
    }
    GObj_SendToRegion(m_pOwner, pMsg);
}

// sub_59EAC0
void CGCharSkillBlock::RemoveSkill(DWORD dwSkillID)
{
    std::map<DWORD, Skill::sSkill*>::iterator it = m_mapSkill.find(dwSkillID);
    if (it == m_mapSkill.end())
        return;
    Skill_Delete(&it->second);
    m_mapSkill.erase(it);
}

// sub_59EB30
void CGCharSkillBlock::ResetDefaultSkills(CGObjChar* pChar)
{
    // BUG(GS-1350): the skills still in the map stay taken in their pool (only the map nodes are
    // freed), as does a new skill whose ID is already in the map.
    m_mapSkill.clear();
    const RefObjChar* pRef =
        *(const RefObjChar* const*)((const BYTE*)GObj_Cast(pChar)->m_pRecord + 0x18);
    for (int i = 0; i < 10; ++i)
    {
        DWORD dwSkillID = (DWORD)pRef->DefaultSkill[i];
        if (!dwSkillID)
            continue;
        Skill::sSkill* pSkill = Skill_New();
        pSkill->dw08 = 0;
        pSkill->pSkill = FindRefSkill(dwSkillID);
        pSkill->byState = 0;
        if (pSkill->pSkill)
            m_mapSkill.insert(std::make_pair((DWORD)Row(pSkill->pSkill)->ID, pSkill));
        else
            Skill_Delete(&pSkill);
    }
}

// sub_59EC10
void CGCharSkillBlock::AddParamStatus(SKILL_PARAM_STATUS* pStatus)
{
    m_listParamStatus.push_back(pStatus);
}

// sub_59EC50
void CGCharSkillBlock::Add280(DWORD dwValue)
{
    m_list280.push_back(dwValue);
}

// sub_5A02E0
void CGCharSkillBlock::AddSkillParams(const CSkillData* pSkill)
{
    if (!pSkill)
        return;
    const DWORD* const* ppParam = (const DWORD* const*)((const BYTE*)pSkill + SKILLPTR_setv);
    if (!ppParam[0])
        return;
    for (int i = 0; i < 5; ++i)
    {
        const DWORD* pParam = ppParam[i];
        if (!pParam)
            break;
        m_mapParam[*pParam] = pParam;
    }
}

// sub_5A0330: find, then operator[] (sub_5A2850) for the value.
const DWORD* CGCharSkillBlock::FindParam(DWORD dwParamID)
{
    if (m_mapParam.find(dwParamID) == m_mapParam.end())
        return NULL;
    return m_mapParam[dwParamID];
}

// sub_5A0650 (__stdcall): the squad members are collected into a vector first (reserved for the
// member count), then each gets the event; the half amount is truncated by __ftol2.
INT_PTR CGCharSkillBlock::OnHeal(CGObjChar* pChar, const CSkillData* pSkill, int nAmount)
{
    if (Row(pSkill)->AI_SkillType != 'H' || !nAmount)
        return (INT_PTR)pSkill;
    DWORD dwGameID = GObj_Cast(m_pOwner)->m_dwGameID;
    AI::CSquad* pSquad = (AI::CSquad*)SkillOwnerMap_Find(
        (BYTE*)GetSingleton_CGameAI()->m_pSquadManager, dwGameID);
    if (!pSquad)
        return 0;
    DWORD dwCount = (DWORD)pSquad->m_mapMember.size();
    std::vector<CGObjChar*> vecMember;
    vecMember.reserve(dwCount);
    std::map<DWORD, AI::CTactics*>::iterator it = pSquad->m_mapMember.begin();
    for (DWORD n = 0; n < dwCount; ++n, ++it)
    {
        CGObjChar* pMember = it->second->m_pOwner;
        if (GObjChar_589CC0(pMember))
            vecMember.push_back(pMember);
    }
    for (std::vector<CGObjChar*>::iterator itMember = vecMember.begin();
         itMember != vecMember.end(); ++itMember)
    {
        SKILL_DAMAGE_EVENT ev;
        ev.by14 = 0;
        ev.dw10 = 0;
        ev.dwSourceID = GObj_Cast(pChar)->m_dwGameID;
        ev.dwDamage = 0;
        ev.dwDamage2 = (int)((double)nAmount * 0.5);
        ev.dw0C = 0;
        if (GObj_Cast(pChar)->IsPC())
            SkillBlock_ShareDamageWithLink((BYTE*)this, *itMember, (int*)&ev.dwDamage2);
        (*itMember)->m_pCmdSource->OnEvent(2, (DWORD)&ev, 0);
    }
    return 0;
}

// sub_5A0850: the percents are unsigned (fild + 2^32), the HP percent of 'nmh' is of the maximum
// HP of the block's character; all truncations are __ftol2.
INT_PTR CGCharSkillBlock::ApplyActionHeal(DWORD dwHPPercent, int nHP, CGObjChar* pChar, int nMP,
                                          DWORD dwMPPercent, const CSkillData* pSkill)
{
    int nBaseHP = nHP;
    int nBaseMP = nMP;
    if (dwHPPercent)
    {
        if (SkillData_Ptr(pSkill, SKILLPTR_nmh))
            nBaseHP = (int)((double)m_pOwner->GetMaxHP() * ((double)dwHPPercent / 100.0));
        else
            nBaseHP = nHP - (int)((double)(dwHPPercent * (DWORD)nHP) / -100.0);
    }
    if (dwMPPercent)
        nBaseMP = nMP - (int)((double)(dwMPPercent * (DWORD)nMP) / -100.0);
    int nTotalHP = (int)((m_pOwner->m_Param.GetValue(170) / 100.0 + 1.0) * (double)nBaseHP);
    int nTotalMP = (int)((m_pOwner->m_Param.GetValue(171) / 100.0 + 1.0) * (double)nBaseMP);
    if (SkillData_Ptr(pSkill, SKILLPTR_mwhh))
    {
        if (!g_pFormulae)
            BSAssertFail();
        nTotalHP += g_pFormulae->CalcWeaponMagValue(pChar, *SkillData_Ptr(pSkill, SKILLPTR_mwhh));
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_mwmh))
    {
        if (!g_pFormulae)
            BSAssertFail();
        nTotalMP += g_pFormulae->CalcWeaponMagValue(pChar, *SkillData_Ptr(pSkill, SKILLPTR_mwmh));
    }
    m_pOwner->Recover(nTotalHP, nTotalMP, 0x40);
    INT_PTR nResult = GObj_Cast(pChar)->IsPC();
    if (nResult)
        return OnHeal(pChar, pSkill, nTotalHP + nTotalMP);
    return nResult;
}

// sub_596960
void SkillAction_AddParamStatus(CSkillAction* pAction, CGObjChar* pChar)
{
    const CSkillData* pSkill = Actor_Skill(Action_Params(pAction));
    const DWORD* pPmhp = SkillData_Ptr(pSkill, SKILLPTR_pmhp);
    const DWORD* pPmmp = SkillData_Ptr(pSkill, SKILLPTR_pmmp);
    const DWORD* pPmdg = SkillData_Ptr(pSkill, SKILLPTR_pmdg);
    const DWORD* pPmdp = SkillData_Ptr(pSkill, SKILLPTR_pmdp);
    if ((pPmhp && pPmhp[3] != 2) || (pPmmp && pPmmp[3] != 2) || (pPmdg && pPmdg[3] != 2)
        || (pPmdp && pPmdp[3] != 2) || SkillData_Ptr(pSkill, SKILLPTR_php1)
        || SkillData_Ptr(pSkill, SKILLPTR_pmp1) || SkillData_Ptr(pSkill, SKILLPTR_pao)
        || SkillData_Ptr(pSkill, SKILLPTR_pcdu))
    {
        SKILL_PARAM_STATUS* pStatus = SkillParamStatus_New();
        pStatus->pSkill = pSkill;
        pStatus->apParam[0] = SkillData_Ptr(pSkill, SKILLPTR_pmhp);
        pStatus->apParam[1] = SkillData_Ptr(pSkill, SKILLPTR_pmmp);
        pStatus->apParam[2] = SkillData_Ptr(pSkill, SKILLPTR_pmdg);
        pStatus->apParam[3] = SkillData_Ptr(pSkill, SKILLPTR_pmdp);
        pStatus->apParam[4] = SkillData_Ptr(pSkill, SKILLPTR_php1);
        pStatus->apParam[5] = SkillData_Ptr(pSkill, SKILLPTR_pmp1);
        pStatus->apParam[6] = SkillData_Ptr(pSkill, SKILLPTR_pao);
        pStatus->apParam[7] = SkillData_Ptr(pSkill, SKILLPTR_pcdu);
        pStatus->dwTick = GetTickCount();
        pChar->m_SkillBlock.AddParamStatus(pStatus);
    }
}
