#include "GameServer/GObjPC_QuestManager.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/PoolObject.h"
#include "ServerCommon/ShardDB.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_Calls.h"
#include "GameServer/GObjPC_Jobs.h"
#include "GameServer/GObjPC_Requests.h"
#include "GameServer/GObjPC_Stream.h"
#include "GameServer/GObjPCProvidedA.h"

// ---------------------------------------------------------------------------------------------
// Provided by GS57: the members of the quest manager and its records that follow this part.

// sub_571770 (manager in esi, ID pushed): the ID into the accepted quest IDs of the owner
// (+0x21F0) when it is not there (and to the party).
int QuestMgr_AddAcceptedQuestID(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
// sub_5717F0 (ID in ebx, manager in edi): the ID out of the accepted quest IDs (and the party).
int QuestMgr_RemoveAcceptedQuestID(DWORD dwQuestID, CGObjPC_QuestManager* pMgr);
// sub_571880 (manager in eax, ID pushed): the ID into the completed quest IDs (+0x2200).
int QuestMgr_AddCompletedQuestID(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
// sub_5718F0 (manager in eax, ID in edi): the ID out of the completed quest IDs.
int QuestMgr_RemoveCompletedQuestID(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
// sub_5716E0 (__stdcall): the accepted / completed quest IDs of the owner from the quests.
void QuestMgr_FillQuestIDVectors(CGObjPC_QuestManager* pMgr);
// sub_578140 (stream in eax; data, mask pushed) / sub_5785E0 (__stdcall data, message, mask):
// the parts of the quest the mask selects (4 time limit, 8 status, 0x10 contents, 0x40 NPCs).
void QuestData_WriteToStream(CByteStream* pStream, sQuestManagerData* pData, BYTE byMask);
void __stdcall QuestData_WriteToMsg(sQuestManagerData* pData, CMsg* pMsg, BYTE byMask);

// ---------------------------------------------------------------------------------------------
// Provided by GS59: the quest reference manager (g_pQuestManager).

// sub_580630 (__stdcall manager, quest ID, player): the quest of the player is announced to the
// quest object (slot 3) when the event 17 passes.
void __stdcall QuestManager_OnQuestAdded(Quest::CQuestManager* pMgr, DWORD dwQuestID,
                                         CGObjPC* pPC);
// sub_580A70 (event ID in eax, player pushed; the manager asserted by the caller): slot 3 of the
// event object with the player.
void QuestManager_OnEventAdded(DWORD dwEventID, CGObjPC* pPC);
// sub_580A90 (quest ID in eax, manager pushed): slot 10 of the quest object, 0 without one.
BYTE QuestManager_Sub580A90(DWORD dwQuestID, Quest::CQuestManager* pMgr);
// The automatic quests (0xCE25DC) and the event objects (0xCE25EC) of the quest manager.
class CQuestObject;
extern std::vector<CQuestObject*> g_vecAutoQuest;
extern std::vector<CQuestObject*> g_vecEventObject;
// Slot 6 (+0x18) the ID and slot 8 (+0x20) the minimum level of a quest / event object.
DWORD QuestObject_GetID(CQuestObject* pObj);
int QuestObject_GetMinLevel(CQuestObject* pObj);

namespace
{

// The quest references of the game reference data: std::map<DWORD, quest*> at +0x8A0.
typedef std::map<DWORD, const BYTE*> QuestRefMap;

inline QuestRefMap& GameRef_QuestMap()
{
    return *(QuestRefMap*)((BYTE*)GetSingleton_CGameReferenceData() + 0x8A0);
}

inline DWORD QuestData_GetQuestID(const sQuestManagerData* pData)
{
    return *(const DWORD*)(pData->m_pQuestRef + 4);
}

inline BOOL QuestData_HasNpcIDs(const sQuestManagerData* pData)
{
    return !pData->m_vecNpcID.empty();
}

inline BOOL IsActiveQuestStatus(CGObjPC_QuestManager* pMgr, DWORD dwQuestID)
{
    return QuestMgr_GetQuestStatus(dwQuestID, pMgr) == 1 ||
           QuestMgr_GetQuestStatus(dwQuestID, pMgr) == 7 ||
           QuestMgr_GetQuestStatus(dwQuestID, pMgr) == 8;
}

// What the last status check of IsActiveQuestStatus leaves in eax: the status in the low byte
// over the quest data (sub_570C90 keeps sub_56FF50's result in the upper bits).
inline BOOL QuestStatusEax(const sQuestManagerData* pData)
{
    return (BOOL)(((DWORD)(DWORD_PTR)pData & ~0xFFu) | pData->m_pRecord->Status);
}

// A column setter of the _CHARQUEST record with what it leaves in eax: the record, the assert's
// result when a changed value may not be written (DBTABLE_UPDATE clear).
template <class V>
BOOL QuestRecord_SetColumnEax(CInstanceQuest* pRecord, V InstanceQuestData::* pColumn,
                              const typename DBRecordValue<V>::Type& value)
{
    if (pRecord->*pColumn != value && !(CInstanceQuest::s_TableInfo.m_dwFlags & DBTABLE_UPDATE))
        return BSAssertFail();
    pRecord->SetColumn(pColumn, value);
    return (BOOL)(INT_PTR)pRecord;
}

// What sub_44A360 (std::vector<DWORD>::push_back) leaves in eax: the new end when there was
// room, else the address of the iterator temporary of its insert (a stack address; the address
// of a local here).
int VectorPushBackEax(std::vector<DWORD>& vec, DWORD dwValue)
{
    BOOL bRoom = vec.size() < vec.capacity();
    vec.push_back(dwValue);
    if (bRoom)
        return (int)(INT_PTR)(&vec.front() + vec.size());
    int nTemp = 0;
    return (int)(INT_PTR)&nTemp;
}

// The 0x30D5 quest update {2 or 1, quest ID, slot 10 << 4 | achievement count, sub_580AB0, the
// parts of the mask}; the send result, 0 without a message.
BOOL SendQuestUpdate(CGObjPC_QuestManager* pMgr, sQuestManagerData* pData, BYTE byKind,
                     BYTE byMask)
{
    CGObjPC* pOwner = pMgr->m_pOwner;
    CMsg* pMsg = pOwner->AllocMsgForPeer(0x30D5);
    if (!pMsg)
        return FALSE;
    BYTE by = byKind;
    pMsg->WriteBytes(&by, 1);
    pMsg->WriteBytes(pData->m_pQuestRef + 4, 4);
    by = (BYTE)(QuestManager_Sub580A90(QuestData_GetQuestID(pData),
                                       GetSingleton_CQuestManager()) << 4);
    by |= (BYTE)QuestMgr_GetAchievementCount(QuestData_GetQuestID(pData), pMgr);
    pMsg->WriteBytes(&by, 1);
    by = QuestManager_Sub580AB0(QuestData_GetQuestID(pData), GetSingleton_CQuestManager());
    pMsg->WriteBytes(&by, 1);
    QuestData_WriteToMsg(pData, pMsg, byMask);
    return pOwner->SendMsgToPeer(pMsg);
}

// The 0x30D5 notice {kind, quest ID} (3: done / failed, 4: abandoned).
void SendQuestNotice(CGObjPC_QuestManager* pMgr, sQuestManagerData* pData, BYTE byKind)
{
    CGObjPC* pOwner = pMgr->m_pOwner;
    CMsg* pMsg = pOwner->AllocMsgForPeer(0x30D5);
    if (pMsg)
    {
        BYTE by = byKind;
        pMsg->WriteBytes(&by, 1);
        pMsg->WriteBytes(pData->m_pQuestRef + 4, 4);
        pOwner->SendMsgToPeer(pMsg);
    }
}

}

// ---------------------------------------------------------------------------------------------
// The pooled records

sQuestContents::sQuestContents()
{
    m_dwState = 0;
    m_by32 = 1;
}

void sQuestContents::Release()
{
    PoolObject_Release(this, "sQuestContents");
}

sQuestManagerData::sQuestManagerData()
{
    m_dwTimeLimit = 0;
    Reset();
}

void sQuestManagerData::Release()
{
    PoolObject_Release(this, "sQuestManagerData");
}

void sQuestManagerData::Reset()
{
    m_pOwner = NULL;
    m_pQuestRef = NULL;
    m_pRecord = NULL;
    m_nQuestData1 = 0;
    m_nQuestData2 = 0;
    memset(m_ab21, 0, sizeof(m_ab21));
    m_mapContents.clear();
    m_vecNpcID.clear();
    m_dwTimeLimit = (DWORD)-1;
}

void sEventData::Release()
{
    PoolObject_Release(this, "sEventData");
}

void sEventResult::Release()
{
    PoolObject_Release(this, "sEventResult");
}

sQuestManagerData* QuestManagerData_New()
{
    return PoolObject_Alloc<sQuestManagerData>();
}

void QuestManagerData_Delete(sQuestManagerData** pp)
{
    PoolObject_FreePtr(*pp);
}

sEventData* EventData_New()
{
    return PoolObject_Alloc<sEventData>();
}

void EventData_Delete(sEventData** pp)
{
    PoolObject_FreePtr(*pp);
}

sQuestContents* QuestContents_New()
{
    return PoolObject_Alloc<sQuestContents>();
}

void QuestContents_Delete(sQuestContents** pp)
{
    PoolObject_FreePtr(*pp);
}

sEventResult* EventResult_New()
{
    return PoolObject_Alloc<sEventResult>();
}

void EventResult_Delete(sEventResult** pp)
{
    PoolObject_FreePtr(*pp);
}

// ---------------------------------------------------------------------------------------------
// CGObjPC_QuestManager

CGObjPC_QuestManager::CGObjPC_QuestManager()
{
}

CGObjPC_QuestManager::~CGObjPC_QuestManager()
{
}

// sub_56F4F0 (__stdcall; CGObjPC::vf212): every record of the list whose quest the reference
// data has becomes a quest of the player (status 0 records are set to 4 with their quest data
// zero; the active ones and status 4 are announced); the list is emptied, the owner's quest
// block reset (slot 165).
BOOL QuestManager_Init(CGObjPC_QuestManager* pMgr, CGObjPC* pOwner, void* pQuestList)
{
    std::list<CInstanceQuest*>* pList = (std::list<CInstanceQuest*>*)pQuestList;
    pMgr->m_pOwner = pOwner;
    for (std::list<CInstanceQuest*>::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        CInstanceQuest* pRecord = *it;
        pRecord->ClearAllDirty();
        QuestRefMap& refs = GameRef_QuestMap();
        QuestRefMap::iterator itRef = refs.find(pRecord->QuestID);
        if (itRef == refs.end())
            continue;
        const BYTE* pQuestRef = itRef->second;
        if (!pQuestRef)
            continue;

        sQuestManagerData* pData = QuestManagerData_New();
        pData->m_pOwner = pOwner;
        pData->m_pRecord = pRecord;
        pData->m_pQuestRef = pQuestRef;
        if (pData->m_pRecord->Status == 0)
        {
            pData->m_pRecord->SetColumn(&InstanceQuestData::Status, (BYTE)4);
            pData->m_pRecord->SetColumn(&InstanceQuestData::QuestData1, (__int64)0);
            pData->m_pRecord->SetColumn(&InstanceQuestData::QuestData2, (__int64)0);
        }
        pData->m_nQuestData1 = pData->m_pRecord->QuestData1;
        pData->m_nQuestData2 = pData->m_pRecord->QuestData2;
        memset(pData->m_ab21, 0, sizeof(pData->m_ab21));
        pMgr->m_mapQuest.insert(CGObjPC_QuestManager::QuestMap::value_type(pRecord->QuestID,
                                                                            pData));
        pMgr->m_listQuest.push_back(pData);

        BYTE byStatus = pData->m_pRecord->Status;
        if (byStatus == 1 || byStatus == 7 || byStatus == 8 || byStatus == 4)
        {
            QuestManager_OnQuestAdded(GetSingleton_CQuestManager(),
                                      QuestData_GetQuestID(pData), pOwner);
        }
    }
    pList->clear();
    pMgr->m_pOwner->ResetQuestBlock();
    return TRUE;
}

BOOL CGObjPC_QuestManager::AddAutoQuests()
{
    for (std::vector<CQuestObject*>::iterator it = g_vecAutoQuest.begin();
         it != g_vecAutoQuest.end(); ++it)
    {
        CQuestObject* pQuest = *it;
        if (m_mapQuest.find(QuestObject_GetID(pQuest)) != m_mapQuest.end())
            continue;
        if (m_pOwner->GetLevel() < QuestObject_GetMinLevel(pQuest))
            continue;
        if (QuestMgr_PrepareQuestData(this, QuestObject_GetID(pQuest)))
        {
            BSAssertFail();
            return FALSE;
        }
        QuestMgr_UpdateQuestStatus(this, QuestObject_GetID(pQuest), 1, 1, 1);
        QuestMgr_SaveQuestNow(QuestObject_GetID(pQuest), this);
        Quest::CQuestManager* pQuestMgr = GetSingleton_CQuestManager();
        CGObjPC* pOwner = m_pOwner;
        QuestManager_OnQuestAdded(pQuestMgr, QuestObject_GetID(pQuest), pOwner);
    }

    for (std::vector<CQuestObject*>::iterator it = g_vecEventObject.begin();
         it != g_vecEventObject.end(); ++it)
    {
        CQuestObject* pEvent = *it;
        if (m_mapEventData.find(QuestObject_GetID(pEvent)) != m_mapEventData.end())
            continue;
        sEventData* pData = EventData_New();
        memset(pData->m_abData, 0, sizeof(pData->m_abData));
        m_mapEventData.insert(EventDataMap::value_type(QuestObject_GetID(pEvent), pData));
        GetSingleton_CQuestManager();
        CGObjPC* pOwner = m_pOwner;
        QuestManager_OnEventAdded(QuestObject_GetID(pEvent), pOwner);
    }
    return TRUE;
}

// sub_56F9A0 (__stdcall; CGObjPC::vf214): every event data, contents, quest (its record back to
// the _CHARQUEST table 10) and event result released, every container emptied, no owner.
void QuestManager_Clear(CGObjPC_QuestManager* pMgr)
{
    for (CGObjPC_QuestManager::EventDataMap::iterator it = pMgr->m_mapEventData.begin();
         it != pMgr->m_mapEventData.end(); ++it)
    {
        sEventData* pData = it->second;
        EventData_Delete(&pData);
    }
    pMgr->m_mapEventData.clear();

    if (pMgr->m_mapQuest.size())
    {
        CDBTable* pTable = GetSingleton_CShardDB()->GetTable(10);
        for (CGObjPC_QuestManager::QuestMap::iterator it = pMgr->m_mapQuest.begin();
             it != pMgr->m_mapQuest.end(); ++it)
        {
            sQuestManagerData* pData = it->second;
            for (sQuestManagerData::ContentsMap::iterator itC = pData->m_mapContents.begin();
                 itC != pData->m_mapContents.end(); ++itC)
            {
                sQuestContents* pContents = itC->second;
                QuestContents_Delete(&pContents);
            }
            pData->m_mapContents.clear();
            pData->m_vecNpcID.clear();
            DBTable_ReleaseRecord(pTable, (CDBRecord*)pData->m_pRecord);
            QuestManagerData_Delete(&pData);
        }
    }

    pMgr->m_listQuest.clear();
    pMgr->m_mapQuest.clear();
    pMgr->m_mapInsDungeon.clear();

    if (pMgr->m_mapEventResult.size())
    {
        for (CGObjPC_QuestManager::EventResultMap::iterator it = pMgr->m_mapEventResult.begin();
             it != pMgr->m_mapEventResult.end(); ++it)
        {
            sEventResult* pResult = it->second;
            EventResult_Delete(&pResult);
        }
    }
    pMgr->m_mapEventResult.clear();
    pMgr->m_mapNpcBlock.clear();
    pMgr->m_pOwner = NULL;
}

// sub_56FDF0 (list in ecx, manager pushed; CGObjPC::vf320): per quest the quest data into the
// record, then the UPDATE of its dirty group 2 into the list (when one was built).
void QuestManager_CollectUpdateQueries(std::list<std::string>* pList,
                                       CGObjPC_QuestManager* pMgr)
{
    for (CGObjPC_QuestManager::QuestMap::iterator it = pMgr->m_mapQuest.begin();
         it != pMgr->m_mapQuest.end(); ++it)
    {
        std::string strQuery;
        sQuestManagerData* pData = it->second;
        PCQuest_StoreQuestData((PC_QUEST_DATA_HEAD*)pData);
        ((CDBRecord*)pData->m_pRecord)->BuildUpdate(strQuery, 2);
        if (strQuery.size())
            pList->push_back(strQuery);
    }
}

// sub_56FF50 (manager in eax, ID pushed)
BYTE* QuestMgr_FindQuestData(CGObjPC_QuestManager* pMgr, DWORD dwQuestID)
{
    CGObjPC_QuestManager::QuestMap::iterator it = pMgr->m_mapQuest.find(dwQuestID);
    if (it == pMgr->m_mapQuest.end())
        return NULL;
    return (BYTE*)it->second;
}

// sub_56FFB0 (manager in eax, ID pushed)
BYTE* QuestMgr_FindVolatileEventData(CGObjPC_QuestManager* pMgr, DWORD dwID)
{
    CGObjPC_QuestManager::EventDataMap::iterator it = pMgr->m_mapEventData.find(dwID);
    if (it == pMgr->m_mapEventData.end())
        return NULL;
    return (BYTE*)it->second;
}

// sub_570010 (stream in eax, manager pushed; CGObjPC::vf294): the automatic quests added (0
// asserted), then WORD count + the IDs of the quests with status 4, 5 or 6, then BYTE count +
// per other quest {ID, the composite item max (or slot 10) << 4 | achievement count, sub_580AB0,
// the parts of the mask}; then the quest ID vectors of the owner refilled.
void QuestManager_WriteToStream(CByteStream* pStream, CGObjPC_QuestManager* pMgr)
{
    int nDone = 0;
    BYTE byActive = 0;
    if (!pMgr->AddAutoQuests())
        BSAssertFail();

    WORD wPosDone = (WORD)pStream->m_nWritePos;
    pStream->Write<WORD>(0);
    for (CGObjPC_QuestManager::QuestList::iterator it = pMgr->m_listQuest.begin();
         it != pMgr->m_listQuest.end(); ++it)
    {
        sQuestManagerData* pData = *it;
        BYTE byStatus = pData->m_pRecord->Status;
        if (byStatus == 5 || byStatus == 4 || byStatus == 6)
        {
            ++nDone;
            pStream->Write<DWORD>(QuestData_GetQuestID(pData));
        }
    }
    *(WORD*)(pStream->m_pBuffer + wPosDone) = (WORD)nDone;

    WORD wPosActive = (WORD)pStream->m_nWritePos;
    pStream->Write<BYTE>(0);
    for (CGObjPC_QuestManager::QuestList::iterator it = pMgr->m_listQuest.begin();
         it != pMgr->m_listQuest.end(); ++it)
    {
        sQuestManagerData* pData = *it;
        BYTE byStatus = pData->m_pRecord->Status;
        if (byStatus == 5 || byStatus == 4 || byStatus == 6)
            continue;

        ++byActive;
        BYTE byMask = 8;
        for (sQuestManagerData::ContentsMap::iterator itC = pData->m_mapContents.begin();
             itC != pData->m_mapContents.end(); ++itC)
        {
            if (itC->second->m_dwState == 1)
            {
                byMask = 0x18;
                break;
            }
        }
        if (pData->m_dwTimeLimit != (DWORD)-1)
            byMask |= 4;
        if (QuestData_HasNpcIDs(pData))
            byMask |= 0x40;

        pStream->Write<DWORD>(QuestData_GetQuestID(pData));
        CGObjPC* pOwner = pMgr->m_pOwner;
        BYTE byMax;
        if (pOwner->IsQuestByCompositeItem(QuestData_GetQuestID(pData)))
            byMax = pOwner->GetMaxCountOfQuestByCompositeItem(QuestData_GetQuestID(pData));
        else
            byMax = QuestManager_Sub580A90(QuestData_GetQuestID(pData),
                                           GetSingleton_CQuestManager());
        BYTE by = (BYTE)(QuestMgr_GetAchievementCount(QuestData_GetQuestID(pData), pMgr) |
                         (byMax << 4));
        pStream->Write<BYTE>(by);
        by = QuestManager_Sub580AB0(QuestData_GetQuestID(pData), GetSingleton_CQuestManager());
        pStream->Write<BYTE>(by);
        QuestData_WriteToStream(pStream, pData, byMask);
    }
    *(BYTE*)(pStream->m_pBuffer + wPosActive) = byActive;
    QuestMgr_FillQuestIDVectors(pMgr);
}

// sub_5703B0 (__stdcall; manager and the nine arguments): the contents of the index (new from
// the pool or the existing one) get the text and the values, state 1; unless dwArg9 is set an
// active quest sends its update (mask 0x10, 0x50 with NPC IDs; dwArg9 is tested as a DWORD).
// eax: 0 without the quest; with dwArg9 the address of the insert's result (a stack address) or
// the existing contents; the status of an inactive quest (QuestStatusEax), else the send result.
BOOL QuestMgr_UpdateContentsString(CGObjPC_QuestManager* pMgr, DWORD dwQuestID, DWORD dwIndex,
                                   DWORD dwText, DWORD dwArg4, DWORD dwArg5, DWORD dwArg6,
                                   DWORD dwArg7, DWORD dwArg8, DWORD dwArg9)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    if (!pData)
        return FALSE;

    BYTE byIndex = (BYTE)dwIndex;
    const char* pszText = (const char*)dwText;
    BOOL nEax;
    sQuestManagerData::ContentsMap::iterator it = pData->m_mapContents.find(byIndex);
    if (it == pData->m_mapContents.end())
    {
        sQuestContents* pContents = QuestContents_New();
        pContents->m_by32 = (BYTE)dwArg8;
        pContents->m_strText.assign(pszText, strlen(pszText));
        pContents->m_by25 = (BYTE)dwArg4;
        pContents->m_dw2A = dwArg6;
        pContents->m_dw2E = dwArg7;
        pContents->m_dw26 = dwArg5;
        pContents->m_dwState = 1;
        std::pair<sQuestManagerData::ContentsMap::iterator, bool> res =
            pData->m_mapContents.insert(sQuestManagerData::ContentsMap::value_type(byIndex,
                                                                                   pContents));
        nEax = (BOOL)(INT_PTR)&res;
    }
    else
    {
        pData->m_mapContents[byIndex]->m_by32 = (BYTE)dwArg8;
        pData->m_mapContents[byIndex]->m_strText.assign(pszText, strlen(pszText));
        pData->m_mapContents[byIndex]->m_dwState = 1;
        pData->m_mapContents[byIndex]->m_by25 = (BYTE)dwArg4;
        pData->m_mapContents[byIndex]->m_dw26 = dwArg5;
        pData->m_mapContents[byIndex]->m_dw2A = dwArg6;
        sQuestContents* pContents = pData->m_mapContents[byIndex];
        pContents->m_dw2E = dwArg7;
        nEax = (BOOL)(INT_PTR)pContents;
    }

    if (dwArg9)
        return nEax;
    if (!IsActiveQuestStatus(pMgr, dwQuestID))
        return QuestStatusEax(pData);
    BYTE byMask = 0x10;
    if (QuestData_HasNpcIDs(pData))
        byMask = 0x50;
    return SendQuestUpdate(pMgr, pData, 2, byMask);
}

// sub_570650 (quest ID in ecx, month in eax; manager, hours, no-send flag pushed): the time
// limit of an active quest (or with the flag): -1, or bits 20..25 the month, 10..14 the day
// (hours / 24), 15..19 the hour (hours % 24); without the flag the update is sent (mask 4).
// eax: 0 without the quest, the status of an inactive quest without the flag (QuestStatusEax);
// with the flag the hour bits of the new limit (the status for -1), else the send result.
BOOL QuestMgr_UpdateTimeLimit(DWORD dwArg1, DWORD dwArg3, CGObjPC_QuestManager* pMgr,
                              DWORD dwArg2, DWORD dwArg4)
{
    DWORD dwQuestID = dwArg1;
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    if (!pData)
        return FALSE;
    BYTE byNoSend = (BYTE)dwArg4;
    if (!IsActiveQuestStatus(pMgr, dwQuestID) && !byNoSend)
        return QuestStatusEax(pData);

    BOOL nEax;
    int nHours = (int)dwArg2;
    if (nHours == -1)
    {
        pData->m_dwTimeLimit = (DWORD)-1;
        nEax = QuestStatusEax(pData);
    }
    else
    {
        int nDays = nHours / 24;
        nEax = ((nHours + 8 * nDays) << 15) & 0xF8000;
        pData->m_dwTimeLimit = (DWORD)nEax |
                               (((nDays & 0x1F) | (((int)dwArg3 & 0x3F) << 10)) << 10);
    }
    if (byNoSend)
        return nEax;
    return SendQuestUpdate(pMgr, pData, 2, 4);
}

// sub_5707E0 (quest ID in eax, manager pushed): the start data of the quest (kind 1): mask 8,
// 0x18 when a contents of the indexes 1 .. count has state 1, | 4 with a time limit, | 0x40 with
// NPC IDs. The send result; FALSE without the quest or a message.
BOOL QuestMgr_UpdateStartDataAll(DWORD dwArg1, CGObjPC_QuestManager* pMgr)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwArg1);
    if (!pData)
        return FALSE;

    BYTE byMask = 8;
    for (unsigned int i = 0; i < pData->m_mapContents.size(); ++i)
    {
        // BUG(GS-1110): the indexes 1 .. count through operator[]: a missing index inserts a
        // NULL contents and it is dereferenced.
        if (pData->m_mapContents[(BYTE)(i + 1)]->m_dwState == 1)
        {
            byMask = 0x18;
            break;
        }
    }
    if (pData->m_dwTimeLimit != (DWORD)-1)
        byMask |= 4;
    if (QuestData_HasNpcIDs(pData))
        byMask |= 0x40;
    return SendQuestUpdate(pMgr, pData, 1, byMask);
}

