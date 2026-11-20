// The slots of CGObjNPC in the GS30 range (0x4C3F60 .. 0x4C4BE0): the death of an NPC (slot
// 311), the drop of its inventory (398), the experience of its damage map (399) and the chat by
// proxy (169 / 170). The class is GS29's (GObjNPC.h; GObjNPCStub.h until it lands).

#include "GameServer/GObjNPCStub.h"     // Provided by GS29 (CGObjNPC)

#include <map>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "GameServer/EventArg.h"
#include "GameServer/FleaMarket.h"
#include "GameServer/Formulae.h"
#include "GameServer/GameConfig.h"
#include "GameServer/GameNet.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GItem.h"
#include "GameServer/GItemExpendable.h"
#include "GameServer/GObjExtern.h"
#include "GameServer/LogBuilder.h"
#include "GameServer/OpenMarket.h"
#include "ServerCommon/InstanceRecords.h"

// ---------------------------------------------------------------------------------------------
// Provided by the CGObjPC parts (GS33 ..), the party part (GS67) and a later part.

// sub_4EB6B0 (NPC in ecx, player in esi): the player killed the NPC.
void GObjPC_OnKillNPC(CGObjChar* pNPC, CGObjChar* pPC);
// sub_4EA230 (player in esi): the member count of the party of the player (+0x1CB8).
int GObjPC_GetPartyMemberCount(CGObjChar* pPC);
// CGObjPC slot 420 (+0x690): the experience of a killed NPC for the damage, scaled by fRate.
void GObjPC_GainKillExp(CGObjChar* pPC, CGObjChar* pNPC, DWORD dwDamage, float fRate,
                        int nArg4);
// sub_5BCA60 (party in edx, killer in ecx; NPC, damage, argument pushed): the experience of a
// party.
void Party_DistributeExp(const BYTE* pParty, CGObjChar* pKiller, CGObjChar* pNPC,
                         DWORD dwDamage, DWORD dwArg);
// sub_845E30 (record in eax; CGObjNPC::vf398): the item record of a dropped item.
void InstanceItem_Sub845E30(CInstanceObj* pRecord);

namespace
{
    // The share of one player or party (the value of the local map of slot 399, 0x18 bytes;
    // node +0x10).
    struct NPC_EXP_SHARE
    {
        BYTE        bParty;         // +00 pTarget is the party of a player
        BYTE        pad01[3];
        const BYTE* pTarget;        // +04 the player, or its party
        DWORD       dwDamage;       // +08 the damage of the share
        DWORD       dw0C;           // +0C never set (stack garbage in the original)
        CGObjChar*  pBest;          // +10 the member of the biggest single damage
        DWORD       dwBestDamage;   // +14
    };

    typedef std::map<const BYTE*, NPC_EXP_SHARE> NPCExpShareMap;
}

// sub_4C4820 (player in eax, NPC in edi, damage pushed): the experience of one player: 3 % more
// per other party member, halved for a party-support monster below the player's level.
static void GObjNPC_GiveExpToPC(CGObjChar* pPC, CGObjNPC* pNPC, DWORD dwDamage)
{
    float fRate = 1.0f;
    if (GObjPC_Field1CB8(pPC))
        fRate = (float)((double)(GObjPC_GetPartyMemberCount(pPC) - 1) * (double)0.03f + 1.0);
    if (pNPC->IsMonster() && pNPC->IsPartySupportMonster())
    {
        if (!g_pFormulae)
            BSAssertFail();
        int nPCLevel = pPC->GetLevel();
        fRate = CFormulae::GetReachedRate(pNPC->GetLevel(), nPCLevel) * fRate;  // sub_410FD0
    }
    GObjPC_GainKillExp(pPC, pNPC, dwDamage, fRate, -1);
}

BOOL CGObjNPC::ChattingByProxy(DWORD dwText)
{
    const std::string* pText = (const std::string*)dwText;
    if (pText->size())
    {
        CMsg* pMsg = GameMsg_Alloc(0x3026);                             // sub_430A00
        BYTE byKind = 13;
        pMsg->WriteBytes(&byKind, 1);
        pMsg->WriteBytes(&m_dwGameID, 4);
        *pMsg << pText->c_str();
        GObj_SendToRegion(this, pMsg);                                  // sub_484D90
    }
    // The original leaves eax (no caller reads it).
    return 0;
}

