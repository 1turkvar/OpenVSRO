#include "SR_GameServer/TJ_PenaltyKeeper.h"
#include "SR_GameServer/TJ_PremiumKeeper.h"
#include "SR_GameServer/TJ_CoolTimeKeeper.h"
#include "SR_GameServer/TJ_CharParamKeeper.h"
#include "SR_GameServer/TimedJobManagerForPC.h"
#include "SR_GameServer/TJ_CompositeItemKeeper.h"

#include <algorithm>

#include <string.h>
#include <time.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/TimeSpan.h"            // CDateTime, CTimeSpan
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ShardDB.h"               // g_pShardDB
#include "ServerCommon/ReferenceData.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AsyncQuery.h"          // AQ_BrutalQuery
#include "SR_GameServer/AsyncQuery_TimedJob.h"
#include "SR_GameServer/GameExtern.h"           // DBTable_CreateBoundHelper
#include "SR_GameServer/InstanceItem.h"         // GameDBJob_Post
#include "SR_GameServer/Transaction.h"          // CLogBuilder
#include "SR_GameServer/OpenMarketMgr.h"        // COpenMarketMgr::UpdateOpenMarketGoods
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"     // CGObjPC::Disconnect
#include "SR_GameServer/ZoeZoeRnd.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/SkillData.h"           // Skill::sSkillActor, sSkillActorData
#include "SR_GameServer/SkillData.h"
#include "SR_GameServer/skill/SkillGlobal.h"         // EngageSkill, SKILLPTR_*
#include "BSLib/DB/Database.h"

// ---------------------------------------------------------------------------------------------
// CTJ_CharParamKeeper

namespace
{

// The keeper's messages (through the manager) and its manager events.
const WORD MSG_CHAR_PARAM_STARTED   = 0x325F;
const WORD MSG_CHAR_PARAM_EXPIRED   = 0x3261;
const int CHAR_PARAM_EVENT_STARTED  = 125;
const int CHAR_PARAM_EVENT_EXPIRED  = 127;

void CharParamKeeper_Insert(CTJ_CharParamKeeper::ParamMap& mapParam, DWORD dwCode,
                            DWORD dwIndex, WORD wParamID)
{
    CHAR_PARAM_KEEPER_ENTRY entry;
    entry.dwIndex = dwIndex;
    entry.wParamID = wParamID;
    entry.nKind = 0;
    mapParam.insert(std::make_pair(dwCode, entry));     // sub_656A90
}

}  // namespace

// CTJ_CharParamKeeper::vf03
int CTJ_CharParamKeeper::Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner,
                                    ITimedJobCommonData* pRecord, int /*nArg4*/)
{
    if (pMgr && pOwner && pRecord)
    {
        if (CTimedJob::Initialize(pMgr, pOwner, pRecord, 0))
        {
            InitParams();
            return 1;
        }
    }
    else
    {
        LogPrintf(0x2000001, "CTJ_CharParamKeeper::Create() Parameter has NULL Pointer");
        BSAssertFail();
    }
    return 0;
}

// CTJ_CharParamKeeper::vf08
int CTJ_CharParamKeeper::Update(float fElapsed)
{
    DWORD dwNow = (DWORD)time(NULL);
    if (dwNow < (DWORD)GetRecord()->GetTimeToKeep())
    {
        m_f0C = m_f0C + fElapsed;
        return 1;
    }
    return OnExpired() != 1;
}

// CTJ_CharParamKeeper::vf09 (the base's body is reached with a jump)
int CTJ_CharParamKeeper::Slot09()
{
    m_adwActive[0] = 0;
    m_adwActive[1] = 0;
    m_adwActive[2] = 0;
    m_adwActive[3] = 0;
    return CTimedJob::Slot09();
}

// CTJ_CharParamKeeper::vf10
void CTJ_CharParamKeeper::ReturnToPool()
{
    Slot09();
    g_TJCharParamKeeperPool.Free(this);
}

// CTJ_CharParamKeeper::vf11
int CTJ_CharParamKeeper::Slot11()
{
    GetRecord()->SetTimeToKeep((int)time(NULL));
    return 1;
}

