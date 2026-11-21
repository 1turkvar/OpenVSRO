#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>
#include <vector>

#include "GameServer/GameSingleton.h"
#include "GameServer/GameServerExtern.h"        // g_pQuestManager

class CGObj;
class CGObjChar;
class CGObjPC;
class CGItem;
struct RefQuest;

// QuestManager.cpp: Quest::CQuestManager (0x57FC50 .. 0x5813C0), the quest and event objects
// of the quest scripts by ID and the quest references by code name, the event raises of the
// game into them, and the handler the scripts register (Quest::CGameServer slot 33).

// ---------------------------------------------------------------------------------------------
// Provided by GS162 (0x871B80 ..): CQuestBase (vftable 0xB2A7FC, 20 slots), the quest / event
// object of a script. Only the slots this part calls, in vtable order; the bodies belong to the
// owning part (declared pure here).
class CQuestBase
{
public:
    virtual int Slot00() = 0;                                               // 0
    // 1: TRUE when the object takes the raise (item use: player, item).
    virtual int CheckRaise(DWORD dwArg1, DWORD dwArg2) = 0;                 // 1
    // 2: the event raise (pushed arguments, then the kind in ebx and the player in edi of the
    // quest manager).
    virtual int RaiseEvent(DWORD dwArg1, DWORD dwArg2, DWORD dwKind, DWORD dwPlayer) = 0; // 2
    // 3: the object was accepted by the player.
    virtual int OnAccepted(CGObjPC* pPC) = 0;                               // 3
    virtual int Slot04() = 0;                                               // 4
    virtual const char* GetName() = 0;                                      // 5
    virtual DWORD GetID() = 0;                                              // 6
    virtual int IsAutoQuest() = 0;                                          // 7
    virtual int GetMinLevel() = 0;                                          // 8
    virtual BYTE IsEvent() = 0;                                             // 9
    virtual BYTE Slot10() = 0;                                              // 10
    virtual BYTE Slot11() = 0;                                              // 11
    // 12: 1 for an event every kill / pick is shared for (g_vecGlobalEventID).
    virtual BYTE IsGlobalEvent() = 0;                                       // 12
    // 13 / 14: the script data of the quest was reloaded (ID, code name).
    virtual void OnScriptReset13(DWORD dwID, const char* pszCodeName) = 0;  // 13
    virtual void OnScriptReset14(DWORD dwID, const char* pszCodeName) = 0;  // 14
};

// Provided by GS162: the 4-byte member +04 of the quest manager (its constructor sub_869AE0
// binds the script state 0xD23718 and creates the quest script data 0xC826F4; no destructor).
struct CQuestScriptHost
{
    CQuestScriptHost();

    DWORD   m_dw00;
};

C_ASSERT(sizeof(CQuestScriptHost) == 4);

namespace Quest
{

// The handler the quest scripts register (+0x3C of the manager, slot 33 of Quest::CGameServer).
// The quest manager only jumps to its slots with the arguments of its callers (sub_5800D0 ..
// sub_580120); the class is the scripts' (not in this part).
class IQuestEventHandler
{
public:
    virtual int CheckEvent0(DWORD dwID, DWORD dwArg) = 0;                   // 0
    virtual BOOL GetObjEventIDs(CGObjChar* pObj, std::vector<DWORD>* pvecID) = 0; // 1
    virtual int CheckEvent2(DWORD dwID, CGObj* pObj) = 0;                   // 2
    virtual int CheckEvent3(DWORD dwID, int nEvent, DWORD dwArg) = 0;       // 3
    virtual BOOL GetKind53EventIDs(std::vector<DWORD>* pvecID) = 0;         // 4
    virtual int CheckQuest5(DWORD dwQuestID) = 0;                           // 5
};

// Quest::CQuestManager (vftable 0xAFD984, 1 slot, 0x40 bytes; the object 0xCE2610, made by
// the dynamic initializer 0x57FC50, destroyed by the atexit 0xAD2180; g_pQuestManager
// 0xD6A984 set and cleared by the singleton step).
class CQuestManager : public CGameSingletonT<CQuestManager, &g_pQuestManager>
{
public:
    typedef std::map<DWORD, CQuestBase*>            QuestMap;
    typedef std::map<std::string, const RefQuest*>  CodeNameMap;
    typedef std::map<DWORD, DWORD>                  ValueMap;