BOOL CGObjNPC::ChattingByProxyArg(DWORD dwText, DWORD dwArgs)
{
    const std::string* pText = (const std::string*)dwText;
    const std::vector<GOBJ_PROXY_CHAT_ARG>& vecArg =
        *(const std::vector<GOBJ_PROXY_CHAT_ARG>*)dwArgs;
    if (!pText->size() || vecArg.empty())
        return 0;

    CMsg* pMsg = GameMsg_Alloc(0x3026);
    BYTE byValue = 15;
    pMsg->WriteBytes(&byValue, 1);
    pMsg->WriteBytes(&m_dwGameID, 4);
    *pMsg << pText->c_str();
    byValue = (BYTE)vecArg.size();
    pMsg->WriteBytes(&byValue, 1);
    for (std::vector<GOBJ_PROXY_CHAT_ARG>::const_iterator it = vecArg.begin();
         it != vecArg.end(); ++it)
    {
        DWORD dwValue;
        switch (it->dwKind)
        {
        case 0:
            byValue = 0;
            pMsg->WriteBytes(&byValue, 1);
            pMsg->WriteBytes(&it->dwValue, 4);
            break;
        case 1:
            byValue = 1;
            pMsg->WriteBytes(&byValue, 1);
            dwValue = it->dwValue;
            pMsg->WriteBytes(&dwValue, 4);
            break;
        case 2:
        case 3:
            byValue = (BYTE)it->dwKind;
            pMsg->WriteBytes(&byValue, 1);
            dwValue = (WORD)it->dwValue;
            pMsg->WriteBytes(&dwValue, 2);
            break;
        case 4:
        case 5:
            // BUG(GS-590): kinds 4 and 5 go out as kind 3 (a WORD) followed by one BYTE.
            byValue = 3;
            pMsg->WriteBytes(&byValue, 1);
            byValue = (BYTE)it->dwValue;
            pMsg->WriteBytes(&byValue, 1);
            break;
        case 6:
            byValue = 6;
            pMsg->WriteBytes(&byValue, 1);
            pMsg->WriteBytes(&it->dwValue2, 4);
            break;
        case 7:
            byValue = 7;
            pMsg->WriteBytes(&byValue, 1);
            *pMsg << it->strValue;
            break;
        default:
            // BUG(GS-591): an unknown kind asserts and returns; the message is never sent nor
            // released.
            BSAssertFail();
            return 0;
        }
    }
    GObj_SendToRegion(this, pMsg);
    return 0;
}

void CGObjNPC::OnDeath(DWORD dwArg1)
{
    if (GetLifeState() != 2)
        return;
    CGObjChar* pKiller = DistributeExp(dwArg1);                         // slot 399
    if (pKiller && pKiller->IsPC())
        GObjPC_OnKillNPC(this, pKiller);                                // sub_4EB6B0
    if (!m_EventHandlers.IsEventBlocked(0, 30))
    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)this);
        if (m_EventHandlers.Fire(0, 30, &arg) == 3)
            return;
    }
    DropItems(pKiller);                                                 // slot 398
}

