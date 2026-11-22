#include "SR_GameServer/AQAvatarSpecial.h"

#include "BSLib/DB/Database.h"
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"

AQ_JOB_POOL(AQ_AvatarSpecial);

AQ_AvatarSpecial::AQ_AvatarSpecial()
{
    m_nType = AQ_TYPE_AVATAR_SPECIAL;
    m_dwJID = 0;
}

AQ_AvatarSpecial::~AQ_AvatarSpecial()
{
}

void AQ_AvatarSpecial::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_strQuery.clear();
    m_dwJID = 0;
    m_byOp = 0;
    m_pItem = NULL;
}

bool AQ_AvatarSpecial::Execute()
{
    InterlockedIncrement(&g_lQueryCount);
    if (!g_pShardDB)
        BSAssertFail();
    int nResult = CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetSession(), 0,
                                                       m_strQuery.c_str(), 1, NULL);
    if ((nResult & ~1) == 0)
        return true;
    LogPrintf(0x2000000, "DB Query Error(%d): %s", nResult, m_strQuery.c_str());
    return false;
}

void AQ_AvatarSpecial::OnPost()
{
    if (!m_dwJID)
        BSAssertFail();
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 1);
}

bool AQ_AvatarSpecial::OnComplete()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjPC_OnCharDataLoaded(pPC, this, TRUE);
    return true;
}

bool AQ_AvatarSpecial::OnFail()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjPC_OnCharDataLoaded(pPC, this, FALSE);
    return true;
}

void AQ_AvatarSpecial::OnUnpost()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 0);
}

BOOL AQ_AvatarSpecial::Init(DWORD dwJID, CDBRecord* pRecord, DWORD dw2C, CGItem* pItem)
{
    InitOwner();
    if (!BuildQuery(pRecord))
        return FALSE;
    m_dw2C = dw2C;
    m_byOp = 0x10;
    m_dwJID = dwJID;
    m_pItem = pItem;
    return TRUE;
}

BOOL AQ_AvatarSpecial::BuildQuery(CDBRecord* pRecord)
{
    m_strQuery.clear();
    if (!pRecord->BuildUpdate(m_strQuery, -1))
        return FALSE;
    return m_strQuery.size() != 0;
}

DWORD AQ_AvatarSpecial::GetItemRefObjID()
{
    if (!m_pItem)
        return 0;
    return GItem_GetRefObjID(m_pItem);
}

__int64 AQ_AvatarSpecial::GetItemSerial()
{
    if (!m_pItem)
        return 0;
    return GItem_GetSerial(m_pItem);
}
