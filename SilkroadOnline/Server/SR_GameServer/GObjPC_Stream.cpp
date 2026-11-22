// The stream and message slots of CGObjPC (291 .. 294, 310): the spawn / character data of a
// player, the map +0x2030 and the buy-back list of the move state, the vital info.

#include "SR_GameServer/BattleArena.h"          // CBattleArenaManager::AreEnemies / WriteToStream
#include "SR_GameServer/GObjPC_Stream.h"

#include <string>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AsyncJobMgr.h"
#include "SR_GameServer/FlagWorld.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GCharAbnormalStatusMgr.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_Social.h"
#include "SR_GameServer/GStorageOP.h"
#include "ServerCommon/Guild.h"

namespace
{

// The asynchronous job type whose value (+0x10, chopped to a byte) is written for the state
// byte 0x13.
const BYTE ASYNC_JOB_STATE13 = 14;

} // namespace

// CGObjPC::vf294 (0x4E5A10): the record, the free battle team (mode 2 also AutoInvestExp), both
// inventories; mode 1 the skills, quests, spots and the block +0x22C0, mode 2 the transform
// (1 and its data, or 0); then slot 293. Modes other than 1 and 2 assert.
void CGObjPC::WriteToStream(CByteStream* pStream, int nMode)
{
    if (nMode != 1 && nMode != 2)
        BSAssertFail();
    m_pRecord->Write(pStream, nMode);
    pStream->Write<BYTE>(m_byFreeBattleTeam);
    if (nMode == 2)
        pStream->Write<BYTE>(((CInstancePC*)m_pRecord)->AutoInvestExp);
    GStorage_WriteToStream(&m_Inventory, pStream, nMode);
    GStorage_WriteToStream(&m_AvatarInventory, pStream, nMode);
    if (nMode == 1)
    {
        m_SkillBlock.WriteSkillListToStream(pStream);
        QuestManager_WriteToStream(pStream, &m_QuestManager);
        SpotManager_WriteToStream(pStream, &m_SpotManager);
        m_Block22C0.WriteToStream(pStream, nMode);
    }
    else if (m_Transform.pRefObj)
    {
        pStream->Write<BYTE>(1);
        if (m_Transform.pRefObj)
            PCTransform_Write(pStream, &m_Transform);
    }
    else
    {
        pStream->Write<BYTE>(0);
    }
    WriteStateToStream(pStream, nMode);
}

// CGObjPC::vf293 (0x4E5B00): after the base, the names (mode 2: the character name for job
// state 4, else the nickname; other modes both), the trijob block, the state bytes 0x0C, the
// ride state and 0x0D (the game ID of the ridden COS for ride state 1; a ride state 1 without
// a COS is logged and set to 0). Mode 2 adds the job, the teleport state, the trijob value,
// the guild name, for job state 4 the guild block, the stall of its owner and the value of the
// asynchronous job 14. Every mode ends with the arena (and without it the flag world) data.
void CGObjPC::WriteStateToStream(CByteStream* pStream, int nMode)
{
    CGObjChar::WriteStateToStream(pStream, nMode);
    if (nMode == 2)
    {
        const char* pszName = (GetJobState() == 4) ? GetCharName() : GetNickName();
        pStream->WriteString(pszName);
    }
    else
    {
        pStream->WriteString(GetCharName());
        pStream->WriteString(GetNickName());
    }
    m_Trijob.WriteToStream(pStream, nMode);

    BYTE byRide = m_pLifeState[0x0E];
    DWORD dwRideID = m_COSManager.GetRideID();
    if (byRide == 1 && !dwRideID)
    {
        LogPrintf(0x2000001, "On OBJ_RIDESTATE_RIDE state ride cos is null!!!");
        m_pLifeState[0x0E] = 0;
        byRide = 0;
    }
    BYTE by0D = m_pLifeState[0x0D];
    pStream->Write<BYTE>(m_pLifeState[0x0C]).Write<BYTE>(byRide).Write<BYTE>(by0D);
    if (byRide == 1)
        pStream->Write<DWORD>(dwRideID);

    if (nMode == 2)
    {
        BYTE byStall = m_pLifeState[6];
        pStream->Write<BYTE>(GetTeleportState()).Write<BYTE>(byStall);
        pStream->Write<BYTE>(GObjPC_GetTrijobValue(this));

        std::string strGuildName;
        if (m_pGuildMember)
            Guild_GetName((CGuild*)m_pGuildMember, &strGuildName);
        pStream->WriteString(strGuildName.c_str());

        if (GetJobState() == 4)
        {
            std::string strNickname;
            DWORD dwGuildCrest = 0;
            DWORD dwAllianceID = 0;
            DWORD dwAllianceCrest = 0;
            BYTE byAuthority = 0;
            BYTE byFlag = 0;
            if (m_pGuildMember)
            {
                CGuildCommon* pGuild = (CGuildCommon*)m_pGuildMember;
                CGuildMember* pMember = pGuild->FindMember((DWORD)GetID64());
                if (!pMember)
                    BSAssertFail();
                const char* pszNickname = pMember->GetNickname();
                strNickname.assign(pszNickname, strlen(pszNickname));
                dwGuildCrest = ((CGuildCommon*)m_pGuildMember)->m_pRecord->CurCrestRev;
                dwAllianceID = Guild_GetAllianceID((CGuild*)m_pGuildMember);
                byAuthority = GuildMember_GetSiegeAuthority(pMember);
                if (dwAllianceID)
                {
                    CAlliance* pAlliance =
                        GetSingleton_CGuildManager()->FindAlliance(dwAllianceID);
                    if (pAlliance)
                        dwAllianceCrest = Alliance_GetCurCrestRev(pAlliance);
                }
                byFlag = *((BYTE*)m_pGuildMember + 0x44) == 0;
            }
            pStream->Write<DWORD>(GObjPC_GetGuildID(this));
            pStream->WriteString(strNickname.c_str());
            pStream->Write<DWORD>(dwGuildCrest).Write<DWORD>(dwAllianceID)
                .Write<DWORD>(dwAllianceCrest);
            pStream->Write<BYTE>(byFlag);
            pStream->Write<BYTE>(byAuthority);
        }

        if (GObjPC_IsFMarketOwner(this) == 1)
        {
            if (m_pLifeState[6] != 4)
                BSAssertFail();
            pStream->WriteString(((CFleaMarket*)m_pStall)->m_Info.m_strTitle.c_str());
            pStream->Write<DWORD>(GObjPC_4F0F00(this));
        }

        BYTE byValue = 0;
        if (m_pLifeState[0x13])
        {
            CAsyncJob* pJob = m_AsyncJobMgr.FindJob(ASYNC_JOB_STATE13);
            if (pJob)
                byValue = (BYTE)(int)*(float*)((BYTE*)pJob + 0x10);
        }
        pStream->Write<BYTE>(byValue);
    }

    if (!g_pBattleArenaManager)
        BSAssertFail();
    if (!g_pBattleArenaManager->WriteToStream(this, pStream))
    {
        if (!g_pFlagWorldManager)
            BSAssertFail();
        g_pFlagWorldManager->WriteToStream(pStream, this);
    }
}

