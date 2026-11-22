#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/Manager_D6A9B0.h"
#include "SR_GameServer/GObjPC.h"

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/TrainingCampCommon.h"
#include "SR_ShardManager/PackedDateTime.h"   // the game server copy 0x4F9320
#include "SR_GameServer/AsyncQuery_GDBSelector.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/PCClientConfig.h"
#include "SR_GameServer/EventArg.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameTime.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GCharAutoCommandActor.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/GItemExpendableUse.h"   // QuestManager_FindQuestByName
#include "SR_GameServer/GObjNPCNPC.h"
#include "SR_GameServer/GObjPCProvidedA.h"
#include "SR_GameServer/GObjPCProvidedB.h"
#include "SR_GameServer/GObjPCTokenMap.h"        // Timestamp_GetSpanToNow
#include "SR_GameServer/GObjPCState.h"
#include "SR_GameServer/GObjPC_Calls.h"       // QuestMgr_FindQuestData, ..
#include "SR_GameServer/GObjPC_Social.h"
#include "SR_GameServer/GObjPC_StorageMsg.h"    // Msg_WriteStorageUpdate
#include "SR_GameServer/GStorageOP.h"
#include "ServerCommon/Guild.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/MsgStream.h"
#include "SR_GameServer/SiegeFortressCommon.h"      // CSiegeFortressMgr::WriteGuildInfo
#include "SR_GameServer/StorageUpdate.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/TrainingCamp.h"           // CTrainingCamp::AttachPC
#include "SR_GameServer/WhisperManager.h"

extern IBSNet* g_pBSNet;

// GObjPC_Enter.cpp: the end of the world entry of a player (CGame::EnterWorld, slot 391): the
// two-handed weapon taken off a shield, the loaded COS, the enter-world event, the guild, the
// training camp buffs, the siege fortress notices (0x385F) and the silk query.

// ---------------------------------------------------------------------------------------------
// The siege fortress notices (0x385F)

// sub_4E04D0 (player in ebx; CGObjPC::vf391): the fortress data of the player's guild.
void GObjPC_SendFortressGuildInfo(CGObjPC* pPC)
{
    CMsg* pMsg = pPC->AllocMsgForPeer(0x385F);
    CMsgStream stream(pMsg);
    CSiegeFortressMgr* pMgr = GetSingleton_CSiegeFortressMgr();
    pMgr->WriteGuildInfo(&stream, GObjPC_GetGuildID(pPC));
    stream.Detach(pMsg);
    pPC->SendMsgToPeer(pMsg);
}

// sub_4E05A0 (player in ebx, fortress pushed; CGObjPC::vf391): sent only when the manager wrote
// something, else the message goes back to the network engine.
void GObjPC_SendFortressInfoA(CGObjPC* pPC, DWORD dwFortress)
{
    CMsg* pMsg = pPC->AllocMsgForPeer(0x385F);
    CMsgStream stream(pMsg);
    BOOL bWritten = GetSingleton_CSiegeFortressMgr()->Sub635190(&stream,
                                               dwFortress, pPC);
    stream.Detach(pMsg);
    if (bWritten)
        pPC->SendMsgToPeer(pMsg);
    else
        g_pBSNet->ReleaseMsg(pMsg);
}

// sub_4E0680 (player in ebx, fortress pushed; CGObjPC::vf391 while a siege runs): always sent.
void GObjPC_SendFortressInfoB(CGObjPC* pPC, DWORD dwFortress)
{
    CMsg* pMsg = pPC->AllocMsgForPeer(0x385F);
    CMsgStream stream(pMsg);
    GetSingleton_CSiegeFortressMgr()->Sub635170(&stream, dwFortress);
    stream.Detach(pMsg);
    pPC->SendMsgToPeer(pMsg);
}