// CTJ_CharParamKeeper::vf12: the record values are read in the order Data1, Data2, TimeToKeep,
// job ID; the entry's defaults are slot -1, parameter 0, kind 0. FALSE for an unknown parameter.
BOOL CTJ_CharParamKeeper::Start()
{
    int nCode = GetRecord()->GetData1();
    int nValue = GetRecord()->GetData2();
    int nNow = (int)time(NULL);
    int nLeft = GetSecondsLeft(GetRecord()->GetTimeToKeep(), nNow);
    int nJobID = GetRecord()->GetJobID();
    CHAR_PARAM_KEEPER_ENTRY entry;
    entry.wParamID = 0;
    entry.nKind = 0;
    entry.dwIndex = (DWORD)-1;
    if (!FindParam(&entry, (DWORD)nCode))
        return FALSE;
    SetParam(entry.wParamID, 1, entry.dwIndex, entry.nKind, (float)(DWORD)nValue);
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_CHAR_PARAM_STARTED);
    if (pMsg)
    {
        DWORD dwGameID = ((CGObjChar*)m_pOwner)->GetGameID();
        pMsg->WriteBytes(&dwGameID, 4);
        pMsg->WriteBytes(&nJobID, 4);
        pMsg->WriteBytes(&nCode, 4);
        pMsg->WriteBytes(&nValue, 4);
        pMsg->WriteBytes(&nLeft, 4);
        m_pPeer->SendMsg(pMsg);
    }
    // Slot 5 (LogItem): the record goes in the item argument (the binary pushes m_pRecord).
    m_pPeer->LogItem(CHAR_PARAM_EVENT_STARTED, 0, 0, (DWORD)nCode, GetRecord()->GetJobID(), NULL,
                     (CGItem*)m_pRecord, NULL);
    return TRUE;
}

// CTJ_CharParamKeeper::vf15
int CTJ_CharParamKeeper::OnExpired()
{
    int nCode = GetRecord()->GetData1();
    int nValue = GetRecord()->GetData2();
    int nJobID = GetRecord()->GetJobID();
    CHAR_PARAM_KEEPER_ENTRY entry;
    entry.wParamID = 0;
    entry.nKind = 0;
    entry.dwIndex = (DWORD)-1;
    if (!FindParam(&entry, (DWORD)nCode))
        return 0;
    SetParam(entry.wParamID, 0, entry.dwIndex, entry.nKind, (float)(DWORD)nValue);
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_CHAR_PARAM_EXPIRED);
    if (pMsg)
    {
        DWORD dwGameID = ((CGObjChar*)m_pOwner)->GetGameID();
        pMsg->WriteBytes(&dwGameID, 4);
        pMsg->WriteBytes(&nJobID, 4);
        pMsg->WriteBytes(&nCode, 4);
        m_pPeer->SendMsg(pMsg);
    }
    // Slot 5 (LogItem): the record goes in the item argument (the binary pushes m_pRecord).
    m_pPeer->LogItem(CHAR_PARAM_EVENT_EXPIRED, 0, 255, (DWORD)nCode, GetRecord()->GetJobID(), NULL,
                     (CGItem*)m_pRecord, NULL);
    return 1;
}

// sub_6552D0
void CTJ_CharParamKeeper::InitParams()
{
    CharParamKeeper_Insert(m_mapParam, CHAR_PARAM_CODE_THP, 0, 0x3C);
    CharParamKeeper_Insert(m_mapParam, CHAR_PARAM_CODE_UREP, 1, 0x100);
    CharParamKeeper_Insert(m_mapParam, CHAR_PARAM_CODE_URSP, 2, 0x102);
    CharParamKeeper_Insert(m_mapParam, CHAR_PARAM_CODE_URES, 3, 0x102);
    if (m_mapParam.size() != 4)
        BSAssertFail();
}

// sub_6553C0
BOOL CTJ_CharParamKeeper::FindParam(CHAR_PARAM_KEEPER_ENTRY* pEntry, DWORD dwCode)
{
    ParamMap::iterator it = m_mapParam.find(dwCode);
    if (it == m_mapParam.end())
    {
        BSAssertFail();
        return FALSE;
    }
    *pEntry = it->second;
    return TRUE;
}

