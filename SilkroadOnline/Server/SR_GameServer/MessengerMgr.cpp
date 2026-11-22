#include "SR_GameServer/Messenger.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"          // AQ_CharDataLoader
#include "SR_GameServer/GameServerExtern.h"    // MainProcess_SendToShardManager
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/OverlappedJobMgr.h"
#include "SR_GameServer/Transaction.h"         // Transaction_NewMsg7C00

void Memo::WriteToMsg(CMsg* pMsg) const
{
    *pMsg << m_pRecord->FromCharName.c_str();
    pMsg->WriteBytes(&m_pRecord->RefObjID, 4);
    pMsg->WriteBytes(&m_dwNo, 4);
    pMsg->WriteBytes(&m_pRecord->Status, 1);
}

// ---------------------------------------------------------------------------------------------
// Friend / Memo (the same code as SR_ShardManager's)

namespace
{

const unsigned int TABLE_FRIEND         = 0x14;
const unsigned int TABLE_MEMO           = 0x15;

const WORD MSG_MESSENGER_NOTIFY         = 0x3B07;
const WORD MSG_MESSENGER_FRIEND_LIST    = 0x3305;
const WORD MSG_SM_MESSENGER             = 0x7B06;
const WORD SM_MESSENGER_FRIEND_REQUEST  = 0x7302;

const BYTE MESSENGER_NOTIFY_FRIEND_ADDED = 2;
const BYTE MESSENGER_NOTIFY_FRIEND_STATE = 4;

// The most friends a list carries.
const BYTE MESSENGER_MAX_FRIENDS        = 20;

// The character data load of the messenger (AQ_CharDataLoader target 3).
const int CHAR_DATA_LOAD_MESSENGER      = 3;

inline void Msg_WriteByte(CMsg* pMsg, BYTE byValue)
{
    pMsg->WriteBytes(&byValue, 1);
}

} // namespace

void Friend::ReleaseRecord()
{
    m_pPC = NULL;
    m_nState = 1;
    if (m_pRecord)
    {
        if (g_pShardDB)
            g_pShardDB->GetTable(TABLE_FRIEND)->FreeRecord(m_pRecord);
        m_pRecord = NULL;
    }
}

void Friend::WriteToMsg(CMsg* pMsg) const
{
    *pMsg << m_pRecord->FriendCharID << m_pRecord->FriendCharName.c_str()
          << m_pRecord->RefObjID << (BYTE)m_nState;
}

// sub_5DB200
void Friend::ReadFromMsg(CMsg* pMsg)
{
    CInstanceFriend* pRecord = m_pRecord;
    *pMsg >> pRecord->FriendCharID;
    *pMsg >> pRecord->FriendCharName;
    *pMsg >> pRecord->RefObjID;
    BYTE byState;
    *pMsg >> byState;
    m_nState = byState;
}

void Memo::ReleaseRecord()
{
    if (m_pRecord)
    {
        if (g_pShardDB)
            g_pShardDB->GetTable(TABLE_MEMO)->FreeRecord(m_pRecord);
        m_pRecord = NULL;
    }
}

// ---------------------------------------------------------------------------------------------
// CMessenger

// 0x5D6230 / 0x5D6300: SR_ShardManager's code (CMessenger::ctor / dtor).
CMessenger::CMessenger()
{
    m_pPC = NULL;
}

CMessenger::~CMessenger()
{
}

// sub_5D61E0
void CMessenger::FreePtr(CMessenger*& pMessenger)
{
    if (pMessenger)
    {
        if (pMessenger->m_bInUse)
        {
            pMessenger->m_bInUse = 0;
            s_Pool.Free(pMessenger);
        }
        pMessenger = NULL;
    }
}