    // Inlined in the dynamic initializer 0x57FC50.
    CQuestManager();
    // 0x57FDD0 (slot 0 0x57FD10, the deleting destructor).
    virtual ~CQuestManager();                                               // 0

    CQuestScriptHost        m_ScriptHost;       // +04
    QuestMap                m_mapQuest;         // +08 the quests (IDs below 10000)
    CodeNameMap             m_mapCodeName;      // +14 the _RefQuest rows by CodeName
    ValueMap                m_mapValue;         // +20 a DWORD per key (slots 22 / 23)
    std::vector<DWORD>      m_vecValue;         // +2C a set of DWORDs (slots 24 / 25)
    IQuestEventHandler*     m_pEventHandler;    // +3C slot 33 (zero until set)
};

C_ASSERT(sizeof(std::map<DWORD, DWORD>) == 0x0C);
C_ASSERT(sizeof(std::vector<DWORD>) == 0x10);

}   // namespace Quest

// The quest manager object (0xCE2610).
extern Quest::CQuestManager g_QuestManager;

// The automatic quests (0xCE25DC), the event objects (0xCE25EC, IDs 10000 and up) and the event
// IDs every kill / pick is shared for (0xCE25FC, GObjChar.h) of the registered objects.
extern std::vector<CQuestBase*> g_vecAutoQuest;
extern std::vector<CQuestBase*> g_vecEventObject;
extern std::vector<DWORD> g_vecGlobalEventID;

// Slot 6 the ID and slot 8 the minimum level of a quest / event object.
inline DWORD QuestObject_GetID(CQuestBase* pObj)
{
    return pObj->GetID();
}

inline int QuestObject_GetMinLevel(CQuestBase* pObj)
{
    return pObj->GetMinLevel();
}

// ---------------------------------------------------------------------------------------------
// The functions of the manager (the original register conventions in the comments). The names
// of the earlier parts are kept.

// sub_57FE70 (__stdcall): the _RefQuest rows by CodeName, then the quest scripts are set up
// (sub_915470). Returns 1.
BYTE QuestManager_Initialize(Quest::CQuestManager* pMgr);
// sub_57FFE0 (__stdcall; RegisterQuest): an event object goes to g_vecEventObject; a quest
// into the map unless its ID is there (logged, the log's result returned), an automatic one
// also to g_vecAutoQuest; slot 12 == 1 adds the ID to g_vecGlobalEventID. Returns what the
// last call left in eax.
int __stdcall QuestManager_Sub57FFE0(Quest::CQuestManager* pMgr, DWORD dwArg1, DWORD dwArg2);
// sub_5800D0 / sub_580110 / sub_5800E0 / sub_5800F0 / sub_580120 / sub_580100 (manager in eax,
// the arguments of the caller passed on): slots 0 .. 5 of the event handler +0x3C.
int QuestManager_CheckEventSlot0(Quest::CQuestManager* pMgr, DWORD dwID, DWORD dwArg);
BOOL QuestManager_GetObjEventIDs(Quest::CQuestManager* pMgr, CGObjChar* pObj,
                                 std::vector<DWORD>* pvecID);
int QuestManager_CheckEventSlot2(Quest::CQuestManager* pMgr, DWORD dwID, CGObj* pObj);
int QuestManager_CheckEventSlot3(Quest::CQuestManager* pMgr, DWORD dwID, int nEvent,
                                 DWORD dwArg);
