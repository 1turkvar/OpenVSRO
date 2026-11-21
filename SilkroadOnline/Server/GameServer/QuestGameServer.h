#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "GameServer/GObj.h"                    // GOBJ_PLACE, IGObj

class CGObjChar;

// QuestGameServer.cpp: Quest::CGameServer, what the quest scripts call in the game server (the
// object 0xCE25C4, made by the dynamic initializer 0x57A9B0, which also sets
// g_pQuestGameServer): log, quest timers, monsters, objects and reference data by code name,
// the game time, string helpers, the item removal of the scripts and the quest manager. Its
// timers (sTimer, pooled) raise the quest data job of their quest when their interval passed.

namespace Quest
{

// Quest::sTimer (vftable 0xAFA75C, 1 slot, 0x14 bytes): one timer of a quest (AddTimer).
struct sTimer
{
    // Quest::sTimer::vf00 (0x57A980): back to the pool (nothing reset); logged and asserted
    // when it is there already.
    virtual void Release();                                                 // 0

    void ResetForPool()
    {
    }

    BYTE    m_bInUse;               // +04
    DWORD   m_dwQuestID;            // +08 the quest whose data job the timer raises
    DWORD   m_dwInterval;           // +0C milliseconds
    DWORD   m_dwLastTick;           // +10

    // "sTimer" (initializer 0x57C370, AllocItemBlock 0x57C970 - IDA's Quest::sTimer::ctor).
    static CChunkAllocatorST<sTimer> s_Pool;
};

C_ASSERT(FIELD_OFFSET(sTimer, m_dwQuestID) == 0x08);
C_ASSERT(FIELD_OFFSET(sTimer, m_dwLastTick) == 0x10);
C_ASSERT(sizeof(sTimer) == 0x14);

// The pool getter (sub_57A950, in use = 1) and release (sub_57A960, the pointer in esi; *pp =
// NULL).
sTimer* Timer_New();
void Timer_Delete(sTimer** pp);

// Quest::CGameServer (vftable 0xAFA76C, 51 slots, 0x10 bytes). Slots 26 .. 37 and 39 .. 46
// belong to part 59 (0x57BC30 ..), which gives them their signatures and bodies.
class CGameServer
{
public:
    typedef std::list<sTimer*> TimerList;

    // Inlined in the dynamic initializer 0x57A9B0: the list, then g_pQuestGameServer = this.
    // The atexit 0x57AA30 only destroys the list (no virtual destructor).
    CGameServer();

    // 0 (0x57ADF0): every timer whose interval passed raises the quest data job of its quest
    // (kind 0, the arguments 0, 2, 0) and starts again. Returns the address of the list.
    virtual int UpdateTimers();                                             // 0
    // 1 (0x57AC80): the text formatted into 1 KB and logged with the flags.
    virtual int Log(DWORD dwFlags, const char* pszFormat, ...);             // 1
    // 2 (0x57AD10): a timer of the quest with the interval, starting now. Returns the node
    // before the new one (the old last node, or the head of an empty list).
    virtual int AddTimer(DWORD dwQuestID, DWORD dwInterval);                // 2
    // 3 (0x57AD80): every timer given back, the list emptied. Returns the list's head node.
    virtual int ClearTimers();                                              // 3
    // 4 (j__rand 0x57AD70): rand().
    virtual int Rand();                                                     // 4
    // 5 (0x57AAA0): a monster of the reference object at the place (see there).
    virtual int SpawnMonster(const DWORD* pdwWorldInstance, BYTE byKind, DWORD dwRefObjID,
                             DWORD dwTacticsID, GOBJ_PLACE place, DWORD dwAngle,
                             float fRadius, IGObj* pOwner, BYTE byFlags);   // 5
    // 6 (0x57AC70): Game_FindObjectByID.
    virtual CGObjChar* FindObject(DWORD dwID);                              // 6
    // 7 (0x57AE90): the first NPC (slot 9) of the code name (case-insensitive), NULL without.
    virtual CGObjChar* FindNPCByCodeName(const char* pszCodeName);          // 7
    // 8 (0x57AF40): every such NPC into the vector (emptied first); their count.
    virtual int FindNPCsByCodeName(const char* pszCodeName,
                                   std::vector<CGObjChar*>* pvecNPC);       // 8
    // 9 (0x57B060): the ID of the reference object of the code name, 0 without one.
    virtual DWORD GetRefObjIDByCodeName(const char* pszCodeName);           // 9
    // 10 (GetTickCount 0x57B140): GetTickCount().
    virtual DWORD GetTick();                                                // 10
    // 11 (0x57B150): CompareStringA of the strings minus 2 (0 when equal).
    virtual int CompareText(const char* psz1, const char* psz2);            // 11
    // 12 (0x57B1A0): the ID of the quest of the code name, 0 without one.
    virtual DWORD GetQuestIDByCodeName(const char* pszCodeName);            // 12
    // 13 (0x57B1D0): the NameString of the quest reference, "NULL" without one.
    virtual const char* GetQuestName(DWORD dwQuestID);                      // 13
    // 14 (0x57B210): the level of the quest of the code name (BYTE +0x24), 0 without one.
    virtual int GetQuestLevelByCodeName(const char* pszCodeName);           // 14
    // 15 (0x57B180): 0 when the second string is in the first, else -1.
    virtual int FindText(const char* pszText, const char* pszPart);         // 15
    // 16 (0x57BA70) / 17 (0x57BA90): the hour / the day of the game time.
    virtual int GetGameHour();                                              // 16
    virtual int GetGameDay();                                               // 17
    // 18 (0x57B240): slot 47 + nMode (0 .. 3) with the arguments; 0 for another mode.
    virtual int DelItems(IGObj* pObj, const DWORD* pdwItem, int nItemCount, int* pnCount,
                         int nMode, int* pnOut1, int* pnOut2, BOOL bCheckOnly);  // 18
    // 19 .. 25 (0x57BAB0 ..): the quest manager's functions of part 59.
    virtual int QuestMgrSub57FFE0(DWORD dwArg1, DWORD dwArg2);              // 19
    // 20 (0x57BAE0): TRUE when the places are at most the distance apart.
    virtual BOOL IsInRange(const GOBJ_PLACE* pPlace1, const GOBJ_PLACE* pPlace2,
                           DWORD dwDistance);                               // 20
    virtual int QuestMgrSub580130(DWORD dwArg1);                            // 21
    virtual int QuestMgrSub580150(DWORD dwArg1, DWORD dwArg2);              // 22
    virtual int QuestMgrSub5801E0(DWORD dwArg1);                            // 23
    virtual int QuestMgrSub580240(DWORD dwArg1, DWORD dwArg2);              // 24
    virtual int QuestMgrSub5802D0(DWORD dwArg1);                            // 25