// sub_5D6380
BYTE CMessenger::Load(CGObjPC* pPC)
{
    m_pPC = pPC;
    AQ_CharDataLoader* pJob = AQ_CharDataLoader::Alloc();              // sub_43D100
    DWORD dwCharID = (DWORD)m_pPC->GetID64();
    DWORD dwJID = m_pPC->GetJID();
    // sub_43D140 always returns 1.
    pJob->Init(dwJID, dwCharID, CHAR_DATA_LOAD_MESSENGER, 0);
    CMainProcess* pMain = GetSingleton_CMainProcess();
    CTask* pTask = pMain->m_apOverlapTask[0];
    if (pTask && pMain->PostJobToTask(pJob, pTask))
        return 1;
    BSAssertFail();
    pJob->ReturnToPool();
    return 0;
}

// sub_5D6400
void CMessenger::Clear()
{
    for (FriendMap::iterator it = m_mapFriend.begin(); it != m_mapFriend.end(); ++it)
    {
        Friend* pFriend = it->second;
        pFriend->ReleaseRecord();
        PoolObject_FreePtr(pFriend);                                    // Friend_FreePtr
    }
    m_mapFriend.clear();
    for (std::vector<Memo*>::iterator it = m_vecMemo.begin(); it != m_vecMemo.end(); ++it)
    {
        Memo* pMemo = *it;
        pMemo->ReleaseRecord();
        PoolObject_FreePtr(pMemo);                                      // sub_5DB130
    }
    m_vecMemo.clear();
    m_pPC = NULL;
}

// sub_5D6550
void CMessenger::ReadFriendList(CMsg* pMsg)
{
    BYTE byCount = 0;
    *pMsg >> byCount;
    if (byCount >= MESSENGER_MAX_FRIENDS)
        byCount = MESSENGER_MAX_FRIENDS;
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(TABLE_FRIEND);
    for (int i = byCount; i; --i)
    {
        Friend* pFriend = Friend::Alloc();
        CInstanceFriend* pRecord = static_cast<CInstanceFriend*>(pTable->CreateRecord());
        pFriend->m_pPC = NULL;
        pFriend->m_nState = 1;
        pFriend->m_pRecord = pRecord;
        pFriend->ReadFromMsg(pMsg);
        m_mapFriend.insert(FriendMap::value_type(pRecord->FriendCharID, pFriend));
    }
    SendFriendList();
}

// sub_5D6650
BYTE CMessenger::AddFriend(DWORD dwFriendCharID, const std::string& strName, int nRefObjID)
{
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(TABLE_FRIEND);
    if (!pTable)
    {
        BSAssertFail();
        return 2;
    }
    CInstanceFriend* pRecord = static_cast<CInstanceFriend*>(pTable->CreateRecord());
    pRecord->SetColumn(&InstanceFriendData::CharID, (int)m_pPC->GetID64());
    pRecord->SetColumn(&InstanceFriendData::FriendCharID, (int)dwFriendCharID);
    pRecord->SetColumn(&InstanceFriendData::FriendCharName, std::string(strName));  // sub_5DAF70
    pRecord->SetColumn(&InstanceFriendData::RefObjID, nRefObjID);
    BYTE byResult = AddFriendEntry(pRecord);
    if (byResult != 1)
        return byResult;
    CMsg* pMsg = m_pPC->AllocMsgForPeer(MSG_MESSENGER_NOTIFY);
    Msg_WriteByte(pMsg, MESSENGER_NOTIFY_FRIEND_ADDED);
    pMsg->WriteBytes(&dwFriendCharID, 4);
    *pMsg << strName.c_str();
    pMsg->WriteBytes(&pRecord->RefObjID, 4);
    m_pPC->SendMsgToPeer(pMsg);
    return 1;
}

// sub_5D6830
Friend* CMessenger::FindFriend(DWORD dwFriendCharID)
{
    FriendMap::iterator it = m_mapFriend.find(dwFriendCharID);
    if (it == m_mapFriend.end())
        return NULL;
    return it->second;
}

