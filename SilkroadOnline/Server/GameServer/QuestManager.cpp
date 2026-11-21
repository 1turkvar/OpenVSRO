#include "GameServer/QuestManager.h"

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefRecords.h"            // RefQuest
#include "ServerCommon/ReferenceData.h"         // CReferenceData::m_mapQuest
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "GameServer/EventArg.h"
#include "GameServer/GameExtern.h"
#include "GameServer/QuestGameServer.h"

// ---------------------------------------------------------------------------------------------
// Defined elsewhere

// sub_63E560 (GObjPC_QuestManager.cpp; provided by GS88): CEventHandlers::Fire of the handlers,
// a result above 3 asserted. The result.
int EventHandlers_FireChecked(CEventArg* pArg, int nKind, int nEvent, CEventHandlers* pHandlers);
// 0xD6A9F0: the event handlers of the game (provided by GS88).
extern CEventHandlers* g_pGlobalEventHandlers;

// ---------------------------------------------------------------------------------------------
// Provided by GS162 / GS189 / GS203: the quest scripts.

// 0xC826F4: the quest script data (sub_92CD90, 0x3804 bytes): +0x37B4 the count of the quest
// list, +0x37B8 the code names of the quest list (std::vector<std::string>).
class CQuestScriptData;
extern CQuestScriptData* g_pQuestScriptData;
// sub_870590 (__cdecl): the quest script data back to its start values.
int QuestScriptData_Reset();
// sub_869B60 (__cdecl): every *.sct file of ./Script/VIETNAM/ loaded into the script state.
int QuestScript_LoadFiles();
// 0xD23718: the script state; sub_976B70 (state in eax, text in edi, GS203): runs the text.
extern void* g_pScriptState;
bool ScriptState_DoString(void** ppState, const char* pszText);
// sub_915470 (GS189): the quest scripts set up with g_pQuestGameServer. Returns 1.
BYTE QuestScripts_Initialize();

namespace
{

// The quest list of the script data (see g_pQuestScriptData).
inline int QuestScriptData_GetListCount()
{
    return *(const int*)((const BYTE*)g_pQuestScriptData + 0x37B4);
}

inline std::vector<std::string>& QuestScriptData_GetList()
{
    return *(std::vector<std::string>*)((BYTE*)g_pQuestScriptData + 0x37B8);
}

// What push_back leaves in eax when it does not grow the vector: the new end. A push_back that
// reallocates leaves the result of its insert helper instead (library internals).
template <class V>
inline int VectorEnd(V& vec)
{
    return (int)(INT_PTR)vec.end()._Myptr;
}

}   // namespace

// ---------------------------------------------------------------------------------------------
// The objects (0xCE25DC / 0xCE25EC / 0xCE25FC have no initializer in the original: zero-filled
// and never destroyed; here they are ordinary vectors).

std::vector<CQuestBase*> g_vecAutoQuest;
std::vector<CQuestBase*> g_vecEventObject;
std::vector<DWORD> g_vecGlobalEventID;

Quest::CQuestManager* g_pQuestManager = NULL;

// ---------------------------------------------------------------------------------------------
// Quest::CQuestManager

// The singleton step runs first (assert, g_pQuestManager); +0x3C stays as it is (zero).
Quest::CQuestManager::CQuestManager()
{
}

Quest::CQuestManager::~CQuestManager()
{
}

Quest::CQuestManager g_QuestManager;

// ---------------------------------------------------------------------------------------------
// The functions of the manager

BYTE QuestManager_Initialize(Quest::CQuestManager* pMgr)
{
    CReferenceData::RefQuestMap& map =
        ((CReferenceData*)GetSingleton_CGameReferenceData())->m_mapQuest;
    size_t nCount = map.size();
    CReferenceData::RefQuestMap::iterator it = map.begin();
    for (size_t i = 0; i < nCount; ++i, ++it)
    {
        const RefQuest* pRef = it->second;
        pMgr->m_mapCodeName.insert(
            Quest::CQuestManager::CodeNameMap::value_type(pRef->CodeName, pRef));
    }
    QuestScripts_Initialize();
    return 1;
}

