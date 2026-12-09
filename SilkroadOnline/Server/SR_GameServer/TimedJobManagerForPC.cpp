#include "SR_GameServer/TimedJobManagerForPC.h"

#include "SR_GameServer/TJ_PenaltyKeeper.h"
#include "SR_GameServer/TJ_PremiumKeeper.h"
#include "SR_GameServer/TJ_CoolTimeKeeper.h"
#include "SR_GameServer/TJ_CharParamKeeper.h"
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

namespace
{

// The instance table of the player timed jobs (_TIMEDJOB).
const unsigned int TABLE_TIMEDJOB = 0x11;

}  // namespace

// ---------------------------------------------------------------------------------------------
// Chunk 43

// sub_656750
CTimedJobManagerForPC::~CTimedJobManagerForPC()
{
}

// 0x6566D0
CTimedJobManagerForPC::CTimedJobManagerForPC()
{
}

// CTimedJobManagerForPC::vf02 (0x6567A0): a record of the _TIMEDJOB table of the shard DB.
void* CTimedJobManagerForPC::CreateRecord()
{
    if (!g_pShardDB)
        BSAssertFail();
    return g_pShardDB->GetTable(TABLE_TIMEDJOB)->CreateRecord();
}

// CTimedJobManagerForPC::vf03 (0x656930 -> 0x462FF0)
AQ_TimedJob* CTimedJobManagerForPC::CreateInsertJob()
{
    return AQ_TimedJob::Alloc();
}

// CTimedJobManagerForPC::vf04 (0x656800): al is the low byte of the record ID when there is
// none (0), else the post result.
BYTE CTimedJobManagerForPC::DeleteJobRecord(CTimedJob* pJob)
{
    int nID = pJob->GetRecordID();
    if (!nID)
        return (BYTE)nID;
    char szQuery[0xC00];
    if (StringCchPrintfA(szQuery, 0xC00, "DELETE _TIMEDJOB WHERE ID = %d", pJob->GetRecordID()))
        BSAssertFail();
    return (BYTE)AQ_BrutalQuery::Post(szQuery);
}

// CTimedJobManagerForPC::vf05 (0x6568A0): the owner in ecx, the other character in edx.
void CTimedJobManagerForPC::LogItem(BYTE byOperation, BYTE byFrom, BYTE byTo, DWORD dw64,
                                    int n68, CGObjChar* pOther, CGItem* pItem,
                                    const void* pParam)
{
    GetSingleton_CLogBuilder()->LogItem(m_pOwner, pOther, byOperation, byFrom, byTo, dw64,
                                        (__int64)n68, pItem, pParam, 0);
}

// CTimedJobManagerForPC::vf06 (0x6568F0)
void CTimedJobManagerForPC::LogChar(BYTE byOperation, DWORD dw10, DWORD dw14,
                                    const char* pszDesc)
{
    GetSingleton_CLogBuilder()->LogChar(pszDesc, (CGObjPC*)m_pOwner, byOperation, dw10, dw14);
}

// CTimedJobManagerForPC::vf07 (0x656880)
CMsg* CTimedJobManagerForPC::AllocMsg(WORD wOpcode)
{
    return m_pOwner->AllocMsgForPeer(wOpcode);
}

// CTimedJobManagerForPC::vf08 (0x656890)
void CTimedJobManagerForPC::SendMsg(CMsg* pMsg)
{
    m_pOwner->SendMsgToPeer(pMsg);
}

// CTimedJobManagerForPC::vf09 (0x656940)
BOOL CTimedJobManagerForPC::PostInsertJob(AQ_TimedJob* pJob, int nArg2)
{
    return GameDBJob_Post(pJob, nArg2);
}


// sub_656500: the vector of kind 7 (+0x84), bound-checked by index like the binary.
void CTimedJobManagerForPC::OnPKStateChanged(int nState)
{
    std::vector<CTimedJob*>& vecJobs = m_avecJobsByKind[7];
    for (size_t i = 0; i < vecJobs.size(); ++i)
        vecJobs[i]->OnOwnerStateChanged(7, nState);
}
