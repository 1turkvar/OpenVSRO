#include "GameServer/GObjPC.h"

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RecordT.h"
#include "ServerCommon/ShardInfo.h"
#include "GameServer/AsyncJob.h"
#include "GameServer/CmdSource.h"
#include "GameServer/FleaMarket.h"
#include "GameServer/Game.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GCharAutoCommandActor.h"
#include "GameServer/GItemExpendableUse.h"
#include "GameServer/GObjExtern.h"
#include "GameServer/GObjPCProvidedA.h"
#include "GameServer/GObjPCRecord.h"        // InstancePC_SetPosition
#include "GameServer/GObjPCState.h"
#include "GameServer/GObjPC_Calls.h"       // GObjPC_NotifyTrainingCamp*
#include "GameServer/GObjPC_Exp.h"         // Guild_GatherSkillPoints
#include "GameServer/GStorageOP.h"
#include "GameServer/MapFind.h"
#include "GameServer/TradeMgr.h"

// GObjPC_World.cpp: a player in the game world: the position saved into the record, the return
// points, the move to another place (slot 222), the leave of the world (the trade, the stall,
// the party, the guild, the COS) and the revive / return to town.

namespace
{

inline CInstancePC* PCRecord(CInstanceObj* pRecord)
{
    return (CInstancePC*)pRecord;
}

// The world / layer of the object (CGObj +0x78) as the DWORD of slot 5.
inline DWORD WorldLayerOf(CGObj* pObj)
{
    GOBJ_POSITION pos;
    return *(const DWORD*)pObj->GetWorldID(&pos);
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The play time

// sub_4DEE90 (player in esi, the WORD of the 0x7803 request pushed): below the first hour of the
// meter rate the drop rate (+0x2280) is 1.0, below the second 0.5, else 0.
void GObjPC_SetEnterGameValue(CGObjPC* pPC, WORD wValue)
{
    BYTE* pHours = MeterRateConfig_GetStatic();
    int nStep;
    if (wValue > 3600 * pHours[0])
        nStep = (wValue > 3600 * pHours[1]) + 1;
    else
        nStep = 0;
    switch (nStep)
    {
    case 0:
        pPC->m_fDropRate = 1.0f;
        break;
    case 1:
        pPC->m_fDropRate = 0.5f;
        break;
    case 2:
        pPC->m_fDropRate = 0.0f;
        break;
    default:
        BSAssertFail();
        break;
    }
}

// ---------------------------------------------------------------------------------------------
// Leaving the world

// sub_4DEF00 (player in eax; CGObjPC::vf222, sub_4DEF90, sub_50EF70): the open trade is closed
// (error 0x182B), the stall closed (0x3C15 for its owner) and an open market search (state
// byte 6 is 9) ended.
void GObjPC_CloseTradeAndStall(CGObjPC* pPC)
{
    if (pPC->m_dwTradeID)
    {
        GetSingleton_CTradeMgr()->CloseTradeSession(pPC->m_dwGameID, pPC->m_dwTradeID, 0x182B);
        pPC->m_dwTradeID = 0;
    }
    if (pPC->m_pStall)
    {
        if (GObjPC_IsFMarketOwner(pPC) == 1)
            GObjPC_CloseOwnFMarket(pPC, 0x3C15);
        else
            GObjPC_LeaveFMarket(pPC);
        pPC->m_pStall = NULL;
    }
    if (pPC->m_pLifeState[PC_STATE_TRADE] == 9)
        GObjPC_EndOpenMarketSearch(pPC);
}

// sub_4DEF90 (player in eax, reason in bl; sub_4DF050): the guild value +0x2184 given back, the
// party left (mode 3, 1 for reason 4), the guild member and the training camp let go, slot 157
// (12, 0) and the COS follow.
void GObjPC_LeaveWorldMembers(CGObjPC* pPC, BYTE byReason)
{
    if ((int)pPC->m_dw2184 > 0 && pPC->m_pGuildMember)
    {
        GetSingleton_CGuildManager();
        Guild_GatherSkillPoints(pPC, (int)pPC->m_dw2184);
        pPC->m_dw2184 = 0;
    }
    GObjPC_LeaveParty(pPC, 2 * (byReason != 4) + 1);
    pPC->m_pParty = NULL;
    GetSingleton_CGuildManager();
    GObjPC_GuildSub5C6080(pPC);
    pPC->m_pGuildMember = NULL;
    GObjPC_NotifyTrainingCampExpBuff(pPC, 1);
    GObjPC_NotifyTrainingCampBuffs(pPC, 1);
    GetSingleton_CTrainingCampManager();
    GObjPC_TrainingCampSub5DEE80(pPC);
    pPC->m_pTrainingCamp = NULL;
    GObjPC_CloseTradeAndStall(pPC);
    pPC->BackupData(12, 0);
    pPC->m_COSManager.RemoveAll(byReason);
}

// sub_4E0050 (player in edx, reason pushed; sub_4DF050): byte 0x11 becomes 2 / 3 / 5 (reason 2,
// 3, other) and the command source unregisters. 0 (asserted) without a command source, else 1.
int GObjPC_ReleaseCmdSource(CGObjPC* pPC, BYTE byReason)
{
    if (!pPC->m_pCmdSource)
    {
        BSAssertFail();
        return 0;
    }
    BYTE byState;
    if (byReason == 2)
        byState = 2;
    else if (byReason == 3)
        byState = 3;
    else
        byState = 5;
    GObjChar_4E0C10(pPC, byState);
    pPC->m_pCmdSource->Unregister();
    return 1;
}

// sub_4DF050 (player in ecx, reason pushed; AQ_StorageUpdater::vf07, CGObjChar::vf382 / vf385,
// CloseTradeSession, Exchange, SellFMarketItem, sub_417A80, sub_417B30): a player in the world
// (byte 0x11 is 1 or 4) leaves: the inventories are checked (logged), a battle arena world
// ends his game (reason 4), the open market is let go, the place to log in again is saved
// (the return point of a dead player, the current place for reason 4, both only in a world one
// can return to on layer 1), the members leave, the life state becomes 3, the record is marked
// dirty (group 6) when it is clean, and the command source unregisters. Then sub_5D7580 of the
// messenger manager.
void GObjPC_Disconnect(CGObjPC* pPC, int nReason)
{
    BYTE byReason = (BYTE)nReason;
    BYTE byState = pPC->m_pLifeState[PC_STATE_11];
    if (byState == 1 || byState == 4)
    {
        if (!GStorage_CheckEquipsetIntegrity(&pPC->m_Inventory))
            LogPrintf(0x2000000, " CheckEquipsetIntegrity is failed!!!");
        if (!GStorage_CheckAvatarsetIntegrity(&pPC->m_AvatarInventory))
            LogPrintf(0x2000000, " CheckAvatarsetIntegrity is failed!!!");

        if (byReason == 4)
        {
            CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
            if (GameWorldMgr_Sub5F6C90(pMgr, WorldLayerOf(pPC)))
                BattleArenaMgr_Sub669C20(GetSingleton_CBattleArenaManager(), 4, pPC);
        }

        GObjPC_EndOpenMarketSearch(pPC);
        pPC->m_OpenMarketAgent.Clear();

        if (pPC->GetLifeState() == 2)
        {
            if (GameWorldMgr_CanReturnTo(GetSingleton_CGameWorldMgr(),
                                         pPC->m_WorldContext.m_wWorldID) == 1 &&
                pPC->m_WorldContext.m_wLayerID == 1)
            {
                float afPos[3] = { 0.0f, 0.0f, 0.0f };
                WORD wRegion = 0;
                DWORD dwWorld = 0;
                GObjPC_GetReturnPoint(pPC, &wRegion, afPos, &dwWorld);
                PCRecord(pPC->m_pRecord)->SetColumn(&InstancePCData::WorldID, (short)dwWorld);
                PCRecord(pPC->m_pRecord)->SetColumn(&InstancePCData::LatestRegion, (short)wRegion);
                InstancePC_SetPosition(PCRecord(pPC->m_pRecord), afPos);
            }
        }
        else if (byReason == 4)
        {
            if (GameWorldMgr_CanReturnTo(GetSingleton_CGameWorldMgr(),
                                         pPC->m_WorldContext.m_wWorldID) == 1 &&
                pPC->m_WorldContext.m_wLayerID == 1)
            {
                CInstancePC* pRec = PCRecord(pPC->m_pRecord);
                pRec->SetColumn(&InstancePCData::LatestRegion,
                                (short)pPC->m_WorldContext.m_wRegionID);
                InstancePC_SetPosition(PCRecord(pPC->m_pRecord), &pPC->m_WorldContext.m_fX);
                PCRecord(pPC->m_pRecord)->SetColumn(&InstancePCData::WorldID,
                                                    (short)pPC->m_WorldContext.m_wWorldID);
            }
        }

        GObjPC_LeaveWorldMembers(pPC, byReason);
        pPC->SetLifeState(3, 0xFF, 0.0f);
        CDBRecord* pRecord = pPC->m_pRecord;
        if (pRecord->m_qwDirty == 0)
            pRecord->m_qwDirty |= 0x40;
        if (byReason != 2 && byReason != 3 && byReason != 4)
            BSAssertFail();
        GObjPC_ReleaseCmdSource(pPC, byReason);
    }
    GObjPC_MessengerSub5D7580(pPC, GetSingleton_CMessengerMgr());
}

// ---------------------------------------------------------------------------------------------
// The return points

// sub_4E2570 (player in eax, the game ID of the other player pushed; sub_4DF290): the element at
// the lower bound of the game ID in the map +0x2030 is erased.
void GObjPC_EraseFromMap2030(CGObjPC* pPC, DWORD dwGameID)
{
    std::map<DWORD, PC_MAP2030_VALUE>& map = pPC->m_map2030;
    std::map<DWORD, PC_MAP2030_VALUE>::iterator it = map.lower_bound(dwGameID);
    // BUG(GS-670): the element at the lower bound is erased without comparing its key, so a
    // missing game ID erases the next larger one.
    if (it != map.end())
        map.erase(it);
}

// sub_4DF290 (character in eax, mode pushed; AJStateChanger::vf02, CBattleArenaInfo::vf04,
// CGObjPC::vf416, the flag world checker, sub_4154D0, sub_49FF20, sub_4F2B50, sub_50FEE0): a
// moving player stops; the last attacker, the lost experience and byte +0x1CB4 are cleared;
// the PK partners of state 1 drop the player and the PK state becomes 0, state 2 only empties
// the map. Mode 1 revives the player where he is (every status ends, life state 1, motion 0,
// body mode 2 for 11 s in a siege world or 6 s, 1 HP back); otherwise every status ends and
// the player moves to his return point when its region exists and the world can be returned to.
void GObjChar_ReturnToTown(CGObjChar* pChar, int nZero)
{
    CGObjPC* pPC = static_cast<CGObjPC*>(pChar);
    if (pPC->IsMoving() == 1)
        pPC->StopMove(pPC->GetMoveAngle(), 1);

    float afPos[3] = { 0.0f, 0.0f, 0.0f };
    WORD wRegion = 0;
    DWORD dwWorld = 0;
    pPC->m_dwLastAttackerID = 0;
    pPC->m_dwLostExp = 0;
    *(BYTE*)&pPC->m_dw1CB4 = 0;

    if (pPC->m_pLifeState[PC_STATE_PK] == 1)
    {
        if (pPC->m_map2030.size())
        {
            std::map<DWORD, PC_MAP2030_VALUE>::iterator it = pPC->m_map2030.begin();
            for (; it != pPC->m_map2030.end(); ++it)
            {
                CGObjChar* pOther = Game_FindObjectByID(it->first);
                if (pOther)
                    GObjPC_EraseFromMap2030(static_cast<CGObjPC*>(pOther), pPC->m_dwGameID);
            }
            pPC->m_map2030.clear();
        }
        GObjPC_SetPKState(pPC, 0);
    }
    if (pPC->m_pLifeState[PC_STATE_PK] == 2 && pPC->m_map2030.size())
        pPC->m_map2030.clear();

    if (nZero == 1)
    {
        pPC->m_AbnormalStatus.ClearAll();
        pPC->SetLifeState(1, 0xFF, 0.0f);
        pPC->SetMotionState(0, 0xFF, 0.0f);
        float fTime = GameWorldMgr_5F88F0(GetSingleton_CGameWorldMgr(), WorldLayerOf(pPC))
                      ? 11.0f : 6.0f;
        pPC->SetBodyMode(2, 0, fTime, 0);
        pPC->Recover(1, 0, 8);
        SkillBlock_Sub59ACD0(&pPC->m_SkillBlock);
        return;
    }

    pPC->m_AbnormalStatus.ClearAll();
    GObjPC_GetReturnPoint(pPC, &wRegion, afPos, &dwWorld);
    if (!wRegion)
        return;
    if (!MapFindValue(GameReferenceData_GetRegionMap(GetSingleton_CGameReferenceData()), wRegion))
        return;
    if (!GameWorldMgr_CanReturnTo(GetSingleton_CGameWorldMgr(), (WORD)dwWorld))
        return;
    DWORD dwWorldLayer;
    WORD wWorld = (WORD)dwWorld;
    if (wWorld >= 0xFFFF)
        BSAssertFail();
    ((WORD*)&dwWorldLayer)[0] = wWorld;
    ((WORD*)&dwWorldLayer)[1] = 1;
    pPC->MoveTo(&dwWorldLayer, wRegion, afPos[0], afPos[1], afPos[2], 2);
}

// sub_4E0130 / sub_4E01C0 (position in eax, region in edx, character in ecx, world pushed): the
// teleport point (TelRegion / TelPos / TelWorldID) and the death point (DiedRegion /
// DiedPos / DiedWorldID) of the record. FALSE (region and position 0) without one.
BOOL GObjChar_GetReturnPointA(CGObjChar* pChar, WORD* pwRegion, float* pPos, WORD* pwWorld)
{
    *pwRegion = 0;
    pPos[0] = 0.0f;
    pPos[1] = 0.0f;
    pPos[2] = 0.0f;
    if (!PCRecord(pChar->m_pRecord)->TelRegion)
        return FALSE;
    CInstancePC* pRec = PCRecord(pChar->m_pRecord);
    *pwRegion = pRec->TelRegion;
    pPos[0] = pRec->TelPosX;
    pPos[1] = pRec->TelPosY;
    pPos[2] = pRec->TelPosZ;
    *pwWorld = pRec->TelWorldID;
    return TRUE;
}

BOOL GObjChar_GetReturnPointB(CGObjChar* pChar, WORD* pwRegion, float* pPos, WORD* pwWorld)
{
    *pwRegion = 0;
    pPos[0] = 0.0f;
    pPos[1] = 0.0f;
    pPos[2] = 0.0f;
    if (!PCRecord(pChar->m_pRecord)->DiedRegion)
        return FALSE;
    CInstancePC* pRec = PCRecord(pChar->m_pRecord);
    *pwRegion = pRec->DiedRegion;
    pPos[0] = pRec->DiedPosX;
    pPos[1] = pRec->DiedPosY;
    pPos[2] = pRec->DiedPosZ;
    *pwWorld = pRec->DiedWorldID;
    return TRUE;
}

// sub_4E00F0 (player in eax, region in esi, position in ecx, world pushed; CWicket::vf05,
// sub_51C050): the saved place of the record (LatestRegion, Pos, WorldID).
void GObjPC_GetSavedPlace(CGObjPC* pPC, WORD* pwRegion, float* pPos, WORD* pwWorld)
{
    *pwRegion = PCRecord(pPC->m_pRecord)->LatestRegion;
    CInstancePC* pRec = PCRecord(pPC->m_pRecord);
    pPos[0] = pRec->PosX;
    pPos[1] = pRec->PosY;
    pPos[2] = pRec->PosZ;
    *pwWorld = pRec->WorldID;
}

// sub_4E0A40 (record in edi, region in esi; position, world pushed; sub_4E08A0, sub_4F2B50,
// sub_513590): the point of a teleport record (asserted).
void GObjPC_GetTeleportPoint(const void* pTeleport, WORD* pwRegion, float* pPos, WORD* pwWorld)
{
    if (!pTeleport)
        BSAssertFail();
    AJPointRecord_Get48((const AJ_POINT_RECORD*)pTeleport, pPos, pwRegion, pwWorld);
}

// sub_4E08A0 (player in ebx; sub_403020, sub_4DF050, sub_4DF290): the return point. During a
// siege in a siege world it is the world's (CGameWorld slot 36; else the saved place); otherwise
// the teleport of the appointed gate (AppointedTeleport), the saved place for an unknown gate
// (logged).
void GObjPC_GetReturnPoint(CGObjPC* pPC, WORD* pwRegion, float* pPos, DWORD* pdwWorld)
{
    WORD* pwWorld = (WORD*)pdwWorld;
    if (SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()) == 1 &&
        GameWorldMgr_5F88F0(GetSingleton_CGameWorldMgr(), WorldLayerOf(pPC)) == 1)
    {
        CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
        GOBJ_POSITION pos;
        CGameWorld* pWorld = GameWorldMgr_FindWorld(pMgr, pPC->GetWorldID(&pos)->wGameWorldID);
        if (GameWorld_GetReturnPoint(pWorld, pPC, pwWorld, pwRegion, pPos))
            return;
        CInstancePC* pRec = PCRecord(pPC->m_pRecord);
        *pwRegion = pRec->LatestRegion;
        pPos[0] = PCRecord(pPC->m_pRecord)->PosX;
        pPos[1] = PCRecord(pPC->m_pRecord)->PosY;
        pPos[2] = PCRecord(pPC->m_pRecord)->PosZ;
        *pwWorld = PCRecord(pPC->m_pRecord)->WorldID;
        return;
    }

    int nGate = PCRecord(pPC->m_pRecord)->AppointedTeleport;
    const BYTE* pRefObj = GameReferenceData_FindObj(GetSingleton_CGameReferenceData(), nGate);
    if (pRefObj)
    {
        const void* pTeleport = *(const void* const*)(pRefObj + 0x190);
        if (pTeleport)
        {
            GObjPC_GetTeleportPoint(pTeleport, pwRegion, pPos, pwWorld);
            return;
        }
    }
    else
    {
        BSAssertFail();
    }
    LogPrintf(0x2000000, "someone designated unknown teleport gate: %d", nGate);
    *pwRegion = PCRecord(pPC->m_pRecord)->LatestRegion;
    pPos[0] = PCRecord(pPC->m_pRecord)->PosX;
    pPos[1] = PCRecord(pPC->m_pRecord)->PosY;
    pPos[2] = PCRecord(pPC->m_pRecord)->PosZ;
    *pwWorld = PCRecord(pPC->m_pRecord)->WorldID;
}

// CGObjPC::vf153 (0x4E0250): in a world one can return to, the saved place becomes the teleport
// point (TelRegion / TelPos / TelWorldID, group 11).
void CGObjPC::SaveCurPosAsLastTelPosition()
{
    if (!GameWorldMgr_CanReturnTo(GetSingleton_CGameWorldMgr(), PCRecord(m_pRecord)->WorldID))
        return;
    CInstancePC* pRec = PCRecord(m_pRecord);
    pRec->SetColumn(&InstancePCData::TelRegion, pRec->LatestRegion);
    PCRecord(m_pRecord)->SetColumn(&InstancePCData::TelPosX, PCRecord(m_pRecord)->PosX);
    PCRecord(m_pRecord)->SetColumn(&InstancePCData::TelPosY, PCRecord(m_pRecord)->PosY);
    PCRecord(m_pRecord)->SetColumn(&InstancePCData::TelPosZ, PCRecord(m_pRecord)->PosZ);
    pRec = PCRecord(m_pRecord);
    pRec->SetColumn(&InstancePCData::TelWorldID, pRec->WorldID);
}

// sub_4E0330 (player in esi; CGObjPC::vf306 / vf307): in a world one can return to, the saved
// place becomes the death point (DiedRegion / DiedPos / DiedWorldID, group 12).
void GObjPC_SaveDeathPoint(CGObjPC* pPC)
{
    if (GameWorldMgr_CanReturnTo(GetSingleton_CGameWorldMgr(),
                                 PCRecord(pPC->m_pRecord)->WorldID) != 1)
        return;
    CInstancePC* pRec = PCRecord(pPC->m_pRecord);
    pRec->SetColumn(&InstancePCData::DiedRegion, pRec->LatestRegion);
    PCRecord(pPC->m_pRecord)->SetColumn(&InstancePCData::DiedPosX, PCRecord(pPC->m_pRecord)->PosX);
    PCRecord(pPC->m_pRecord)->SetColumn(&InstancePCData::DiedPosY, PCRecord(pPC->m_pRecord)->PosY);
    PCRecord(pPC->m_pRecord)->SetColumn(&InstancePCData::DiedPosZ, PCRecord(pPC->m_pRecord)->PosZ);
    pRec = PCRecord(pPC->m_pRecord);
    pRec->SetColumn(&InstancePCData::DiedWorldID, pRec->WorldID);
}

// sub_4E0410 (position in eax, region in dx, world in cx, player pushed; sub_403020,
// sub_403730): the place of the player (layer 1) and of the record (group 5), then slot 157
// (0x80, 0).
void GObjPC_SetPosition(const float* pPos, WORD wRegion, DWORD dwWorld, CGObjPC* pPC)
{
    WORD wWorld = (WORD)dwWorld;
    pPC->m_WorldContext.m_wWorldID = wWorld;
    pPC->m_WorldContext.m_wLayerID = 1;
    pPC->m_WorldContext.m_wRegionID = wRegion;
    pPC->m_WorldContext.m_fX = pPos[0];
    pPC->m_WorldContext.m_fY = pPos[1];
    pPC->m_WorldContext.m_fZ = pPos[2];
    PCRecord(pPC->m_pRecord)->SetColumn(&InstancePCData::WorldID, (short)wWorld);
    PCRecord(pPC->m_pRecord)->SetColumn(&InstancePCData::LatestRegion, (short)wRegion);
    InstancePC_SetPosition(PCRecord(pPC->m_pRecord), pPos);
    pPC->BackupData(0x80, 0);
}

// CGObjPC::vf222 (0x4DF590): the move to another place. A region 0 or an unknown region fails
// (FALSE), a layer 0 asserts; the region's game server must be up. The trade and the stall
// close, slot 426 and LeaveWorld run, the target goes into the second context (+0xB8 ..), a
// world one can return to saves it into the record, and the player leaves (nMode).
int CGObjPC::MoveTo(DWORD* pdwWorldRegion, WORD wRegionID, float x, float y, float z, int nMode)
{
    if (!wRegionID)
        return 0;
    if (!((WORD*)pdwWorldRegion)[1])
    {
        BSAssertFail();
        return 0;
    }
    RefRegionData* pRegion =
        MapFindValue(GameReferenceData_GetRegionMap(GetSingleton_CGameReferenceData()), wRegionID);
    if (!pRegion)
        return 0;
    WORD wServerID = Game_GetGameServerIDByIndex(*((const BYTE*)pRegion + 0x10));
    if (!GetSingleton_CGame()->IsGameServerOnline(wServerID))
        return 0;

    GObjPC_CloseTradeAndStall(this);
    vf426();
    LeaveWorld();
    GameWorldContext& next = m_WorldContext.m_Context40;
    *(DWORD*)&next.m_wWorldID = *pdwWorldRegion;
    next.m_fX = x;
    next.m_fY = y;
    next.m_wRegionID = wRegionID;
    next.m_fZ = z;
    if (GameWorldMgr_CanReturnTo(GetSingleton_CGameWorldMgr(), *(WORD*)pdwWorldRegion) == 1)
    {
        // The position is passed as the address of the argument x (x, y, z follow it).
        float afPos[3] = { x, y, z };
        PCRecord(m_pRecord)->SetColumn(&InstancePCData::LatestRegion, (short)wRegionID);
        InstancePC_SetPosition(PCRecord(m_pRecord), afPos);
        PCRecord(m_pRecord)->SetColumn(&InstancePCData::WorldID, (short)next.m_wWorldID);
    }
    GObjPC_Disconnect(this, (BYTE)nMode);
    return 1;
}