int __stdcall QuestManager_Sub57FFE0(Quest::CQuestManager* pMgr, DWORD dwArg1, DWORD dwArg2)
{
    CQuestBase* pQuest = (CQuestBase*)(DWORD_PTR)dwArg2;
    if (pQuest->IsEvent())
    {
        g_vecEventObject.push_back(pQuest);
    }
    else
    {
        Quest::CQuestManager::QuestMap::iterator it = pMgr->m_mapQuest.find(dwArg1);
        if (it != pMgr->m_mapQuest.end())
        {
            // "RegisterQuest error: the quest is not registered or a duplicate quest"
            return LogPrintf(0x1000000,
                             "RegisterQuest\xBF\xA1\xB7\xAF : \xC4\xF9\xBD\xBA\xC6\xAE \xB5\xEE"
                             "\xB7\xCF \xC0\xCC \xBE\xC8\xB5\xC7\xBE\xFA\xB0\xC5\xB3\xAA \xC1\xDF"
                             "\xBA\xB9 \xC4\xF9\xBD\xBA\xC6\xAE  [%d][%s]",
                             dwArg1, pQuest->GetName());
        }
        pMgr->m_mapQuest.insert(Quest::CQuestManager::QuestMap::value_type(dwArg1, pQuest));
        if (pQuest->IsAutoQuest())
            g_vecAutoQuest.push_back(pQuest);
    }
    // eax: the BYTE of slot 12 over what the call left in the upper bytes.
    int nGlobal = pQuest->IsGlobalEvent();
    if ((BYTE)nGlobal != 1)
        return nGlobal;
    g_vecGlobalEventID.push_back(dwArg1);
    return VectorEnd(g_vecGlobalEventID);
}

int QuestManager_CheckEventSlot0(Quest::CQuestManager* pMgr, DWORD dwID, DWORD dwArg)
{
    return pMgr->m_pEventHandler->CheckEvent0(dwID, dwArg);
}

BOOL QuestManager_GetObjEventIDs(Quest::CQuestManager* pMgr, CGObjChar* pObj,
                                 std::vector<DWORD>* pvecID)
{
    return pMgr->m_pEventHandler->GetObjEventIDs(pObj, pvecID);
}

int QuestManager_CheckEventSlot2(Quest::CQuestManager* pMgr, DWORD dwID, CGObj* pObj)
{
    return pMgr->m_pEventHandler->CheckEvent2(dwID, pObj);
}

int QuestManager_CheckEventSlot3(Quest::CQuestManager* pMgr, DWORD dwID, int nEvent,
                                 DWORD dwArg)
{
    return pMgr->m_pEventHandler->CheckEvent3(dwID, nEvent, dwArg);
}

BOOL QuestManager_GetKind53EventIDs(Quest::CQuestManager* pMgr, std::vector<DWORD>* pvecID)
{
    return pMgr->m_pEventHandler->GetKind53EventIDs(pvecID);
}

int QuestManager_Sub580100(Quest::CQuestManager* pMgr, DWORD dwQuestID)
{
    return pMgr->m_pEventHandler->CheckQuest5(dwQuestID);
}

int QuestManager_Sub580130(DWORD dwArg1, Quest::CQuestManager* pMgr)
{
    CQuestBase* pQuest = QuestManager_FindQuest(pMgr, dwArg1);
    if (!pQuest)
        return 0;
    return pQuest->GetMinLevel();
}

int QuestManager_Sub580150(Quest::CQuestManager* pMgr, DWORD dwArg1, DWORD dwArg2)
{
    Quest::CQuestManager::ValueMap& map = pMgr->m_mapValue;
    if (map.find(dwArg1) == map.end())
    {
        if ((int)dwArg2 <= 0)
            return BSAssertFail();
        std::pair<Quest::CQuestManager::ValueMap::iterator, bool> result =
            map.insert(Quest::CQuestManager::ValueMap::value_type(dwArg1, dwArg2));
        return (int)(INT_PTR)&result;
    }
    DWORD& dwValue = map[dwArg1];
    dwValue += dwArg2;
    return (int)(INT_PTR)&dwValue;
}

int QuestManager_Sub5801E0(Quest::CQuestManager* pMgr, DWORD dwArg1)
{
    Quest::CQuestManager::ValueMap::iterator it = pMgr->m_mapValue.find(dwArg1);
    if (it == pMgr->m_mapValue.end())
        return 0;
    return (int)it->second;
}

int QuestManager_Sub580240(Quest::CQuestManager* pMgr, DWORD dwArg2, DWORD dwArg1)
{
    std::vector<DWORD>& vec = pMgr->m_vecValue;
    for (std::vector<DWORD>::iterator it = vec.begin(); it != vec.end(); ++it)
    {
        if (dwArg1 != *it)
            continue;
        if (dwArg2)
            BSAssertFail();
        else
            // BUG(GS-1171): the loop goes on with ++ after the erase: the next value is skipped
            // and erasing the last one steps past the end (std::out_of_range).
            vec.erase(it);
    }
    if (dwArg2)
    {
        vec.push_back(dwArg1);
        return VectorEnd(vec);
    }
    return (int)(INT_PTR)&vec;
}

int QuestManager_Sub5802D0(Quest::CQuestManager* pMgr, DWORD dwArg1)
{
    for (std::vector<DWORD>::iterator it = pMgr->m_vecValue.begin();
         it != pMgr->m_vecValue.end(); ++it)
    {
        if (dwArg1 == *it)
            return 0;
    }
    return 1;
}

