#include "SR_GameServer/GameSJ_TempleOfSelkisAndNeithGate.h"

#include <string.h>
#include <string>

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/EventArg.h"            // CGameWorldMgr::FindByCodeName
#include "SR_GameServer/GameExtern.h"          // g_dwD16208, g_pThisServerID
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GameWorld.h"           // CGameWorld::SendToInstance
#include "SR_GameServer/GameWorldExtern.h"     // GetSingleton_CPublicInstanceWorldMgr
#include "SR_GameServer/GObj.h"                // GameReferenceData_FindWorldRef
#include "SR_GameServer/PublicInstance.h"      // CPublicInstanceWorldMgr::UnbindWorldLayer
#include "SR_GameServer/Transaction.h"         // CLogBuilder::LogSchedule
#include "SR_GameServer/GObjRelationMgr.h"     // GameMsg_Alloc
#include "SR_GameServer/MainProcess.h"         // GetSingleton_CMainProcess (m_ShardInfo)
#include "SR_GameServer/SiegeFortressMgr.h"    // CSiegeFortressMgr::Broadcast
#include "BSLib/BSDebug.h"
#include "SR_GameServer/TJ_PenaltyKeeper.h"     // g_pRocTopManager

namespace
{

const WORD MSG_TEMPLE_WORLD_NOTIFY  = 0x300C;

const WORD TEMPLE_WORLD_NOTIFY_KIND = 0x0C17;

inline DWORD ScheduleLogLevel()
{
    return GameSJ_ScheduleLogLevel();
}

inline void LogScheduleJob(const NewSchedule::IScheduleJob* pJob)
{
    GameSJ_LogSchedule(pJob);
}

}  // namespace

// The level of the schedule log lines (rewrite helper; inlined in the binary).
DWORD GameSJ_ScheduleLogLevel()
{
    return g_dwD16208 != 1 ? 0 : 0x2000001;
}

// The _LogSchedule of a job (rewrite helper; inlined in the binary).
void GameSJ_LogSchedule(const NewSchedule::IScheduleJob* pJob)
{
    const char* pszState = "Start";
    if (pJob->m_Info.bBegin != 1)
        pszState = "End";
    DWORD dwServerID = g_pThisServerID ? *g_pThisServerID : (DWORD)-1;
    std::string strState(pszState, strlen(pszState));
    std::string strDefine(pJob->m_Info.strDefine, 0, std::string::npos);
    std::string strModule("SR_GameServer", 13);
    GetSingleton_CLogBuilder()->LogSchedule(strModule, dwServerID, strDefine,
                                            pJob->m_Info.dwScheduleID, strState);
}

// 0xD161F4 (dynamic initializer sub_674D70, atexit destructor sub_975750).
CGame_ScheduleExecutor g_GameScheduleExecutor;

// ---------------------------------------------------------------------------------------------
// CGameSJ_ChinsTomb (chunk 60)

// CGameSJ_ChinsTomb::vf02
NewSchedule::IScheduleJob* CGameSJ_ChinsTomb::CreateInstance()
{
    CGameSJ_ChinsTomb* pJob = new CGameSJ_ChinsTomb;
    m_pInstance = pJob;
    return pJob;
}

