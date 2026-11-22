#include "SR_GameServer/TJ_CompositeItemKeeperForPet.h"

#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"
#include "ServerCommon/ShardDB.h"               // g_pShardDB
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AsyncQuery_TimedJob.h"  // AQ_TimedJobForPet
#include "SR_GameServer/GameExtern.h"           // DBTable_CreateBoundHelper
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/InstanceItem.h"         // GameDBJob_Post
#include "SR_GameServer/TJ_CharParamKeeper.h"
#include "SR_GameServer/Transaction.h"          // CLogBuilder

// TJ_CompositeItemKeeperForPet.cpp (0x65FF70 .. 0x661D40): the timed job manager of a pet; the
// pet's timed jobs come with chunk 87.

namespace
{

// The instance table of the pet timed jobs (_TimedJobForPet).
const unsigned int TABLE_TIMEDJOB_FOR_PET = 0x12;

// 0xB04DAC (CP949: "Oops, there is an unknown TimedJob!!! [Job Category: %d]").
const char s_szUnknownTimedJob[] =
    "\xBF\xC0\xC0\xD7 \xBE\xCB \xBC\xF6 \xBE\xF8\xB4\xC2 TimedJob \xC0\xCC \xC0\xD6\xB4\xD9"
    "!!! [Job Category: %d]";

// The owner of the pet (CGObjCOS +0x1CD8), NULL without one.
inline CGObjChar* PetOwner(CGObjChar* pPet)
{
    return ((CGObjCOS*)pPet)->m_pOwner;
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// CTimedJobManagerForPet

// 0x6603A0
CTimedJobManagerForPet::CTimedJobManagerForPet()
{
}

// CTimedJobManagerForPet::vf01 (0x660470)
CTimedJob* CTimedJobManagerForPet::CreateJob(BYTE byCategory, int nJobID)
{
    if (byCategory == 0)
    {
        if (!CTJ_SkillKeeper::CanEngage((DWORD)nJobID, m_pOwner))
            return NULL;
        return TJ_SkillKeeperForPet_PoolAlloc();                        // 0x65FE60
    }
    if (byCategory != 5)
    {
        BSAssertFail();
        LogPrintf(0x2000001, s_szUnknownTimedJob, byCategory);
        return NULL;
    }
    return TJ_CompositeItemKeeperForPet_PoolAlloc();                    // 0x65FF60
}

// CTimedJobManagerForPet::vf02 (0x6604D0)
void* CTimedJobManagerForPet::CreateRecord()
{
    if (!g_pShardDB)
        BSAssertFail();
    return DBTable_CreateBoundHelper(g_pShardDB->GetTable(TABLE_TIMEDJOB_FOR_PET));
}

// CTimedJobManagerForPet::vf03 (0x660700 -> 0x463330)
AQ_TimedJob* CTimedJobManagerForPet::CreateInsertJob()
{
    return AQ_TimedJobForPet::Alloc();
}

// CTimedJobManagerForPet::vf05 (0x660660): the arguments are passed on in the binary's order
// (the other character goes in edx, the int as a sign-extended 64-bit value).
void CTimedJobManagerForPet::LogItem(BYTE byOperation, BYTE byFrom, BYTE byTo, DWORD dw64,
                                     int n68, CGObjChar* pOther, CGItem* pItem,
                                     const void* pParam)
{
    CGObjChar* pOwner = PetOwner(m_pOwner);
    if (!pOwner)
        return;
    GetSingleton_CLogBuilder()->LogItem(pOwner, pOther, byOperation, byFrom, byTo, dw64,
                                        (__int64)n68, pItem, pParam, 0);
}

// CTimedJobManagerForPet::vf06 (0x6606C0)
void CTimedJobManagerForPet::LogChar(BYTE byOperation, DWORD dw10, DWORD dw14,
                                     const char* pszDesc)
{
    CGObjChar* pOwner = PetOwner(m_pOwner);
    if (!pOwner)
        return;
    GetSingleton_CLogBuilder()->LogChar(pszDesc, (CGObjPC*)pOwner, byOperation, dw10, dw14);
}

// CTimedJobManagerForPet::vf07 (0x660620)
CMsg* CTimedJobManagerForPet::AllocMsg(WORD wOpcode)
{
    CGObjChar* pOwner = PetOwner(m_pOwner);
    if (!pOwner)
        return NULL;
    return pOwner->AllocMsgForPeer(wOpcode);
}

// CTimedJobManagerForPet::vf08 (0x660640)
void CTimedJobManagerForPet::SendMsg(CMsg* pMsg)
{
    CGObjChar* pOwner = PetOwner(m_pOwner);
    if (pOwner)
        pOwner->SendMsgToPeer(pMsg);
}

// CTimedJobManagerForPet::vf09 (0x660710)
BOOL CTimedJobManagerForPet::PostInsertJob(AQ_TimedJob* pJob, int nArg2)
{
    if (!PetOwner(m_pOwner))
        return FALSE;
    return GameDBJob_Post(pJob, nArg2);
}
