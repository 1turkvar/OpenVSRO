#include "GameServer/GCharSkillBlock.h"

#include <list>
#include <map>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "GameServer/CmdSource.h"
#include "GameServer/FleaMarket.h"              // GObj_SendToRegion
#include "GameServer/GameNet.h"                 // GameMsg_Alloc
#include "GameServer/GameServerExtern.h"        // Game_FindObjectByID
#include "GameServer/GCharAbnormalStatusMgr.h"
#include "GameServer/GObjChar.h"
#include "GameServer/GObjCOS.h"                 // SkillBlock_RemoveOwnerBuffs
#include "GameServer/GSkillObject.h"
#include "GameServer/GStorageOPPool.h"          // GObjPC_59DEB0
#include "GameServer/SkillAction.h"             // SkillBlock_59DE00
#include "GameServer/SkillData.h"
#include "GameServer/SkillGlobal.h"

// GCharSkillBlock.cpp: the leaf functions of the skill block of a character (GCharSkillBlock.h
// lists the members they use).

namespace
{

typedef std::list<BYTE*> SkillBlockList;
typedef std::map<DWORD, BYTE*> SkillBlockMap;
typedef std::map<CGItem*, DWORD> SkillItemMap;     // the mapped type is not known yet

inline CGObjChar* Block_Owner(BYTE* pBlock)
{
    return *(CGObjChar**)pBlock;
}
template <class T>
inline T& Block_Member(BYTE* pBlock, DWORD dwOffset)
{
    return *(T*)(pBlock + dwOffset);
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
    CGObjChar* pOwner = Block_Owner(pBlock);
    CMsg* pMsg = pOwner->AllocMsgForPeer(0xB0BE);
    const char* pszName = pLink->strName.c_str();
    pMsg->WriteBytes((const BYTE*)pSkill + 4, 4);
    pMsg->WriteBytes(&pLink->dw14, 4);
    pMsg->WriteBytes(&pLink->dw10, 4);
    *pMsg << pszName;
    return Block_Owner(pBlock)->SendMsgToPeer(pMsg);
}

// sub_59B300: the status' value (+0x1C) is the damage; a character with no more HP than that
// takes all of it and the flag 0x80 goes out with 0xB0BC. The binary leaves the eax of
// GObj_SendToRegion (the caller ignores it).
void SkillBlock_OnStatus24End(sGCharAbnormalStatus* pStatus, void* pBlockArg)
{
    BYTE* pBlock = (BYTE*)pBlockArg;
    BYTE byFlag = 0;
    CGObjChar* pAttacker;
    if (Block_Owner(pBlock)->GetCurHP() > (int)pStatus->dw1C)
    {
        pAttacker = Game_FindObjectByID(pStatus->dwCasterID);
        GObjChar_TakeDamage(Block_Owner(pBlock), pAttacker, pStatus->dw1C, pStatus->dw1C, 1,
                            pStatus);
        if (GObjChar_589C60(Block_Owner(pBlock)))
        {
            SKILL_DAMAGE_EVENT ev;
            ev.dwDamage2 = 0;
            ev.dw0C = 0;
            ev.by14 = 0;
            ev.dw10 = 0;
            ev.dwSourceID = pStatus->dwCasterID;
            ev.dwDamage = pStatus->dw1C;
            if (GObjChar_589CC0(Block_Owner(pBlock)))
            {
                ev.dwDamage2 = pStatus->dw1C;
                if (pAttacker && GObj_Cast(pAttacker)->IsPC())
                {
                    SkillBlock_ShareDamageWithLink(pBlock, Block_Owner(pBlock),
                                                   (int*)&ev.dwDamage2);
                }
            }
            Block_Owner(pBlock)->m_pCmdSource->OnEvent(2, (DWORD)&ev, 0);
        }
    }
    else
    {
        CGObjChar* pOwner = Block_Owner(pBlock);
        int nHP2 = pOwner->GetCurHP();
        int nHP = pOwner->GetCurHP();
        pAttacker = Game_FindObjectByID(pStatus->dwCasterID);
        GObjChar_TakeDamage(Block_Owner(pBlock), pAttacker, nHP, nHP2, 1, pStatus);
        byFlag = 0x80;
    }

    CMsg* pMsg = GameMsg_Alloc(0xB0BC);
    DWORD dwValue = (WORD)pStatus->dw1C;
    DWORD dwGameID = GObj_Cast(Block_Owner(pBlock))->m_dwGameID;
    BYTE byKind = 4;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&byFlag, 1);
    pMsg->WriteBytes(&dwGameID, 4);
    pMsg->WriteBytes(&dwValue, 2);
    GObj_SendToRegion(Block_Owner(pBlock), pMsg);
}

