#include "SR_GameServer/GObjPC.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AsyncJobMgr.h"
#include "SR_GameServer/CmdSrcNet.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GCharAutoCommandActor.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/TJ_CompositeItemKeeperForPet.h"
#include "SR_GameServer/GObjNPCNPC.h"
#include "SR_GameServer/GStorageOP.h"
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/GObjPC_Calls.h"
#include "NavMesh_new/RegionManagerBody.h"

// GObjPC_Cmd.cpp: the command slot of CGObjPC (slot 358, the requests of the player that come
// through his command source) and the helpers of the requests and the jobs of 0x4F0A00,
// 0x4F0C90 .. 0x4F0E90, 0x4F10D0 and 0x4F1130.

// 358 (0x4ECBC0): the requests 0x7034 / 0x7045 / 0x7046 are refused (0xB034 0x181D, 0xB045
// 0x6006, 0xB046 0x1C0B), 0x7074 goes to the auto command actor, 0x70C5 (kinds 2 / 8) answers
// 0xB0C5 with 0x3009 / 0x4414, 0x7155 (1) ends the make-stuff state (logged 0x8B, state 15),
// 0x7158 is the client configuration. Other requests are ignored.
void CGObjPC::OnCmd(CMsg* pMsg)
{
    switch (*pMsg->m_pOpcode)
    {
    case 0x7034:
        GObjPC_SendError(this, 0xB034, 0x181D);
        break;
    case 0x7045:
        GObjPC_SendError(this, 0xB045, 0x6006);
        break;
    case 0x7046:
        GObjPC_SendError(this, 0xB046, 0x1C0B);
        break;
    case 0x7074:
        m_AutoCommandActor.OnRequest(pMsg, TRUE);
        break;
    case 0x70C5:
        {
            DWORD dwID = pMsg->ReadForwardOnly<DWORD>();
            BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
            if (byKind != 8 && byKind != 2)
                break;
            CMsg* pAnswer = AllocMsgForPeer(0xB0C5);
            BYTE byTwo = 2;
            pAnswer->WriteBytes(&byTwo, 1);
            pAnswer->WriteBytes(&byKind, 1);
            if (byKind == 2)
            {
                pMsg->ReadForwardOnly<DWORD>();
                WORD wOpcode = 0x3009;
                pAnswer->WriteBytes(&wOpcode, 2);
                pAnswer->WriteBytes(&dwID, 4);
            }
            else if (byKind == 8)
            {
                DWORD dwValue = pMsg->ReadForwardOnly<DWORD>();
                WORD wOpcode = 0x4414;
                pAnswer->WriteBytes(&wOpcode, 2);
                pAnswer->WriteBytes(&dwID, 4);
                pAnswer->WriteBytes(&dwValue, 4);
            }
            SendMsgToPeer(pAnswer);
        }
        break;
    case 0x7155:
        if (pMsg->ReadForwardOnly<BYTE>() == 1)
        {
            DWORD dwValue = ((DWORD)(WORD)m_MakeStuff.dw0A << 16) | (WORD)m_MakeStuff.dw0E;
            GetSingleton_CLogBuilder()->LogItem(this, NULL, 0x8B, 0xFF, 0xFF, dwValue, 0, NULL,
                                                NULL, 0);
            m_MakeStuff.Reset();
            SetCharacterState(15, 0);
            CMsg* pAnswer = AllocMsgForPeer(0xB155);
            BYTE abyAnswer[2] = { 1, 1 };
            pAnswer->WriteBytes(&abyAnswer[0], 1);
            pAnswer->WriteBytes(&abyAnswer[1], 1);
            SendMsgToPeer(pAnswer);
        }
        else
        {
            GObjPC_SendError(this, 0xB155, 0x5814);
        }
        break;
    case 0x7158:
        GObjPC_OnClientConfigRequest(this, pMsg);
        break;
    }
}

// sub_4F0A00 (player in edi, kind pushed; CGItemExpendable::vf307, CGObjChar::vf382,
// sub_471D90, sub_5154E0, sub_515F10, sub_516270, sub_516EA0, sub_518120): 0x3405 with the kind
// and the time the command source keeps for it (kind 0: extra 4, kind 1: extra 3, packed). 1
// when the source has one; 0 for another object or without.
int GObjPC_4F0A00(CGObjPC* pPC, BYTE byKind)
{
    if (!pPC->IsPC())
        return 0;
    CCmdSource* pSource = pPC->m_pCmdSource;
    if (!pSource)
        return 0;
    BYTE byExtra = 0;
    if (byKind == 0)
        byExtra = 4;
    else if (byKind == 1)
        byExtra = 3;
    else
        BSAssertFail();
    SYSTEMTIME time;
    if (((CCmdSrcNet*)pSource)->GetExtra(byExtra, (DWORD*)&time) != 1)
        return 0;
    CMsg* pMsg = pPC->AllocMsgForPeer(0x3405);
    pMsg->WriteBytes(&byKind, 1);
    DWORD dwPacked;
    pMsg->WriteBytes(SystemTime_Pack(&time, &dwPacked), 4);
    pPC->SendMsgToPeer(pMsg);
    return 1;
}