// CGObjPC::vf292 (0x4E6040): after the base, the entries of the map +0x2030 (a byte count,
// then each value's DWORD and byte), m_dw2300 and the buy-back list.
void CGObjPC::WriteMoveState(CMsg* pMsg, BYTE byValue)
{
    CGObjChar::WriteMoveState(pMsg, byValue);
    BYTE byCount = (BYTE)m_map2030.size();
    *pMsg << byCount;
    for (std::map<DWORD, PC_MAP2030_VALUE>::iterator it = m_map2030.begin();
         it != m_map2030.end(); ++it)
    {
        BYTE byFlag = (BYTE)it->second.dw04;
        *pMsg << it->second.dw00;
        *pMsg << byFlag;
    }
    *pMsg << m_dw2300;
    m_BuyBackList.Write(pMsg);
}

// CGObjPC::vf291 (0x4E6130): after the base, for its results 2 and 3 the entries of the map
// +0x2030 (byte count; DWORD key and byte each, inserted as {key, byte}), then m_dw2300 and for
// results 2 / 3 the buy-back list. Returns the base result.
BYTE CGObjPC::ReadMoveState(CMsg* pMsg)
{
    BYTE byResult = CGObjChar::ReadMoveState(pMsg);
    if (byResult == 2 || byResult == 3)
    {
        BYTE byCount;
        *pMsg >> byCount;
        for (BYTE i = 0; i < byCount; ++i)
        {
            DWORD dwKey;
            BYTE byFlag;
            *pMsg >> dwKey;
            *pMsg >> byFlag;
            PC_MAP2030_VALUE value;
            value.dw00 = dwKey;
            value.dw04 = byFlag;
            m_map2030.insert(std::make_pair(dwKey, value));
        }
    }
    *pMsg >> m_dw2300;
    if (byResult == 2 || byResult == 3)
        m_BuyBackList.Read(pMsg);
    return byResult;
}

// CGObjPC::vf310 (0x4E6330): HP above the maximum is lowered first; then the mode byte, HP (bit
// 0), MP (bit 1) and the abnormal states (bit 2).
void CGObjPC::WriteVitalInfo(BYTE byMode, CMsg* pMsg)
{
    int nMaxHP = GetMaxHP();
    if (GetCurHP() > nMaxHP)
        SetCurHP(GetMaxHP());
    *pMsg << byMode;
    if (byMode & 1)
    {
        int nHP = GetCurHP();
        *pMsg << nHP;
    }
    if (byMode & 2)
    {
        int nMP = GetCurMP();
        *pMsg << nMP;
    }
    if (byMode & 4)
        m_AbnormalStatus.WriteVitalInfo(pMsg);
}