// sub_59DB10 (block in edi): the bytes 0 .. 2 of dwOverlap (0, 29 and 35 skipped) against the
// overlap bits of the block and against the overlap bytes (Action_Overlap, the first 'ovl2'
// value) of the skill being cast.
BOOL SkillBlock_HasOverlap(BYTE* pBlock, DWORD dwOverlap)
{
    DWORD dwCastOverlap = 0;
    DWORD dwCastOverlap2 = 0;
    BYTE* pCasting = Data_Ptr(pBlock, 0x1D8);
    if (pCasting)
    {
        BYTE* pActor = Data_Ptr(pCasting, 0x18);
        if (pActor && Actor_Skill(pActor))
        {
            const CSkillData* pSkill = Actor_Skill(Data_Ptr(Data_Ptr(pBlock, 0x1D8), 0x18));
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
        const unsigned __int64* pBits = (const unsigned __int64*)(pBlock + 0x1B0);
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
    DWORD& dwFlags = Block_Member<DWORD>(pBlock, 0x1D0);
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
        SkillItemMap& map = Block_Member<SkillItemMap>(pBlock, 0x20 + i * 0x18);
        SkillItemMap::iterator it = map.find(pItem);
        if (it != map.end())
            map.erase(it);
    }
}

// sub_59E7C0
int SkillBlock_SumMap234(BYTE* pBlock)
{
    int nSum = 0;
    SkillBlockMap& map = Block_Member<SkillBlockMap>(pBlock, 0x234);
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
    SkillBlockList& list = Block_Member<SkillBlockList>(pBlock, 0x268);
    for (SkillBlockList::iterator it = list.begin(); it != list.end(); ++it)
    {
        BYTE* pBuff = *it;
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
    CGObj* pOwner = GObj_Cast(Block_Owner(pBlock));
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
    SkillBlockList& list = Block_Member<SkillBlockList>((BYTE*)pBlockArg, 0x268);
    for (SkillBlockList::iterator it = list.begin(); it != list.end(); ++it)
        pOwner->m_Param.RemoveFromAllAndNotify((DWORD)*it);
}

// sub_5A03A0: an active link without a partner link is switched off and logged. The binary
// leaves the eax of the last call in eax (the callers ignore it).
void __stdcall SkillBlock_ShareDamageWithLink(BYTE* pBlock, CGObjChar* pOwner, int* pnDamage)
{
    BYTE* pLink = Data_Ptr(pBlock, 0x210);
    if (!pLink || !Data_DWORD(pLink, 0x10))
        return;
    BYTE* pPartner = Data_Ptr(Data_Ptr(pLink, 0x18), 0x68);
    if (!pPartner)
    {
        Data_DWORD(Data_Ptr(pBlock, 0x210), 0x10) = 0;
        LogPrintf(0x2000001, "Empty LinkSkillactor [%d]",
                  SkillData_GetID(Actor_Skill(Data_Ptr(Data_Ptr(pBlock, 0x210), 0x18))));
        return;
    }
    CGObjChar* pTarget = Game_FindObjectByID(Data_DWORD(pPartner, 0x0C));
    if (!pTarget)
        return;
    int nDamage = *pnDamage;
    const CSkillData* pSkill = Actor_Skill(Data_Ptr(Data_Ptr(pBlock, 0x210), 0x18));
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
    DWORD dwCount = Block_Member<DWORD>(pBlock, 0x2E8);
    if (!dwCount)
        return;
    DWORD dwPer = dwAmount / dwCount;
    if (!dwPer)
        return;
    SkillBlockList& list = Block_Member<SkillBlockList>(pBlock, 0x2E0);
    for (SkillBlockList::iterator it = list.begin(); it != list.end(); ++it)
    {
        BYTE* pLink = *it;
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