int CGObjNPC::DropItems(CGObjChar* pKiller)
{
    const char* pszName = GetCharName();
    std::string strName(pszName, strlen(pszName));
    if (strName.find("_QT_", 0, 4) != std::string::npos)
        return 0;
    if (!m_Inventory.m_pOwner || m_Inventory.m_nType == -1)
        return 0;

    BOOL bRoc = CompareStringA(0x400, 0x10001, strName.c_str(), lstrlenA(strName.c_str()),
                               "MOB_RM_ROC", lstrlenA("MOB_RM_ROC")) == CSTR_EQUAL;
    int nCount = m_Inventory.m_nSize;
    // The extra gold: the configured coefficient above 1 plus parameter 0xB6 of the killer.
    float fGoldBonus = 0.0f;
    if (g_fDropGoldAmountCoef > 1.001f)
        fGoldBonus = (float)(g_fDropGoldAmountCoef - 1.0);
    if (pKiller && pKiller->IsPC())
    {
        float fParam = (float)(pKiller->GetParam(0xB6) / 100.0);
        if (fParam >= 0.000001f)
            fGoldBonus = fParam + fGoldBonus;
    }

    int nResult = 0;
    for (int i = 0; i < nCount; ++i)
    {
        CGItem* pItem = m_Inventory.PopItem(i);                         // sub_4B7F10
        if (!pItem)
            continue;
        CGObj* pItemObj = GObj_Cast(pItem);
        if (!CanDropItem(pKiller, pItem))                               // slot 397
        {
            Game_RemoveObject(pItemObj);                                // sub_485E50
            continue;
        }
        if (pItemObj->IsGold() && fGoldBonus > 0.000001f)
        {
            DWORD dwGold = *(const DWORD*)((const BYTE*)pItemObj->m_pRecord + 0x38);
            GItem_SetCount(pItem, (int)((fGoldBonus + 1.0) * (double)dwGold)); // sub_49A090
        }
        nResult = 1;
        if (pKiller && pKiller->IsPC() && !pItemObj->IsSpecialty() && !bRoc)
            GItem_SetPickOwner(pItem, pKiller->GetJID());               // sub_4901B0
        InstanceItem_Sub845E30(pItemObj->m_pRecord);                    // sub_845E30
        const GOBJ_PLACE& place = GObj_Place(this);
        GOBJ_POSITION pos;
        if (!pItem->DropToGround(*(DWORD*)GetWorldID(&pos), place.dw00, place.dw04,
                                 place.wRegionID, place.x, place.y, place.z, 5))
            Game_RemoveObject(pItemObj);
    }
    m_Inventory.Clear2();                                               // sub_4B7DE0
    m_AvatarInventory.Clear2();
    return nResult;
}

CGObjChar* CGObjNPC::DistributeExp(DWORD dwArg)
{
    NPCExpShareMap mapShare;                                            // sub_4C4C60
    NPC_EXP_SHARE share;
    share.bParty = 0;
    share.pTarget = NULL;
    share.dwDamage = 0;
    share.dw0C = 0;
    share.pBest = NULL;
    share.dwBestDamage = 0;

    // The attackers (a COS counts for its owner) by player, or by party when the party shares
    // the experience (BYTE +0x10 bit 0).
    for (NPCDamageMap::iterator it = m_mapDamage.begin(); it != m_mapDamage.end(); ++it)
    {
        if (!it->second.dwDamage)
            continue;
        CGObjChar* pChar = Game_FindObjectByID(it->second.dwAttackerID); // sub_485D90
        if (!pChar)
            continue;
        if (pChar->IsCOS())
            pChar = GObjCOS_GetOwner(pChar);                            // +0x1CD8
        if (!pChar || !pChar->IsPC())
            continue;
        const BYTE* pParty = GObjPC_Field1CB8(pChar);
        if (pParty && (pParty[0x10] & 1))
        {
            share.bParty = 1;
            share.pTarget = pParty;
        }
        else
        {
            share.bParty = 0;
            share.pTarget = (const BYTE*)pChar;
        }
        NPCExpShareMap::iterator itShare = mapShare.find(share.pTarget);
        if (itShare == mapShare.end())
        {
            share.dwDamage = it->second.dwDamage;
            share.pBest = pChar;
            share.dwBestDamage = it->second.dwDamage;
            mapShare.insert(std::make_pair(share.pTarget, share));      // sub_4C4CE0
        }
        else if (itShare->second.bParty == share.bParty
                 && itShare->second.pTarget == share.pTarget)
        {
            itShare->second.dwDamage += it->second.dwDamage;
            if (itShare->second.dwBestDamage < it->second.dwDamage)
            {
                itShare->second.pBest = pChar;
                itShare->second.dwBestDamage = it->second.dwDamage;
            }
        }
    }

    // The share of the biggest damage names the killer.
    DWORD dwMax = 0;
    const NPC_EXP_SHARE* pMax = NULL;
    for (NPCExpShareMap::iterator it = mapShare.begin(); it != mapShare.end(); ++it)
    {
        if (it->second.dwDamage > dwMax)
        {
            pMax = &it->second;
            dwMax = it->second.dwDamage;
        }
    }
    CGObjChar* pKiller = NULL;
    if (pMax)
        pKiller = pMax->pBest;

    for (NPCExpShareMap::iterator it = mapShare.begin(); it != mapShare.end(); ++it)
    {
        if (it->second.bParty)
            Party_DistributeExp(it->second.pTarget, pKiller, this, it->second.dwDamage, dwArg);
        else
            GObjNPC_GiveExpToPC((CGObjChar*)it->second.pTarget, this, it->second.dwDamage);
    }
    return pKiller;
}