    // Provided by GS59: slots 26 .. 37 (0x57BC30 ..).
    virtual int vf26();                                                     // 26
    virtual int vf27();                                                     // 27
    virtual int vf28();                                                     // 28
    virtual int vf29();                                                     // 29
    virtual int vf30();                                                     // 30
    virtual int vf31();                                                     // 31
    virtual int vf32();                                                     // 32
    virtual int vf33();                                                     // 33
    virtual int vf34();                                                     // 34
    virtual int vf35();                                                     // 35
    virtual int vf36();                                                     // 36
    virtual int vf37();                                                     // 37
    // 38 (0x57AA20): &g_fExpRatio.
    virtual float* GetExpRatio();                                           // 38
    // Provided by GS59: slots 39 .. 46.
    virtual int vf39();                                                     // 39
    virtual int vf40();                                                     // 40
    virtual int vf41();                                                     // 41
    virtual int vf42();                                                     // 42
    virtual int vf43();                                                     // 43
    virtual int vf44();                                                     // 44
    virtual int vf45();                                                     // 45
    virtual int vf46();                                                     // 46

    // 47 .. 50 (0x57B2B0 ..): the items of the IDs removed from the object (slots 137
    // InquireSameItem and 140 DelItem_EXT); a check pass first, the real pass unless
    // bCheckOnly. 1 on success, 0 when a removal fails. The modes:
    // 47 one item, the count from the stacks in turn (*pnOut1 = the count);
    virtual int DelItemsMode0(IGObj* pObj, const DWORD* pdwItem, int nItemCount, int* pnCount,
                              int nMode, int* pnOut1, int* pnOut2, BOOL bCheckOnly); // 47
    // 48 every stack of every item (*pnOut1 = what was removed);
    virtual int DelItemsMode1(IGObj* pObj, const DWORD* pdwItem, int nItemCount, int* pnCount,
                              int nMode, int* pnOut1, int* pnOut2, BOOL bCheckOnly); // 48
    // 49 the same, *pnOut2 = min(1, the smallest count), *pnOut1 = what lies above it;
    virtual int DelItemsMode2(IGObj* pObj, const DWORD* pdwItem, int nItemCount, int* pnCount,
                              int nMode, int* pnOut1, int* pnOut2, BOOL bCheckOnly); // 49
    // 50 the count from the items in turn, slot by slot.
    virtual int DelItemsMode3(IGObj* pObj, const DWORD* pdwItem, int nItemCount, int* pnCount,
                              int nMode, int* pnOut1, int* pnOut2, BOOL bCheckOnly); // 50

    TimerList   m_listTimer;        // +04
};

C_ASSERT(sizeof(std::list<sTimer*>) == 0x0C);
C_ASSERT(sizeof(CGameServer) == 0x10);

}   // namespace Quest

// 0xCE25C4 and the pointer the quest scripts use (0xC82578; QuestManager_Update calls slot 0).
extern Quest::CGameServer  g_QuestGameServer;
extern Quest::CGameServer* g_pQuestGameServer;