// sub_655430: the job ID is read before the keeper call.
void CTJ_CharParamKeeper::SetParam(WORD wParamID, BOOL bOn, DWORD dwIndex, int nKind,
                                   float fValue)
{
    if (bOn != (m_adwActive[dwIndex] == 0))
        return;
    m_adwActive[dwIndex] = bOn;
    CParamKeeper* pKeeper = &((CGObjChar*)m_pOwner)->m_Param;
    if (bOn)
        pKeeper->Set(wParamID, nKind, (DWORD)GetRecord()->GetJobID(), fValue);
    else
        pKeeper->Remove(wParamID, (DWORD)GetRecord()->GetJobID());
}

// sub_655490
int CTJ_CharParamKeeper::GetSecondsLeft(int nEnd, int nNow)
{
    CTimeSpan span((LONG)(nEnd - nNow));
    return CTimeSpan(span).GetTotalSeconds();
}

// ---------------------------------------------------------------------------------------------
// CTJ_EnterWorldGroupKeeper

// CTJ_EnterWorldGroupKeeper::vf03: now (time(0)) plus the span of TimeToKeep seconds
// (CTimeSpan::operator+=), as PenaltyKeeper does.
int CTJ_EnterWorldGroupKeeper::Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner,
                                          ITimedJobCommonData* pRecord, int bNew)
{
    int nResult = CTimedJob::Initialize(pMgr, pOwner, pRecord, 0);
    if (!nResult)
        return nResult;
    if ((BYTE)bNew == 1)
    {
        CTimeSpan spanEnd((LONG)time(NULL));
        CTimeSpan spanAdd(0, 0, 0, pRecord->GetTimeToKeep());
        spanEnd += spanAdd;
        pRecord->SetTimeToKeep(spanEnd.GetTotalSeconds());
    }
    return 1;
}

// CTJ_EnterWorldGroupKeeper::vf08
int CTJ_EnterWorldGroupKeeper::Update(float fElapsed)
{
    float fTick = fElapsed + m_f0C;
    m_f0C = fTick;
    if (fTick >= 10.0)
    {
        CDateTime now = CDateTime::GetCurrent();
        CDateTime end((__time32_t)GetRecord()->GetTimeToKeep());
        if ((end - now).GetTotalSeconds() <= 0)
            return 0;
        m_f0C = (float)(m_f0C - 10.0);
    }
    return 1;
}

// CTJ_EnterWorldGroupKeeper::vf10
void CTJ_EnterWorldGroupKeeper::ReturnToPool()
{
    Slot09();
    g_TJEnterWorldGroupKeeperPool.Free(this);
}

// CTJ_EnterWorldGroupKeeper::vf12: the seconds are taken before the message, the job ID after.
BOOL CTJ_EnterWorldGroupKeeper::Start()
{
    CDateTime now = CDateTime::GetCurrent();
    CDateTime end((__time32_t)GetRecord()->GetTimeToKeep());
    int nLeft = (end - now).GetTotalSeconds();
    CMsg* pMsg = m_pPeer->AllocMsg(0x320C);
    if (pMsg)
    {
        int nJobID = GetRecord()->GetJobID();
        BYTE byType = 12;
        pMsg->WriteBytes(&byType, 1);
        pMsg->WriteBytes(&nJobID, 4);
        pMsg->WriteBytes(&nLeft, 4);
        m_pPeer->SendMsg(pMsg);
    }
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// CTJ_OpenMarketTicketKeeper (chunk 67; its constructor is in TJ_PenaltyKeeper.cpp)

CChunkAllocatorST<CTJ_OpenMarketTicketKeeper> g_TJOpenMarketTicketKeeperPool(
    NULL, 0, 500, "CTJ_OpenMarketTicketKeeper");

// 0x6554C0 (the ICF thunk of CreateJob's category 11): a job from the pool.
CTimedJob* TJ_OpenMarketTicketKeeper_PoolAlloc()
{
    return g_TJOpenMarketTicketKeeperPool.Alloc();
}

namespace
{

const WORD MSG_OPEN_MARKET_TICKET_START = 0x3530;

const WORD MSG_OPEN_MARKET_TICKET_END   = 0x3532;

const BYTE ITEM_LOG_OPEN_MARKET_TICKET  = 0xA9;

}  // namespace

// sub_655640: the same body as CTJ_CharParamKeeper::GetSecondsLeft (sub_655490).
int CTimedJob::GetRemainSeconds(int nTimeToKeep, int nNow)
{
    CTimeSpan span((LONG)(nTimeToKeep - nNow));
    return CTimeSpan(span).GetTotalSeconds();
}

// CTJ_OpenMarketTicketKeeper::vf03
int CTJ_OpenMarketTicketKeeper::Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner,
                                           ITimedJobCommonData* pRecord, int nArg4)
{
    if (pMgr && pOwner && pRecord)
        return CTimedJob::Initialize(pMgr, pOwner, pRecord, 0) != 0;
    LogPrintf(0x2000001, "CTJ_OpenMarketTicketKeeper::Create() Parameter has NULL Pointer");
    BSAssertFail();
    return 0;
}