// CGameSJ_ChinsTomb::vf08. CMsg::Read returns the message in the rewrite; the binary's al of
// the second read is not kept (1 here).
BOOL CGameSJ_ChinsTomb::OnBeginMsg(CMsg* pMsg, DWORD /*dwArg2*/)
{
    if (!pMsg)
    {
        return LogPrintf(0x2000001, "ScheduleJob : Msg is NULL - Start(State) %s(Define)",
                         m_Info.strDefine.c_str());
    }
    pMsg->Read(m_w70);
    pMsg->Read(m_w72);
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// CGameSJ_Roc (chunk 81; ctor and slot 7 chunk 110)

// CGameSJ_Roc::vf02
NewSchedule::IScheduleJob* CGameSJ_Roc::CreateInstance()
{
    CGameSJ_Roc* pJob = new CGameSJ_Roc;
    m_pInstance = pJob;
    return pJob;
}

// CGameSJ_Roc::vf05
BOOL CGameSJ_Roc::OnBegin()
{
    if (!g_pRocTopManager)
        BSAssertFail();
    g_pRocTopManager->Open(m_wLayer);
    LogPrintf(ScheduleLogLevel(), "Scheduleing : CGameSJ_Roc is Start !");
    LogScheduleJob(this);
    return TRUE;
}

// CGameSJ_Roc::vf08. CMsg::Read returns the message in the rewrite; the binary's al of the
// read is not kept (1 here).
BOOL CGameSJ_Roc::OnBeginMsg(CMsg* pMsg, DWORD /*dwArg2*/)
{
    if (!pMsg)
    {
        return LogPrintf(0x1000000, "ScheduleJob : Msg is NULL - Start(State) %s(Define)",
                         m_Info.strDefine.c_str());
    }
    pMsg->Read(m_wLayer);
    return TRUE;
}

// CGameSJ_TempleOfHaroerisGate::vf02 (chunk 81; the other members are in
// GameSJ_TempleOfHaroerisGate.cpp)
NewSchedule::IScheduleJob* CGameSJ_TempleOfHaroerisGate::CreateInstance()
{
    CGameSJ_TempleOfHaroerisGate* pJob = new CGameSJ_TempleOfHaroerisGate;
    m_pInstance = pJob;
    return pJob;
}

// ---------------------------------------------------------------------------------------------
// CGameSJ_TempleOfSelkisAndNeithGate (chunk 70; ctor and slot 9 chunk 95)

// CGameSJ_TempleOfSelkisAndNeithGate::vf01
BOOL CGameSJ_TempleOfSelkisAndNeithGate::SetScheduleInfo(const NewSchedule::sScheduleInfo& info)
{
    NewSchedule::IScheduleJob::SetScheduleInfo(info);
    m_by70 = 0;
    m_by71 = 0;
    m_by72 = 0;
    return TRUE;
}

// CGameSJ_TempleOfSelkisAndNeithGate::vf02
NewSchedule::IScheduleJob* CGameSJ_TempleOfSelkisAndNeithGate::CreateInstance()
{
    CGameSJ_TempleOfSelkisAndNeithGate* pJob = new CGameSJ_TempleOfSelkisAndNeithGate;
    m_pInstance = pJob;
    return pJob;
}

// CGameSJ_TempleOfSelkisAndNeithGate::vf05
BOOL CGameSJ_TempleOfSelkisAndNeithGate::OnBegin()
{
    LogPrintf(ScheduleLogLevel(), "Scheduleing : CGameSJ_TempleOfSelkisAndNeithGate is Start !");
    LogScheduleJob(this);
    return TRUE;
}

// CGameSJ_TempleOfSelkisAndNeithGate::vf07
void CGameSJ_TempleOfSelkisAndNeithGate::OnEnd(CDateTime& /*now*/)
{
    CloseGates();
    LogPrintf(ScheduleLogLevel(), "Scheduleing : CGameSJ_TempleOfSelkisAndNeithGate is End !");
    LogScheduleJob(this);
}

// sub_67A700
void CGameSJ_TempleOfSelkisAndNeithGate::NotifyTempleWorld()
{
    CGameWorld* pWorld =
        GetSingleton_CGameWorldMgr()->FindByCodeName(std::string("INS_TEMPLE_DEFAULT", 18));
    if (!pWorld || !pWorld->GetRefRow())
        return;
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_TEMPLE_WORLD_NOTIFY);
    WORD wKind = TEMPLE_WORLD_NOTIFY_KIND;
    pMsg->WriteBytes(&wKind, 2);
    pMsg->WriteBytes(&m_by71, 1);
    pMsg->WriteBytes(&m_by72, 1);
    pWorld->SendToInstance(1, pMsg);
}

// sub_67AFB0
void CGameSJ_TempleOfSelkisAndNeithGate::CloseGates()
{
    for (int i = 0; i < 2; ++i)
    {
        WORD wWorld = m_awWorld[i];
        WORD wLayer = m_awLayer[i];
        GameReferenceData_FindWorldRef(GetSingleton_CGameReferenceData(), wWorld);
        GetSingleton_CPublicInstanceWorldMgr()->UnbindWorldLayer(wWorld, wLayer);
    }
    std::string strName("Selkis And Neith", 16);
    LogPrintf(ScheduleLogLevel(), "[%s] Temple gate is now closed!!", strName.c_str());
}