CQuestBase* QuestManager_FindQuest(Quest::CQuestManager* pMgr, DWORD dwQuestID)
{
    Quest::CQuestManager::QuestMap::iterator it = pMgr->m_mapQuest.find(dwQuestID);
    if (it == pMgr->m_mapQuest.end())
        return NULL;
    return it->second;
}

BOOL __stdcall QuestManager_RaiseUseItemEvent(Quest::CQuestManager* pMgr, CGObjPC* pPC,
                                              CGItem* pItem)
{
    for (Quest::CQuestManager::QuestMap::iterator it = pMgr->m_mapQuest.begin();
         it != pMgr->m_mapQuest.end(); ++it)
    {
        DWORD dwID = it->first;
        if (!QuestManager_CheckEventSlot3(pMgr, dwID, 22, (DWORD)(DWORD_PTR)pItem))
            continue;
        CQuestBase* pQuest = it->second;
        if (!pQuest)
        {
            // "RaiseEvent error: the quest cannot be found"
            LogPrintf(0x1000000,
                      "RaiseEvent\xBF\xA1\xB7\xAF : \xC7\xD8\xB4\xE7 \xC4\xF9\xBD\xBA\xC6\xAE"
                      "\xB8\xA6 \xC3\xA3\xC0\xBB \xBC\xF6 \xBE\xF8\xB4\xD9 [%d]",
                      dwID);
            return FALSE;
        }
        if (pQuest->CheckRaise((DWORD)(DWORD_PTR)pPC, (DWORD)(DWORD_PTR)pItem))
            return TRUE;
    }
    for (std::vector<CQuestBase*>::iterator it = g_vecEventObject.begin();
         it != g_vecEventObject.end(); ++it)
    {
        CQuestBase* pEvent = *it;
        if (!pEvent)
            return FALSE;
        if (QuestManager_CheckEventSlot3(pMgr, pEvent->GetID(), 22, (DWORD)(DWORD_PTR)pItem) &&
            pEvent->CheckRaise((DWORD)(DWORD_PTR)pPC, (DWORD)(DWORD_PTR)pItem))
            return TRUE;
    }
    return FALSE;
}

int QuestManager_OnQuestDataJob(Quest::CQuestManager* pMgr, DWORD dwQuestID, CGObjPC* pPC,
                                int nKind, CGObjPC* pPC2, int nFive, int nZero)
{
    DWORD dwArg1 = (DWORD)(DWORD_PTR)pPC2;
    DWORD dwPlayer = (DWORD)(DWORD_PTR)pPC;
    if (!nZero)
    {
        CQuestBase* pObj;
        if (dwQuestID >= 10000)
        {
            pObj = QuestManager_FindEventObject(dwQuestID);
            if (!pObj)
            {
                // "Event:RaiseEvent error: the event cannot be found"
                return LogPrintf(0x1000000,
                                 "Event:RaiseEvent\xBF\xA1\xB7\xAF : \xC7\xD8\xB4\xE7 Event"
                                 "\xB8\xA6 \xC3\xA3\xC0\xBB \xBC\xF6 \xBE\xF8\xB4\xD9 [%d]",
                                 dwQuestID);
            }
        }
        else
        {
            pObj = QuestManager_FindQuest(pMgr, dwQuestID);
            if (!pObj)
            {
                // "Quest:RaiseEvent error: the quest cannot be found"
                return LogPrintf(0x1000000,
                                 "Quest:RaiseEvent\xBF\xA1\xB7\xAF : \xC7\xD8\xB4\xE7 \xC4\xF9"
                                 "\xBD\xBA\xC6\xAE\xB8\xA6 \xC3\xA3\xC0\xBB \xBC\xF6 \xBE\xF8"
                                 "\xB4\xD9 [%d]",
                                 dwQuestID);
            }
        }
        return pObj->RaiseEvent(dwArg1, nFive, nKind, dwPlayer);
    }

    for (Quest::CQuestManager::QuestMap::iterator it = pMgr->m_mapQuest.begin();
         it != pMgr->m_mapQuest.end(); ++it)
    {
        CQuestBase* pQuest = it->second;
        if (!pQuest)
        {
            // "All RaiseEvent error: a missing quest is in there"
            return LogPrintf(0x1000000,
                             "All RaiseEvent\xBF\xA1\xB7\xAF : \xBE\xF8\xB4\xC2 \xC4\xF9\xBD\xBA"
                             "\xC6\xAE\xB0\xA1 \xB5\xE9\xBE\xEE\xB0\xA1 \xC0\xD6\xB1\xB8\xB8\xB8");
        }
        pQuest->RaiseEvent(dwArg1, nFive, nKind, dwPlayer);
    }
    for (std::vector<CQuestBase*>::iterator it = g_vecEventObject.begin();
         it != g_vecEventObject.end(); ++it)
    {
        if (!*it)
        {
            // "All RaiseEvent error: a missing event is in there"
            return LogPrintf(0x1000000,
                             "All RaiseEvent\xBF\xA1\xB7\xAF : \xBE\xF8\xB4\xC2 \xC0\xCC\xBA\xA5"
                             "\xC6\xAE\xB0\xA1 \xB5\xE9\xBE\xEE\xB0\xA1 \xC0\xD6\xB3\xD7");
        }
        (*it)->RaiseEvent(dwArg1, nFive, nKind, dwPlayer);
    }
    return VectorEnd(g_vecEventObject);
}