// CTJ_OpenMarketTicketKeeper::vf08
int CTJ_OpenMarketTicketKeeper::Update(float fElapsed)
{
    DWORD dwNow = (DWORD)time(NULL);
    if (dwNow < (DWORD)GetRecord()->GetTimeToKeep())
    {
        m_f0C = m_f0C + fElapsed;
        return 1;
    }
    return End() != 1;
}

// CTJ_OpenMarketTicketKeeper::vf10
void CTJ_OpenMarketTicketKeeper::ReturnToPool()
{
    Slot09();
    g_TJOpenMarketTicketKeeperPool.Free(this);
}

// CTJ_OpenMarketTicketKeeper::vf12: FALSE without a message.
BOOL CTJ_OpenMarketTicketKeeper::Start()
{
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_OPEN_MARKET_TICKET_START);
    if (!pMsg)
        return FALSE;
    int nRemain = CTimedJob::GetRemainSeconds(GetRecord()->GetTimeToKeep(), (int)time(NULL));
    int nJobID = GetRecord()->GetJobID();
    pMsg->WriteBytes(&nJobID, 4);
    pMsg->WriteBytes(&nRemain, 4);
    m_pPeer->SendMsg(pMsg);
    return TRUE;
}

// sub_655670
int CTJ_OpenMarketTicketKeeper::End()
{
    if (!m_pOwner)
    {
        BSAssertFail();
        return 0;
    }
    if (!g_pOpenMarketMgr)
        BSAssertFail();
    CGObj* pOwner = (CGObj*)m_pOwner;
    DWORD dwServiceRefID = (DWORD)GetRecord()->GetJobID();
    COpenMarketMgr::UpdateOpenMarketGoods(dwServiceRefID, pOwner->GetJID());
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_OPEN_MARKET_TICKET_END);
    if (pMsg)
    {
        int nJobID = GetRecord()->GetJobID();
        pMsg->WriteBytes(&nJobID, 4);
        m_pPeer->SendMsg(pMsg);
    }
    else
    {
        BSAssertFail();
    }
    GetSingleton_CLogBuilder()->LogItem((CGObjChar*)m_pOwner, NULL, ITEM_LOG_OPEN_MARKET_TICKET,
                                        0xFF, 0xFF, 0, 0, NULL, m_pRecord, 0);
    return 1;
}

// ---------------------------------------------------------------------------------------------
// The pools of the skill, char param and enter world group keepers (LINKGAP pass; their dynamic
// initializers sit in this file's range): no init function, 500 per block, the names from their
// SetName instances 0x658D50 / 0x6597D0 / 0x659AD0.
CChunkAllocatorST<CTJ_SkillKeeper> g_TJSkillKeeperPool(NULL, 0, 500,
    "CTJ_SkillKeeper");                                             // 0xD15A58, initializer 0x657000
CChunkAllocatorST<CTJ_CharParamKeeper> g_TJCharParamKeeperPool(NULL, 0, 500,
    "CTJ_CharParamKeeper");                                         // 0xD15CF8, initializer 0x657FC0
CChunkAllocatorST<CTJ_EnterWorldGroupKeeper> g_TJEnterWorldGroupKeeperPool(NULL, 0, 500,
    "CTJ_EnterWorldGroupKeeper");                                   // 0xD15DB8, initializer 0x658440