// sub_4F0C90 (__stdcall; AJStateChanger::vf02): the delayed move of the storage update +0x2040
// (a job equipment moved between the equipment slots 0 .. 12 and the inventory 13 .. 111). A
// state changer job 14 of kind 2 sets the free battle team instead. Equipment going off is
// checked by its slot 301 (a job suit also clears the trijob state 0x40) and goes to the first
// empty slot when the target is taken; equipment going on by slot 302 (the target must be
// empty). The move goes to the database (sub_50FA50); every failure answers 0xB034.
void GObjChar_4F0C90(CGObjChar* pChar)
{
    CGObjPC* pPC = static_cast<CGObjPC*>(pChar);
    WORD wResult = 1;
    BYTE* pJob = (BYTE*)pPC->m_AsyncJobMgr.FindJob(14);
    if (pJob && pJob[0x14] == 2)
    {
        GObjPC_SetFreeBattleTeam(pPC, pJob[0x18]);
        return;
    }
    STORAGE_UPDATE& update = pPC->m_StorageUpdate;
    CGStorage& inventory = pPC->m_Inventory;
    if (update.m_bySrcSlot == update.m_bySlot || update.m_bySrcSlot >= inventory.m_nSize ||
        update.m_bySlot >= inventory.m_nSize)
    {
        GObjPC_SendError(pPC, 0xB034, 0x1806);
        return;
    }
    CGItem* pItem = inventory.GetItem(update.m_bySrcSlot);
    if (!pItem)
    {
        GObjPC_SendError(pPC, 0xB034, 2);
        return;
    }
    if (!pItem->IsJobEquip())
    {
        GObjPC_SendError(pPC, 0xB034, 0x1806);
        return;
    }

    if (update.m_bySrcSlot < 13)
    {
        if (update.m_bySlot >= 13 && update.m_bySlot < 0x70)
        {
            if (!pItem->CheckUnequip(&wResult))
            {
                if (wResult != 1)
                    GObjPC_SendError(pPC, 0xB034, wResult);
                return;
            }
            if (pItem->IsJobSuit() == 1)
                GObjPC_SendTrijobState(pPC, 0x40);
            if (inventory.GetItem(update.m_bySlot))
            {
                BYTE bySlot = GStorage_FindFirstEmptySlot(&inventory, 13);
                if (bySlot == 0xFF)
                {
                    GObjPC_SendError(pPC, 0xB034, 0x1807);
                    return;
                }
                update.m_bySlot = bySlot;
                update.m_byMoveType = 0;
            }
        }
    }
    else if (update.m_bySrcSlot < 0x70 && update.m_bySlot < 13)
    {
        if (!pItem->CheckEquip(&wResult))
        {
            if (wResult != 1)
                GObjPC_SendError(pPC, 0xB034, wResult);
            return;
        }
        if (inventory.GetItem(update.m_bySlot))
        {
            GObjPC_SendError(pPC, 0xB034, 2);
            return;
        }
    }

    update.m_byMoveType = 0;
    if (!inventory.MoveItem(update.m_bySrcSlot, update.m_bySlot))
    {
        GObjPC_SendError(pPC, 0xB034, 2);
        return;
    }
    wResult = StorageUpdate_Post(&update);
    if (wResult != 1)
        GObjPC_SendError(pPC, 0xB034, wResult);
}

// sub_4F0E90 (__thiscall player, team pushed; sub_4F0C90): the free battle team (kept below 6)
// and 0xB516 (1, the player, the team) to the region.
void GObjPC_SetFreeBattleTeam(CGObjPC* pPC, BYTE byTeam)
{
    if (byTeam < 6)
        pPC->m_byFreeBattleTeam = byTeam;
    CMsg* pMsg = GameMsg_Alloc(0xB516);
    BYTE byOne = 1;
    pMsg->WriteBytes(&byOne, 1);
    pMsg->WriteBytes(&pPC->m_dwGameID, 4);
    pMsg->WriteBytes(&byTeam, 1);
    GObj_SendToRegion(pPC, pMsg);
}

// sub_4F10D0 (character in eax, the structure value pushed; sub_4AD8E0): the reference of the
// value (the map +0xD0) and slot 28 of 0xCC387C between the place of the character and its
// place +0x2284 with the reference's +0xDC.
BOOL GObjChar_CanUseStructure(CGObjChar* pChar, DWORD dwValue)
{
    const BYTE* pRef = GameReferenceData_Find0D0(GetSingleton_CGameReferenceData(), dwValue);
    if (!pRef)
        return FALSE;
    CGObjPC* pPC = static_cast<CGObjPC*>(pChar);
    return g_pRegionManager->Slot28(&GObj_Place(pChar), &pPC->m_Place2284,
                                    *(const DWORD*)(pRef + 0xDC)) ? TRUE : FALSE;
}

// sub_4F1130 (player in edi, result pushed; sub_58D480): 0x3047 unless the weapon's reference
// (+0x320) allows the siege authority of the player in his guild (+0x1CBC).
void GObjPC_CheckSiegeWeaponAuthority(CGObjPC* pPC, WORD* pwResult)
{
    CGItem* pWeapon = pPC->m_Inventory.GetItem(6);
    if (pWeapon)
    {
        const BYTE* pRef = (const BYTE*)pWeapon->m_pRecord->m_pRefObj;
        CGuildCommon* pGuild = (CGuildCommon*)pPC->m_pGuildMember;
        if (pRef && pGuild)
        {
            CGuildMember* pMember = pGuild->FindMember((DWORD)pPC->GetID64());
            if (pMember && (GuildMember_GetSiegeAuthority(pMember) & pRef[0x320]))
                return;
        }
    }
    *pwResult = 0x3047;
}