// sub_570960 (manager in eax, quest ID in esi, NPC ID pushed): a non-zero NPC ID is appended to
// an active quest. eax: 0 without the quest, the push's (VectorPushBackEax), else the status
// (QuestStatusEax).
BOOL QuestMgr_UpdateNpcID(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwArg1);
    if (!pData)
        return FALSE;
    if (IsActiveQuestStatus(pMgr, dwArg1) && dwArg2)
        return VectorPushBackEax(pData->m_vecNpcID, dwArg2);
    return QuestStatusEax(pData);
}

// sub_5709C0 (__stdcall manager, quest ID, status, notify, keep data): a new status into the
// record. With notify: 4 / 5 / 6 send {3, ID} (status 4 with dwArg4 also clears the quest
// data) and drop the ID from the owner's vectors; 1 / 8 move the ID and any other status sends
// the update (mask 8, 0x48 for 8 with NPC IDs). Without notify: 6 sends {4, ID}, clears the
// quest data and drops the ID; 1 / 8 move it. eax: the record for an unchanged status, the
// result of the last ID move, the send result (0 without a message), else the setter's.
BOOL QuestMgr_UpdateQuestStatus(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2,
                                DWORD dwArg3, DWORD dwArg4)
{
    DWORD dwQuestID = dwArg1;
    BYTE byStatus = (BYTE)dwArg2;
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    // BUG(GS-1111): asserted only; a quest the player does not have is dereferenced (NULL).
    if (!pData)
        BSAssertFail();
    CInstanceQuest* pRecord = pData->m_pRecord;
    if (byStatus == pRecord->Status)
        return (BOOL)(INT_PTR)pRecord;
    BOOL nEax = QuestRecord_SetColumnEax(pRecord, &InstanceQuestData::Status, byStatus);

    BOOL bClearData = FALSE;
    if (dwArg3)
    {
        switch (byStatus)
        {
        case 5:
        case 4:
        case 6:
            SendQuestNotice(pMgr, pData, 3);
            bClearData = (byStatus == 4 && dwArg4);
            goto drop;
        case 1:
            QuestMgr_AddAcceptedQuestID(pMgr, dwQuestID);
            break;
        case 8:
            QuestMgr_RemoveAcceptedQuestID(dwQuestID, pMgr);
            QuestMgr_AddCompletedQuestID(pMgr, dwQuestID);
            byStatus = 8;
            break;
        }

        BYTE byMask = 8;
        if (pData->m_vecNpcID.size() && byStatus == 8)
            byMask = 0x48;
        return SendQuestUpdate(pMgr, pData, 2, byMask);
    }

    switch (byStatus)
    {
    case 6:
        SendQuestNotice(pMgr, pData, 4);
        bClearData = TRUE;
        goto drop;
    case 1:
        return QuestMgr_AddAcceptedQuestID(pMgr, dwQuestID);
    case 8:
        QuestMgr_RemoveAcceptedQuestID(dwQuestID, pMgr);
        return QuestMgr_AddCompletedQuestID(pMgr, dwQuestID);
    default:
        return nEax;
    }

drop:
    if (bClearData)
    {
        pData->m_pRecord->SetColumn(&InstanceQuestData::QuestData1, (__int64)0);
        pData->m_pRecord->SetColumn(&InstanceQuestData::QuestData2, (__int64)0);
        pData->m_nQuestData1 = 0;
        pData->m_nQuestData2 = 0;
    }
    QuestMgr_RemoveAcceptedQuestID(dwQuestID, pMgr);
    return QuestMgr_RemoveCompletedQuestID(pMgr, dwQuestID);
}

// sub_570C90 (quest ID in eax, manager pushed): the status of the record, 4 without the quest.
BYTE QuestMgr_GetQuestStatus(DWORD dwQuestID, CGObjPC_QuestManager* pMgr)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    if (!pData)
        return 4;
    return pData->m_pRecord->Status;
}