// sub_5D6890
Friend* CMessenger::FindFriendByName(const char* pszName)
{
    for (FriendMap::iterator it = m_mapFriend.begin(); it != m_mapFriend.end(); ++it)
    {
        Friend* pFriend = it->second;
        if (pFriend->m_pRecord->FriendCharName.compare(pszName) == 0)
            return pFriend;
    }
    return NULL;
}

// sub_5D6970
BYTE CMessenger::AddFriendEntry(CInstanceFriend* pRecord)
{
    Friend* pFriend = Friend::Alloc();
    pFriend->m_pPC = NULL;
    pFriend->m_nState = 0;
    pFriend->m_pRecord = pRecord;
    m_mapFriend.insert(FriendMap::value_type(pRecord->FriendCharID, pFriend));
    return 1;
}

// sub_5D69B0
void CMessenger::SetFriendState(DWORD dwFriendCharID, BYTE byState)
{
    Friend* pFriend = FindFriend(dwFriendCharID);
    if (!pFriend)
        return;
    pFriend->m_nState = byState;
    CMsg* pMsg = m_pPC->AllocMsgForPeer(MSG_MESSENGER_NOTIFY);
    Msg_WriteByte(pMsg, MESSENGER_NOTIFY_FRIEND_STATE);
    pMsg->WriteBytes(&dwFriendCharID, 4);
    pMsg->WriteBytes(&byState, 1);
    m_pPC->SendMsgToPeer(pMsg);
}

// sub_5D6B10
void CMessenger::SendFriendList()
{
    if (!m_pPC)
        return;
    BYTE byCount = (BYTE)m_mapFriend.size();
    if (byCount > MESSENGER_MAX_FRIENDS)
        return;
    CMsg* pMsg = m_pPC->AllocMsgForPeer(MSG_MESSENGER_FRIEND_LIST);
    pMsg->WriteBytes(&byCount, 1);
    for (FriendMap::iterator it = m_mapFriend.begin(); it != m_mapFriend.end(); ++it)
        it->second->WriteToMsg(pMsg);
    m_pPC->SendMsgToPeer(pMsg);
}

// sub_5D75C0
void Messenger_SendShardRequest6(CGObjPC* pPC)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_SM_MESSENGER);
    DWORD dwJID = pPC->GetJID();
    Msg_WriteByte(pMsg, 6);
    pMsg->WriteBytes(&dwJID, 4);
    MainProcess_SendToShardManager(pMsg);
}

// sub_5D7620
WORD Messenger_RequestAddFriend(CGObjPC* pPC, const std::string& strName)
{
    if (!pPC || !strName.size() || strName.size() > 0x20)
        return 2;
    CMessenger* pMessenger = (CMessenger*)pPC->m_dw1CC8;
    if (!pMessenger)
        return 0x6407;
    // Util_StrCompareLocale (0x426F30): CompareStringA(0x400, 0) - 2, 0 when equal.
    const char* pszOwn = GObj_Cast(pPC)->GetCharName();
    const char* pszName = strName.c_str();
    if (CompareStringA(0x400, 0, pszOwn, lstrlenA(pszOwn), pszName, lstrlenA(pszName)) == 2)
        return 3;
    std::string strFound;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strName, strFound) == 1)
        return 3;
    if (pMessenger->FindFriendByName(strName.c_str()))
        return 0x6409;
    if (pMessenger->m_mapFriend.size() >= 20)
        return 0x6408;
    if (!Messenger_SendFriendRequest(pPC, strName.c_str()))
        return 0x640E;
    return 1;
}

// sub_5D7CC0
BYTE Messenger_SendFriendRequest(CGObjPC* pPC, const char* pszName)
{
    GetSingleton_COverlappedJobMgr();
    CMsg* pMsg = Transaction_NewMsg7C00(pPC->GetJID(), SM_MESSENGER_FRIEND_REQUEST);
    const char* pszMyName = pPC->GetCharName();
    *pMsg << pszName;
    *pMsg << pszMyName;
    MainProcess_SendToShardManager(pMsg);
    return 1;
}