BOOL QuestManager_GetKind53EventIDs(Quest::CQuestManager* pMgr, std::vector<DWORD>* pvecID);
int QuestManager_Sub580100(Quest::CQuestManager* pMgr, DWORD dwQuestID);
// sub_580130 (quest ID in eax, manager pushed): slot 8 of the quest, 0 without one.
int QuestManager_Sub580130(DWORD dwArg1, Quest::CQuestManager* pMgr);
// sub_580150 (manager in eax; key, value pushed): adds the value to the key's DWORD (+0x20); a
// new key needs a positive value (else asserted). Returns the address of the value / of the
// insert result (a stack address in the original) / the assert's result.
int QuestManager_Sub580150(Quest::CQuestManager* pMgr, DWORD dwArg1, DWORD dwArg2);
// sub_5801E0 (manager in eax, key pushed): the key's DWORD, 0 without one.
int QuestManager_Sub5801E0(Quest::CQuestManager* pMgr, DWORD dwArg1);
// sub_580240 (manager in eax, flag in ebx, value pushed): flag 0 removes the value from the
// vector +0x2C, a set flag asserts a present value and appends it.
int QuestManager_Sub580240(Quest::CQuestManager* pMgr, DWORD dwArg2, DWORD dwArg1);
// sub_5802D0 (manager in ecx, value in edi): 0 when the value is in the vector, else 1.
int QuestManager_Sub5802D0(Quest::CQuestManager* pMgr, DWORD dwArg1);
// sub_580320 (manager in eax, ID pushed): the quest of the ID, NULL without one.
CQuestBase* QuestManager_FindQuest(Quest::CQuestManager* pMgr, DWORD dwQuestID);
// sub_580380 (__stdcall): the use of the item raises event 22 into the quests and the event
// objects (slot 3 of the handler first, slot 1 of the object); TRUE when one took it.
BOOL __stdcall QuestManager_RaiseUseItemEvent(Quest::CQuestManager* pMgr, CGObjPC* pPC,
                                              CGItem* pItem);
// sub_5804B0 (manager in eax, quest ID in ecx, player in edi, kind in ebx; object, event, all
// pushed): slot 2 of the quest / event object of the ID, or with nAll of every one. Returns
// what it leaves in eax (the log's or the last call's result, the event vector's end).
int QuestManager_OnQuestDataJob(Quest::CQuestManager* pMgr, DWORD dwQuestID, CGObjPC* pPC,
                                int nKind, CGObjPC* pPC2, int nFive, int nZero);
// sub_580630 (__stdcall manager, quest ID, player): event 17 to the global handlers (kind 0;
// result 3 stops), slot 3 of the quest, event 17 again (kind 2).
int __stdcall QuestManager_OnQuestAdded(Quest::CQuestManager* pMgr, DWORD dwQuestID,
                                        CGObjPC* pPC);
// sub_580900 (code name in ecx, manager pushed): the _RefQuest row of the code name, NULL
// without one.
const BYTE* QuestManager_FindQuestByCodeName(const char* pszCodeName, Quest::CQuestManager* pMgr);
// sub_580A00 (__stdcall): the event object of the ID; asserted and NULL without one.
CQuestBase* __stdcall QuestManager_FindEventObject(DWORD dwEventID);
// sub_580A70 (event ID in eax, player pushed): slot 3 of the event object, 0 without one.
int QuestManager_OnEventAdded(DWORD dwEventID, CGObjPC* pPC);
// sub_580A90 / sub_580AB0 (quest ID in eax, manager pushed): slot 10 / 11 of the quest, 0
// without one.
BYTE QuestManager_Sub580A90(DWORD dwQuestID, Quest::CQuestManager* pMgr);
BYTE QuestManager_Sub580AB0(DWORD dwArg1, Quest::CQuestManager* pMgr);
// sub_580AD0 (__stdcall; the server window's reset): the quest scripts are loaded again and
// every listed quest hears it (slots 13 / 14). Returns the last log's result.
int QuestManager_ResetScripts(Quest::CQuestManager* pMgr);
// loc_580620 (no function of its own in IDA): slot 0 of g_pQuestGameServer (UpdateTimers).
int QuestManager_Update();