// sub_4E0750 (player in ebx, fortress pushed; CGObjPC::vf391 while a siege runs): as
// GObjPC_SendFortressInfoA with the player passed to the manager.
void GObjPC_SendFortressInfoC(CGObjPC* pPC, DWORD dwFortress)
{
    CMsg* pMsg = pPC->AllocMsgForPeer(0x385F);
    CMsgStream stream(pMsg);
    BOOL bWritten = GetSingleton_CSiegeFortressMgr()->Sub6351C0(pPC, &stream,
                                               dwFortress);
    stream.Detach(pMsg);
    if (bWritten)
        pPC->SendMsgToPeer(pMsg);
    else
        g_pBSNet->ReleaseMsg(pMsg);
}

// ---------------------------------------------------------------------------------------------
// The world entry

// sub_4DF6B0 (__stdcall; CGame::EnterWorld): a two-handed weapon (a bow, a crossbow, or a weapon
// of the TypeID groups 0x2000 / 0x2800) next to a shield is moved into the first empty slot from
// 13 (operation 0 from slot 7, through slot 386); the loaded COS are spawned, the event 23 of
// kind 1 fired, slot 81 (30, 0, 0) and slot 323 (1).
void __stdcall GObjPC_OnEnteredWorld(CGObjPC* pPC)
{
    CGItem* pWeapon = pPC->m_Inventory.GetItem(6);
    CGItem* pShield = pPC->m_Inventory.GetItem(7);
    if (pWeapon && pShield)
    {
        BOOL bBow = pWeapon->IsBow();
        BOOL bCrossBow = pWeapon->IsCrossBow();
        BOOL bTwoHanded = FALSE;
        if (pWeapon->IsWeapon())
        {
            WORD wTypeID;
            if ((*pWeapon->GetTID(&wTypeID) & 0xF800) == 0x2000)
            {
                bTwoHanded = TRUE;
            }
            else
            {
                WORD wTypeID2;
                if ((*pWeapon->GetTID(&wTypeID2) & 0xF800) == 0x2800)
                    bTwoHanded = TRUE;
            }
        }
        if ((bBow || bCrossBow || bTwoHanded) && pShield->IsShield())
        {
            BYTE bySlot = GStorage_FindFirstEmptySlot(&pPC->m_Inventory, 13);
            if (bySlot == 0xFF)
            {
                LogPrintf(0x2000001,
                          "Char[%s] disarmed 2-hands weapon, but there are no empty slot!",
                          pPC->GetCharName());
            }
            else
            {
                STORAGE_UPDATE update;
                update.m_byOperation = 0;
                update.m_bySrcSlot = 7;
                update.m_bySlot = bySlot;
                update.m_wCount = 1;
                CMsg msg;
                msg.Reset(0);
                Msg_WriteStorageUpdate(&msg, &update, 0);
                pPC->StorageOperation((DWORD)&msg);
            }
        }
    }

    pPC->m_COSManager.SpawnLoaded();
    if (pPC->m_EventHandlers.IsEventBlocked(1, 23) != TRUE)
    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)pPC);
        pPC->m_EventHandlers.Fire(1, 23, &arg);
    }
    pPC->RaiseEvent2(30, 0, NULL);
    pPC->NotifyRelations(1);
}

