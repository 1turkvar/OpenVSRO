#pragma once

#include <winsock2.h>
#include <windows.h>

class IGObj;
struct sQuestMissionHead;

// MissionBase.h: CMissionBase (vftable 0xB3FBAC, 23 slots), the mission handler of a quest
// mission kind. One static handler object per kind exists; CBasicQuest::Slot17 / Slot19 put
// their addresses into CBasicQuest::m_vecMissionHandler, one per mission. The class and its
// kinds (CMissionKillMonster 0xB3EDA4, ...) come with chunk 68 / 73 / 91 / 105; declared here are
// the slots the CBasicQuest slots call.

class CMissionBase
{
public:
    // 0 (scalar deleting destructor 0x934DE0; CBasicQuest::Clear deletes the handlers).
    virtual ~CMissionBase();                                                // 0
    // 1 (vf01 0x934E10, Provided by chunk 68): the event of the mission happened (the mission,
    // then the handler's four arguments); TRUE when it counted.
    virtual int OnEvent(sQuestMissionHead* pMission, IGObj* pObj, int nEvent, int nKind,
                        IGObj* pOther);                                     // 1
    // 2 (vf02 0x934DB0, Provided by chunk 68).
    virtual int Slot02();                                                   // 2
    // 3 (nullsub_8 0x934DC0 in the base): the contents of the mission for the player (the
    // mission, the player, the argument, the code name or -1, 0; CBasicQuest::CheckComplete).
    virtual int UpdateContents(sQuestMissionHead* pMission, IGObj* pPlayer, int nArg,
                               DWORD dwCodeName, int nZero);                // 3
};

// The static mission handlers (Provided by chunk 68: the objects are of the derived classes
// named in the comments).
extern CMissionBase g_MissionKillMonster;               // 0xD6751C kind 2
extern CMissionBase g_MissionKillPlayer;                // 0xD67520 kind 12
extern CMissionBase g_MissionGatherItemFromMonster;     // 0xD67524 kind 1
extern CMissionBase g_MissionDeliverItem;               // 0xD67528 kind 3
extern CMissionBase g_MissionGatherItemFromNpc;         // 0xD6752C kind 4
extern CMissionBase g_MissionDifferentQuestClear;       // 0xD67530 kind 9
extern CMissionBase g_MissionChangeItem;                // 0xD67534 kind 10
extern CMissionBase g_MissionDialog;                    // 0xD67538 kind 6
extern CMissionBase g_MissionCatchMonster;              // 0xD6753C kind 8
extern CMissionBase g_MissionTimeCheck;                 // 0xD67540 kind 11
extern CMissionBase g_MissionTalismanCollection;        // 0xD67544 kind 13