// 0x67B5B0
BOOL CGameSJ_TempleOfSelkisAndNeithGate::OnEndMsg(CMsg* pMsg, DWORD /*dwArg2*/)
{
    if (!pMsg)
    {
        return LogPrintf(0x2000001, "ScheduleJob : Msg is NULL - End(State) %s(Define)",
                         m_Info.strDefine.c_str());
    }
    BYTE byUnused;
    pMsg->Read(byUnused);
    pMsg->Read(m_awWorld[0]);
    pMsg->Read(m_awLayer[0]);
    pMsg->Read(m_awWorld[1]);
    pMsg->Read(m_awLayer[1]);
    pMsg->Read(m_by71);
    pMsg->Read(m_by73);
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// The gate bytes of the temples of Anubis and Isis / Haroeris and Seth (chunk 70; the rest of
// both classes comes with later chunks). One code each in the binary.

namespace
{

void WriteTempleGateRows(const BYTE (*pabGate)[4], CMsg* pMsg)
{
    if (!pMsg)
        return;
    for (int nRow = 0; nRow < 2; ++nRow)
    {
        for (int i = 0; i < 4; ++i)
            pMsg->WriteBytes(&pabGate[nRow][i], 1);
    }
}

}  // namespace

// 0x67C1A0
void CGameSJ_TempleOfAnubisAndIsisGate::WriteGateStates(CMsg* pMsg)
{
    WriteTempleGateRows(m_abGate, pMsg);
}

// 0x67D0C0
void CGameSJ_TempleOfHaroerisGate::WriteGateStates(CMsg* pMsg)
{
    WriteTempleGateRows(m_abGate, pMsg);
}

// ---------------------------------------------------------------------------------------------
// CGameSJ_SiegeRequestPeriod (chunk 80; the constructor comes with chunk 111)

namespace
{

const WORD MSG_SIEGE_NOTIFY                 = 0x385F;

const BYTE SIEGE_NOTIFY_REQUEST_PERIOD_BEGIN = 0x33;

const BYTE SIEGE_NOTIFY_REQUEST_PERIOD_END   = 0x34;

}  // namespace

// CGameSJ_SiegeRequestPeriod::vf02
NewSchedule::IScheduleJob* CGameSJ_SiegeRequestPeriod::CreateInstance()
{
    CGameSJ_SiegeRequestPeriod* pJob = new CGameSJ_SiegeRequestPeriod;
    m_pInstance = pJob;
    return pJob;
}

// CGameSJ_SiegeRequestPeriod::vf05
BOOL CGameSJ_SiegeRequestPeriod::OnBegin()
{
    GetSingleton_CMainProcess()->m_ShardInfo.bRequestPeriod = 1;
    CMsg* pMsg = GameMsg_Alloc(MSG_SIEGE_NOTIFY);
    BYTE byKind = SIEGE_NOTIFY_REQUEST_PERIOD_BEGIN;
    pMsg->WriteBytes(&byKind, 1);
    GetSingleton_CSiegeFortressMgr()->Broadcast(pMsg);                  // NoOp_11 (0x62ED40)
    LogPrintf(ScheduleLogLevel(), "Scheduleing : CGameSJ_SiegeRequestPeriod is Start !");
    LogScheduleJob(this);
    return TRUE;
}

// CGameSJ_SiegeRequestPeriod::vf07
void CGameSJ_SiegeRequestPeriod::OnEnd(CDateTime& /*now*/)
{
    sShardInfo& info = GetSingleton_CMainProcess()->m_ShardInfo;
    info.bRequestPeriod = 0;
    info.stPeriodBegin = m_stPeriodBegin;
    info.stPeriodEnd = m_stPeriodEnd;
    CMsg* pMsg = GameMsg_Alloc(MSG_SIEGE_NOTIFY);
    BYTE byKind = SIEGE_NOTIFY_REQUEST_PERIOD_END;
    pMsg->WriteBytes(&byKind, 1);
    GetSingleton_CSiegeFortressMgr()->Broadcast(pMsg);                  // NoOp_11 (0x62ED40)
    LogPrintf(ScheduleLogLevel(), "Scheduleing : CGameSJ_SiegeRequestPeriod is End !");
    LogScheduleJob(this);
}

// 0x6796A0 (slot 10, shared with CGameSJ_SiegePeriod)
BOOL CGameSJ_SiegeRequestPeriod::OnEndMsg(CMsg* pMsg, DWORD /*dwArg2*/)
{
    if (!pMsg)
    {
        return LogPrintf(0x2000001, "ScheduleJob : Msg is NULL - End(State) %s(Define)",
                         m_Info.strDefine.c_str());
    }
    pMsg->Read(m_stPeriodBegin);
    pMsg->Read(m_stPeriodEnd);
    return TRUE;
}