// CGObjPC::vf391 (0x4DF9E0; the name of the CGObjChar slot is kept): the player is in the world.
// 0 (asserted) without a command source, or when the camp buff of slot 0 of a leader is gone
// (asserted only without the member record). Else 1 after CGObjChar's slot 391.
int CGObjPC::OnTownGuardCreated()
{
    if (!m_pCmdSource)
    {
        BSAssertFail();
        return 0;
    }
    SkillBlock_Sub59ACD0(&m_SkillBlock);
    GObjChar_4E0C10(this, 1);
    m_pCmdSource->Register();
    SendCharStats();
    if (IsGM())
    {
        SetBodyMode(4, 0xFF, 0.0f, 0);
    }
    else
    {
        CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
        GOBJ_POSITION pos;
        CGameWorld* pWorld = pMgr->FindWorld(*(const WORD*)GetWorldID(&pos));
        if (pWorld)
        {
            SetBodyMode(2, 0, pWorld->Slot28(), 0);
        }
        else
        {
            BSAssertFail();
            SetBodyMode(2, 0, 6.0f, 0);    // flt_B45B78
        }
    }

    // The guild of the record: the member, 0x34B3, the guild data (0x3101 in parts), 0x34B4, the
    // alliance (0x3102), 0x3109 and the guild notice (sub_4EA2F0).
    CInstancePC* pRecord = (CInstancePC*)m_pRecord;
    if (pRecord->GuildID)
    {
        CGuild* pGuild = GetSingleton_CGuildManager()->FindGuild(pRecord->GuildID);
        if (pGuild)
        {
            pGuild->AttachPC(this);
            SendMsgToPeer(AllocMsgForPeer(0x34B3));
            g_PCDataBuffer.nSize = 0;
            g_PCDataBuffer.dw08 = 0;
            CMsgStream& stream = static_cast<CMsgStream&>(g_PCDataStream);
            stream.AttachBuffer(&g_PCDataBuffer);
            Guild_WriteToStream(pGuild, &stream, 0xFF);
            stream.DetachBuffer(&g_PCDataBuffer);
            GObjPC_SendBufferSplit(&g_PCDataBuffer, this, 0x3101);
            SendMsgToPeer(AllocMsgForPeer(0x34B4));
            CGuildManager* pGuildMgr = GetSingleton_CGuildManager();
            void* pAlliance = pGuildMgr->FindAlliance(Guild_GetAllianceID(pGuild));
            if (pAlliance)
            {
                CMsg* pMsg = AllocMsgForPeer(0x3102);
                ((CAlliance*)pAlliance)->WriteToMsg(pMsg);
                SendMsgToPeer(pMsg);
            }
            if (Guild_GetByte44(pGuild) > 0)
            {
                CMsg* pMsg = AllocMsgForPeer(0x3109);
                Guild_WriteSlot8(pGuild, pMsg);
                SendMsgToPeer(pMsg);
            }
            GObjPC_SendGuildInfo(this);
        }
    }

    // The training camp: its data (0x3C81), the leader step, the member, and the buffs of type 4
    // with a donor (0xB483: 1, the count, then minutes left of 1440, donor, points; an expired
    // buff is ended through sub_4E4580 kind 5).
    CTrainingCampCommon* pCamp = TrainingCampManager_FindCampByCharID(
        ((CInstancePC*)m_pRecord)->CharID, GetSingleton_CTrainingCampManager());
    if (pCamp)
    {
        static_cast<CTrainingCamp*>(pCamp)->AttachPC(this);
        CMsg* pMsg = AllocMsgForPeer(0x3C81);
        pCamp->WriteToMsg(pMsg, 0xFF);
        SendMsgToPeer(pMsg);
        if (pCamp->IsMemberLeader((DWORD)GetID64()) == 1)
            TrainingCamp_5DD8B0(pCamp);
        static_cast<CTrainingCamp*>(pCamp)->ReloadMemberBuffs(((CInstancePC*)m_pRecord)->CharID);
        TrainingCampMember* pMember = pCamp->FindMember((DWORD)GetID64());
        if (pMember && pMember->m_pRecord)
        {
            int nCount = pMember->CountDonorBuffs();
            if (nCount == -1)
            {
                LogPrintf(0x2000000, "Invalid Buff Count! (CharID:%d)", GetID64());
            }
            else if (nCount > 0)
            {
                CMsg* pBuffMsg = AllocMsgForPeer(0xB483);
                BYTE abHead[2];
                abHead[1] = (BYTE)nCount;
                abHead[0] = 1;
                pBuffMsg->WriteBytes(&abHead[0], 1);
                pBuffMsg->WriteBytes(&abHead[1], 1);
                int nWritten = 0;
                // BUG(GS-671): the loop runs while the index is <= the size (at() throws
                // out_of_range when the count is not reached inside the vector).
                for (DWORD i = 0;; )
                {
                    TrainingCampMemberBuffData* pBuff = pMember->m_vecBuff.at(i);
                    CInstanceTrainingCampBuffStatus* pBuffRec = pBuff->m_pRecord;
                    if (pBuffRec->BuffType == 4 && pBuffRec->DonorCharID)
                    {
                        TIMESTAMP_STRUCT start = pBuffRec->StartingTime;
                        LONG nMinutes = Timestamp_GetSpanToNow(2, &start);
                        int nLeft;
                        if (nMinutes < 1440)
                            nLeft = 1440 - nMinutes;
                        else
                            nLeft = 0;
                        pBuffRec = pBuff->m_pRecord;
                        pBuffMsg->WriteBytes(&nLeft, 4);
                        pBuffMsg->WriteBytes(&pBuffRec->DonorCharID, 4);
                        pBuffMsg->WriteBytes(&pBuffRec->RemainBuffPoint, 4);
                        if (nLeft <= 0)
                            GObjPC_4E4580(this, 5, 0, pBuff->m_pRecord->DonorCharID);
                        if (nCount == ++nWritten)
                            break;
                    }
                    ++i;
                    if (i > (DWORD)Vector3C_Size(pMember))
                        break;
                }
                SendMsgToPeer(pBuffMsg);
            }

            // A member with a buff of type 1 / 2: the buff of slot 0 (1 while minutes are left,
            // else 7) through sub_4E4410.
            if (pMember->m_dwBuffType12 == 1)
            {
                if (!pMember->m_pRecord)
                {
                    BSAssertFail();
                    return 0;
                }
                TrainingCampMemberBuffData* pFirst = pMember->GetSaveUpBuff();
                if (!pFirst || !pFirst->m_pRecord)
                    return 0;
                TIMESTAMP_STRUCT start = pFirst->m_pRecord->StartingTime;
                LONG nMinutes = Timestamp_GetSpanToNow(2, &start);
                int nLeft;
                if (nMinutes < 1440)
                    nLeft = 1440 - nMinutes;
                else
                    nLeft = 0;
                GObjPC_Sub4E4410(this, nLeft > 0 ? 1 : 7);
            }
        }
    }

    // The siege fortress notices.
    GObjPC_SendFortressGuildInfo(this);
    GOBJ_POSITION pos;
    if (GetSingleton_CGameWorldMgr()->IsSiegeWorld(*(const DWORD*)GetWorldID(&pos)))
    {
        GOBJ_POSITION pos2;
        GetSingleton_CGameWorldMgr()->Sub5F88C0(*(const DWORD*)GetWorldID(&pos2),
                                                this);
        CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
        GOBJ_POSITION pos3;
        DWORD dwFortress = pMgr->OnLoginInSiegeWorld(*(const WORD*)GetWorldID(&pos3));
        GObjPC_SendFortressInfoA(this, dwFortress);
        // The manager is asserted; the asm does not pass it (ecx is not set).
        if (GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
        {
            GObjPC_SendFortressInfoB(this, dwFortress);
            GObjPC_SendFortressInfoC(this, dwFortress);
        }
    }

    // The silk of the player (AQ_GDBSelector).
    AQ_GDBSelector* pJob = AQ_GDBSelector::Alloc();
    if (pJob->Init(GetJID()) == 1)
    {
        CMainProcess* pMain = GetSingleton_CMainProcess();
        pMain->PostJobToTask(pJob, pMain->m_apOverlapTask[0]);
    }
    else
    {
        pJob->ReturnToPool();
    }

    m_TimedJobMgr.Start();
    m_Block1F40.OnEnterWorld();
    GObjPC_SendTrijobState(this, 0x51);
    NotifyClientAPIconStatus();
    CGObjChar::OnTownGuardCreated();
    return 1;
}

// ---------------------------------------------------------------------------------------------
// The data of the world entry (sub_403020)

// sub_4E3BB0 (player in edi): the player data through g_PCDataStream (the attach / detach and
// the writes are inlined): the local packed time, slot 294 (mode 1), the 64-bit value +0x11 of
// the quest data of "QEVENT_GUIDE" (0 without), the JID, the flags (1 a GM, 2 a client of kind
// 3), the client configuration (sub_4F0E80), the whisper names, the world / layer and
// sub_6149E0; sent as 0x34A5, the data in parts (0x3013), 0x34A6.
void GObjPC_PrepareEnterWorld(CGObjPC* pPC)
{
    g_PCDataBuffer.nSize = 0;
    g_PCDataBuffer.dw08 = 0;
    CMsgStream& stream = static_cast<CMsgStream&>(g_PCDataStream);
    stream.AttachBuffer(&g_PCDataBuffer);
    DWORD dwNow = 0;
    PackedDateTime_GetLocal(&dwNow);
    stream.Write<DWORD>(dwNow);
    pPC->WriteToStream(&g_PCDataStream, 1);
    if (!g_pQuestManager)
        BSAssertFail();
    const BYTE* pQuest = QuestManager_FindQuestByName("QEVENT_GUIDE", g_pQuestManager);
    if (!pQuest)
        BSAssertFail();
    const BYTE* pData = QuestMgr_FindQuestData(&pPC->m_QuestManager,
                                               *(const DWORD*)(pQuest + 4));
    __int64 nValue;
    if (pData)
        nValue = *(const __int64*)(pData + 0x11);
    else
        nValue = 0;
    stream.Write<__int64>(nValue);        // ByteStream_WriteQword
    stream.Write<DWORD>(pPC->GetJID());
    BYTE byFlags = pPC->IsGM() != 0;
    if (GObjPC_IsClientKind3(pPC))
        byFlags |= 2;
    stream.Write<BYTE>(byFlags);
    GObjPC_SerializeClientConfig(pPC);
    pPC->m_WhisperMgr.Write();
    GOBJ_POSITION pos;
    stream.Write<DWORD>(*(const DWORD*)pPC->GetWorldID(&pos));
    if (!g_pManager_D6A9B0)
        BSAssertFail();
    g_pManager_D6A9B0->WriteToPCDataStream();
    stream.DetachBuffer(&g_PCDataBuffer);
    pPC->SendMsgToPeer(pPC->AllocMsgForPeer(0x34A5));
    GObjPC_SendBufferSplit(&g_PCDataBuffer, pPC, 0x3013);
    pPC->SendMsgToPeer(pPC->AllocMsgForPeer(0x34A6));
}

// sub_4E3EB0 (player in ebx): 0x3020 with the game ID and the game time (day, hour, minute).
void GObjPC_SendEnterWorldData(CGObjPC* pPC)
{
    CMsg* pMsg = pPC->AllocMsgForPeer(0x3020);
    pMsg->WriteBytes(&pPC->m_dwGameID, 4);
    CGameTime* pTime = &GetSingleton_CGame()->m_Time;
    pMsg->WriteBytes(&pTime->m_wDay, 2);
    pMsg->WriteBytes(&pTime->m_byHour, 1);
    pMsg->WriteBytes(&pTime->m_byMinute, 1);
    pPC->SendMsgToPeer(pMsg);
}

// CGObjPC::vf313 (0x4E3F30): the vital change of CGObjChar's slot 313 also goes to the client
// (0x3057: game ID, the dirty WORD +0xA0E, slot 310).
BYTE CGObjPC::SendVitalChange()
{
    BYTE byMode = CGObjChar::SendVitalChange();
    if (byMode)
    {
        CMsg* pMsg = AllocMsgForPeer(0x3057);
        pMsg->WriteBytes(&m_dwGameID, 4);
        pMsg->WriteBytes(&m_wDirty, 2);
        WriteVitalInfo(byMode, pMsg);
        SendMsgToPeer(pMsg);
    }
    return byMode;
}
