#pragma once

#include <winsock2.h>
#include <windows.h>
#include <hash_map>
#include <list>
#include <map>
#include <string>

#include "SR_GameServer/ZoeZoeRnd.h"
#include "SR_GameServer/BattleArenaInfo.h"

class CGObj;

class CGObjChar;

class CByteStream;

class CMsg;

// ---------------------------------------------------------------------------------------------
// The NPC data of an arena (the 0x4C-byte records of the reference data map +0xAA4 under the
// code name of the arena's game world, GameReferenceData_FindAA4ByName). Only the fields the
// ported code reads are named.

struct SBattleArenaNPCData
{
    std::string m_strCodeName;      // +00 the monster's code name
    WORD        m_wRegion;          // +1C
    short       m_sX;               // +1E
    short       m_sY;               // +20
    short       m_sZ;               // +22
    DWORD       m_dwTeam;           // +24 compared with CBattleArenaInfo::m_by30
    DWORD       m_dwPoints;         // +28 the points of a kill
    DWORD       m_dwCount;          // +2C the monsters spawned at the start
    DWORD       m_dwRespawnSec;     // +30 the respawn delay of a killed monster
    BYTE        m_by34;             // +34
    DWORD       m_dwRadius;         // +38
    BYTE        m_ab3C[0x10];       // +3C
};

C_ASSERT(FIELD_OFFSET(SBattleArenaNPCData, m_dwPoints) == 0x28);

C_ASSERT(FIELD_OFFSET(SBattleArenaNPCData, m_dwRespawnSec) == 0x30);

C_ASSERT(sizeof(SBattleArenaNPCData) == 0x4C);

// ---------------------------------------------------------------------------------------------
// CBattleArenaInfoOccupy (vftable 0xB058C4, 10 slots, 0x98 bytes: operator new in sub_6685E0;
// ctor 0x662EC0 __stdcall, deleting destructor vf00 0x662F50): the occupy arena. Slots 2 / 3 /
// 5 .. 8 are CBattleArenaInfo's (slot 3 the folded "return 2" 0x9A7320). Chunks 70 / 107.

class CBattleArenaInfoOccupy : public CBattleArenaInfo
{
public:
    CBattleArenaInfoOccupy();                                               // 0x662EC0
    virtual ~CBattleArenaInfoOccupy();                                      // 0 (0x662F50)
    virtual void Initialize();                                              // 1 (0x663010)
    virtual int Update();                                                   // 4 (0x663180)
    virtual void Slot09(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3);          // 9 (0x6632A0)

public:
    std::list<DWORD>    m_alist60[2];       // +60 (element type open; eh vector ctor, 2 x 0xC)
    DWORD               m_dw78;             // +78 not initialised
    std::string         m_str7C;            // +7C
};

C_ASSERT(FIELD_OFFSET(CBattleArenaInfoOccupy, m_alist60) == 0x60);

C_ASSERT(FIELD_OFFSET(CBattleArenaInfoOccupy, m_str7C) == 0x7C);

C_ASSERT(sizeof(CBattleArenaInfoOccupy) == 0x98);

// CBattleArenaInfoFlag (the flag arena): BattleArenaInfoFlag.h.


// sub_669270 (player in esi, value pushed; the arena code): 0x34D2 {0xFF, value} to the player;
// nothing without one.
void BattleArena_SendNotify(CGObj* pPC, BYTE byValue);

// sub_6692D0 (player in edi, two values pushed; sub_667B40): 0x34D2 {0xFF, 0, value 1, value 2}
// to the player; nothing without one.
void BattleArena_SendNotify2(CGObj* pPC, BYTE byValue1, BYTE byValue2);

// sub_669070 (__fastcall player, arena; result 0 won / 1 lost / 2 draw, packet; sub_668E20):
// the reward of the player: the arena's rate of the result times GUST_Mob_Exp of the player's
// level (x87, truncated), the coins by result and arena kind (won 1 / 2, else 5 / 7: 1 and 5 for
// the kinds 0 and 1) into the packet, "ITEM_ETC_ARENA_COIN" (a full inventory, 0x1807: notice
// 0xF2, no coins logged), the reward through slot 92, the log 239 / 5 "<result> <coins>".
void BattleArena_GiveReward(CGObj* pPC, CBattleArenaInfo* pArena, BYTE byResult, CMsg* pMsg);

// sub_669F70 (world ID pushed, read as its low WORD; the arena infos' slots 1 / 4,
// CGameWorld_BattleArena::vf13, sub_662D00): the game world manager has the world in its map
// +0x48 (CGameWorldMgr::HasWorld48), 1 / 0.
BOOL BattleArena_HasGameWorld(DWORD dwWorldID);