int __stdcall QuestManager_OnQuestAdded(Quest::CQuestManager* pMgr, DWORD dwQuestID,
                                        CGObjPC* pPC)
{
    int nResult;
    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)(DWORD_PTR)pPC);
        arg.WriteDWORD(dwQuestID);
        nResult = EventHandlers_FireChecked(&arg, 0, 17, g_pGlobalEventHandlers);
    }
    if (nResult == 3)
        return nResult;
    CQuestBase* pQuest = QuestManager_FindQuest(pMgr, dwQuestID);
    if (!pQuest)
        return 0;
    pQuest->OnAccepted(pPC);
    CGameEventArg arg;
    arg.WriteDWORD((DWORD)(DWORD_PTR)pPC);
    arg.WriteDWORD(dwQuestID);
    return EventHandlers_FireChecked(&arg, 2, 17, g_pGlobalEventHandlers);
}

const BYTE* QuestManager_FindQuestByCodeName(const char* pszCodeName, Quest::CQuestManager* pMgr)
{
    Quest::CQuestManager::CodeNameMap::iterator it =
        pMgr->m_mapCodeName.find(std::string(pszCodeName));
    if (it == pMgr->m_mapCodeName.end())
        return NULL;
    return (const BYTE*)it->second;
}

// The same function (0x580900) under the name of GItemExpendableUse.h.
const BYTE* QuestManager_FindQuestByName(const char* pszName, Quest::CQuestManager* pMgr)
{
    return QuestManager_FindQuestByCodeName(pszName, pMgr);
}

CQuestBase* __stdcall QuestManager_FindEventObject(DWORD dwEventID)
{
    for (std::vector<CQuestBase*>::iterator it = g_vecEventObject.begin();
         it != g_vecEventObject.end(); ++it)
    {
        CQuestBase* pEvent = *it;
        if (pEvent->GetID() == dwEventID)
            return pEvent;
    }
    BSAssertFail();
    return NULL;
}

int QuestManager_OnEventAdded(DWORD dwEventID, CGObjPC* pPC)
{
    CQuestBase* pEvent = QuestManager_FindEventObject(dwEventID);
    if (!pEvent)
        return 0;
    return pEvent->OnAccepted(pPC);
}

BYTE QuestManager_Sub580A90(DWORD dwQuestID, Quest::CQuestManager* pMgr)
{
    CQuestBase* pQuest = QuestManager_FindQuest(pMgr, dwQuestID);
    if (!pQuest)
        return 0;
    return pQuest->Slot10();
}

BYTE QuestManager_Sub580AB0(DWORD dwArg1, Quest::CQuestManager* pMgr)
{
    CQuestBase* pQuest = QuestManager_FindQuest(pMgr, dwArg1);
    if (!pQuest)
        return 0;
    return pQuest->Slot11();
}

// The count of the list is read once; the list itself on every step (checked access).
int QuestManager_ResetScripts(Quest::CQuestManager* pMgr)
{
    LogPrintf(0x1000000, "Quest Script Data Reset Start");
    QuestScriptData_Reset();
    QuestScript_LoadFiles();
    ScriptState_DoString(&g_pScriptState, "QUEST_LIST()");
    int nCount = QuestScriptData_GetListCount();
    for (int i = 0; i < nCount; ++i)
    {
        const BYTE* pRow = QuestManager_FindQuestByCodeName(
            QuestScriptData_GetList().at(i).c_str(), pMgr);
        if (!pRow)
            continue;
        const RefQuest* pRef = (const RefQuest*)pRow;
        // BUG(GS-1172): a listed quest without a quest object is used as NULL.
        CQuestBase* pQuest = QuestManager_FindQuest(pMgr, pRef->ID);
        pQuest->OnScriptReset13(pRef->ID, pRef->CodeName.c_str());
        pQuest->OnScriptReset14(pRef->ID, pRef->CodeName.c_str());
    }
    return LogPrintf(0x1000000, "Quest Script Data Reset End");
}

int QuestManager_Update()
{
    return g_pQuestGameServer->UpdateTimers();
}
