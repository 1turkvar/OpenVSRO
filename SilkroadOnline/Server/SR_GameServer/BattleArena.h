#pragma once

#include <winsock2.h>
#include <windows.h>
#include <hash_map>
#include <list>
#include <map>
#include <string>

#include "SR_GameServer/ZoeZoeRnd.h"

class CGObj;
class CGObjChar;
class CByteStream;
class CMsg;

// BattleArena.h: the battle arena of the game server: CBattleArenaInfo (one arena, vftable
// 0xB05898; CBattleArenaInfoFlag / CBattleArenaInfoOccupy / CBattleArenaInfoPoint derive from
// it) and
// CBattleArenaManager (0xD6A9FC, GetSingleton_CBattleArenaManager). Only the members of the
// ported chunks are defined; the other members and slots come with later chunks.

// ---------------------------------------------------------------------------------------------
// CBattleArenaInfo: layout from the constructor sub_661FC0 (__stdcall) and the destructor
// 0x6620C0 (scalar deleting 0x6620A0). The size is not known yet.

class CBattleArenaInfo
{
public:
    // sub_661FC0
    CBattleArenaInfo();
    // 0x6620C0
    virtual ~CBattleArenaInfo();                                            // 0

    // Slot 1 (empty here, 0x66B100): the arena is set up for a play (CBattleArenaInfoPoint
    // loads its rewards and spawns its monsters).
    virtual void Initialize();                                              // 1  0x66B100
    // Slot 2 (empty here, 0x66B100): a pending score board goes out (CBattleArenaInfoPoint).
    virtual void FlushScore();                                              // 2  0x66B100
    // Slot 3 (0x9A7320: al = 2): the winning team, 2 for a draw (the callers read al).
    virtual int GetWinner();                                                // 3  0x9A7320
    virtual int Update();                                                   // 4  0x662A20
    virtual int Slot05();                                                   // 5  0x662C40
    // Slots 6 .. 8 are empty here (0x9371F0, retn 8): two objects each.
    virtual void Slot06(CGObj* pObj1, CGObj* pObj2);                        // 6  0x9371F0
    // Slot 7: a player (pVictim) was killed by pKiller.
    virtual void OnPlayerKilled(CGObj* pVictim, CGObj* pKiller);            // 7  0x9371F0
    // Slot 8: a monster of the arena was killed by pKiller.
    virtual void OnMonsterKilled(CGObj* pMonster, CGObj* pKiller);          // 8  0x9371F0
    // Slot 9 is empty (0x934DA0, retn 0Ch): three arguments.
    virtual void Slot09(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3);          // 9  0x934DA0

    // sub_662150 (arena in eax, value in ecx; sub_668DE0 "Battle Arena Begin Play %d!!"): the
    // DWORD +0x58 is set (sub_668DE0 passes the arena of CBattleArenaManager::FindArena without
    // a NULL check and tests the returned pointer afterwards). Returns the arena.
    CBattleArenaInfo* Set58(DWORD dwValue);
    // sub_662290 (arena in eax, JID pushed; slots 4 of CBattleArenaInfo / 7 of ...Flag / 9 of
    // ...Occupy, GObjPC_CheckPartyInvitee ...): the team of the player, 0xFF without one. The
    // binary returns al; the upper bits of eax are the tree node or the container address.
    BYTE GetTeam(DWORD dwJID);
    // sub_662830 (index in al, arena in ecx; sub_669070): the rate of the index (x87), 1.0 for
    // an index of 3 or more.
    float GetRate(BYTE byIndex);
    // sub_662320 (__stdcall arena; slot 1 of ...Flag / ...Occupy / ...Point, sub_662380): the
    // DWORD +4 of the game world of the WORD +0x2C (CGameWorldMgr::FindWorld); 0 and a log line
    // without the world.
    DWORD GetGameWorldID();
    // sub_662840 (arena in ecx, victim in ebx, killer in edi; CBattleArenaInfoPoint slots 7 /
    // 8): the ticket roll (m_Rnd, chance m_byTicketDropRate, key 1111); a hit drops one
    // "ITEM_ETC_BATTLE_ARENA_TICKET" at the victim for the killer (ForceDropItem with the
    // killer's game ID). eax: the drop result, or the roll's 0.
    int DropTicket(CGObj* pVictim, CGObj* pKiller);
    // sub_662DD0 (arena in eax, player in ecx; sub_663910; Provided by chunk 30): the name the
    // arena shows for the player: slot 60 for the arena kind 3 (m_byKind), else slot 59.
    const char* GetMemberName(CGObj* pPC);
    // sub_662180 (JID in eax, team in cl, arena pushed; sub_6688F0): the JID's team into the
    // map +0x10 (nothing when the JID is there). The caller ignores eax.
    void AddTeamMember(DWORD dwJID, BYTE byTeam);
    // sub_6621B0 (arena in eax, JID pushed; sub_6687B0): the JID joins the list +04; a JID that
    // is there asserts. The caller ignores eax.
    void AddMember(DWORD dwJID);
    // sub_6622F0 (arena in eax, BYTE +0x32 in dl, kind in cl; sub_6685E0): returns the arena.
    CBattleArenaInfo* SetKind(BYTE byKind, BYTE by32);
    // sub_662300 (arena in eax, +0x2E in dx, +0x2C in cx; sub_6685E0): returns the arena.
    CBattleArenaInfo* SetWorld(WORD w2C, WORD w2E);
    // The DWORD +0x2C (world | layer << 16), the key of the manager's map.
    DWORD GetWorldLayer() const { return MAKELONG(m_w2C, m_w2E); }
    // sub_6627E0 (arena in esi, value in bl; sub_668A70): +0x30 (asserted above 6), then slot 1.
    // The caller ignores eax.
    void SetTeamAndInitialize(BYTE byValue);

public:
    std::list<DWORD>        m_listMember;       // +04 (sub_662230 finds a DWORD in it)
    std::map<DWORD, BYTE>   m_mapTeamByJID;     // +10 JID -> team
    std::map<DWORD, DWORD>  m_map1C;            // +1C sub_528BD0 / sub_528A70 (stand-in type)
    BYTE                    m_by28;             // +28
    WORD                    m_w2C;              // +2C 1
    WORD                    m_w2E;              // +2E 1
    BYTE                    m_by30;             // +30 (the team of the arena's NPC data)
    BYTE                    m_byKind;           // +31 (3: GetMemberName uses slot 60)
    BYTE                    m_by32;             // +32 sub_6622F0
    float                   m_afRate[3];        // +34 1.0 each (the win / lose / draw rewards)
    BYTE                    m_byTicketDropRate; // +40 1 (BATTLE_ARENA_TICKET_DROP_RATE)
    CZoeZoeRnd              m_Rnd;              // +44 the ticket roll (key 1111, DropTicket)
    DWORD                   m_dw54;             // +54
    DWORD                   m_dw58;             // +58
    DWORD                   m_dw5C;             // +5C
};

C_ASSERT(FIELD_OFFSET(CBattleArenaInfo, m_mapTeamByJID) == 0x10);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfo, m_byKind) == 0x31);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfo, m_afRate) == 0x34);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfo, m_Rnd) == 0x44);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfo, m_dw58) == 0x58);
C_ASSERT(sizeof(CBattleArenaInfo) == 0x60);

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
// CBattleArenaInfoPoint (vftable 0xB058F0, 0xC0 bytes; ctor 0x663380, dtor 0x663490, deleting
// destructor 0x663420): the point arena. Killed players give 6 points, killed monsters the
// points of their NPC data; the team scores and the top five go to every member (0x34D2, kind
// 0x41), at most every 3 seconds. A killed monster respawns after its delay (Update). Slots 5,
// 6 and 9 are CBattleArenaInfo's.

class CBattleArenaInfoPoint : public CBattleArenaInfo
{
public:
    // A killed monster waiting for its respawn (the list +0x80).
    struct RESPAWN
    {
        const SBattleArenaNPCData*  pData;          // +00
        DWORD                       dwRespawnTick;  // +04 GetTickCount() of the respawn
    };

    // A player of the top five (+0x8C), points first.
    struct TOP_ENTRY
    {
        DWORD   dwPoints;   // +00
        DWORD   dwJID;      // +04
    };

    // 0x663380 (__stdcall)
    CBattleArenaInfoPoint();
    // 0x663490 (deleting destructor CBattleArenaInfoPoint::vf00 0x663420)
    virtual ~CBattleArenaInfoPoint();                                       // 0

    // CBattleArenaInfoPoint::vf01 (0x663530; pending: sub_669F70 of chunk 12, SpawnMonsters):
    // the scores are reset; for an arena world the reward rates and the ticket drop rate come
    // from the reference data and the NPC data of the team spawns.
    virtual void Initialize();                                              // 1
    // CBattleArenaInfoPoint::vf02 (0x663B60): a pending score board goes out now.
    virtual void FlushScore();                                              // 2
    // CBattleArenaInfoPoint::vf03 (0x663B90): team 0 with more points: al 0; team 1 with more:
    // al 1; a draw: al 2. The upper bits of eax are those of team 0's score (+1 for team 1).
    virtual int GetWinner();                                                // 3
    // CBattleArenaInfoPoint::vf04 (0x663BB0; pending: sub_669F70, SpawnMonsters): the base
    // update, the pending score board after 3 seconds and the due respawns.
    virtual int Update();                                                   // 4
    // CBattleArenaInfoPoint::vf07 (0x663DC0): a player killed by a player: 6 points, then the
    // ticket roll.
    virtual void OnPlayerKilled(CGObj* pVictim, CGObj* pKiller);            // 7
    // CBattleArenaInfoPoint::vf08 (0x663CA0): a monster of the arena killed by a player: it
    // waits for its respawn, its points go to the killer, then the ticket roll.
    virtual void OnMonsterKilled(CGObj* pMonster, CGObj* pKiller);          // 8

    // sub_6636D0 (count in ecx, NPC data in esi, arena pushed; pending: sub_669A00 of chunk
    // 30, BATTLE_ARENA_EVENT_HANDLERS::OnDead_Monster of chunk 59): nCount monsters of the NPC
    // data spawn and get the dead handler; each goes into m_mapMonster. Always 1.
    int SpawnMonsters(int nCount, const SBattleArenaNPCData* pData);
    // sub_663910 (__thiscall): the score board (0x34D2 {0xFF, 0x41, the two scores, the top
    // count, per entry the team, the name and the points}) to every member online.
    void SendScoreBoard();
    // sub_663E00 (killer in eax, arena and points pushed): the points go to the killer's
    // player and team (0x34D2 {0xFF, 0x40, points} to him) and into the top five; the score
    // board goes out unless one went out in the last 3 seconds (then it is marked pending).
    void AddPoints(CGObj* pKiller, DWORD dwPoints);
    // sub_663F90 (arena in ecx, JID in ebx, points in edi): the player's new total moves up in
    // the top five (a new player enters while there are fewer than five, or replaces the last
    // one with fewer points). eax: the index the walk stopped at (-1 .. 3).
    int UpdateTopFive(DWORD dwJID, DWORD dwPoints);

public:
    DWORD                                               m_adwScore[2];      // +60 per team
    std::map<DWORD, DWORD>                              m_mapPoints;        // +68 JID -> points
    std::map<CGObj*, const SBattleArenaNPCData*>        m_mapMonster;       // +74 the spawned
    std::list<RESPAWN>                                  m_listRespawn;      // +80
    TOP_ENTRY                                           m_aTop[5];          // +8C
    BYTE                                                m_byTopCount;       // +B4
    DWORD                                               m_dwLastScoreTick;  // +B8
    BYTE                                                m_bScorePending;    // +BC
};

C_ASSERT(FIELD_OFFSET(CBattleArenaInfoPoint, m_adwScore) == 0x60);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfoPoint, m_mapPoints) == 0x68);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfoPoint, m_mapMonster) == 0x74);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfoPoint, m_listRespawn) == 0x80);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfoPoint, m_aTop) == 0x8C);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfoPoint, m_byTopCount) == 0xB4);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfoPoint, m_dwLastScoreTick) == 0xB8);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfoPoint, m_bScorePending) == 0xBC);
C_ASSERT(sizeof(CBattleArenaInfoPoint) == 0xC0);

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

// ---------------------------------------------------------------------------------------------
// CBattleArenaInfoFlag (vftable 0xB0591C, 10 slots, 0x94 bytes: operator new in sub_6685E0;
// ctor 0x664030 __stdcall, deleting destructor vf00 0x6640E0): the flag arena. Slots 8 / 9 are
// CBattleArenaInfo's. Chunks 70 / 107.

class CBattleArenaInfoFlag : public CBattleArenaInfo
{
public:
    CBattleArenaInfoFlag();                                                 // 0x664030
    virtual ~CBattleArenaInfoFlag();                                        // 0 (0x6640E0)
    virtual void Initialize();                                              // 1 (0x6641E0)
    virtual void FlushScore();                                              // 2 (0x665AB0)
    virtual int GetWinner();                                                // 3 (0x665B80)
    virtual int Update();                                                   // 4 (0x664FB0)
    virtual int Slot05();                                                   // 5 (0x6658B0)
    virtual void Slot06(CGObj* pObj1, CGObj* pObj2);                        // 6 (0x6644C0)
    virtual void OnPlayerKilled(CGObj* pVictim, CGObj* pKiller);            // 7 (0x665BD0)

public:
    DWORD                   m_dw60;         // +60 not initialised
    std::map<DWORD, DWORD>  m_map64;        // +64 sub_666100 (stand-in type)
    std::map<DWORD, DWORD>  m_map70;        // +70 sub_528BD0 (stand-in type)
    std::list<DWORD>        m_list7C;       // +7C (element type open)
    DWORD                   m_dw88;         // +88
    BYTE                    m_by8C;         // +8C
    WORD                    m_w8E;          // +8E
    WORD                    m_w90;          // +90
};

C_ASSERT(FIELD_OFFSET(CBattleArenaInfoFlag, m_map64) == 0x64);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfoFlag, m_list7C) == 0x7C);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfoFlag, m_dw88) == 0x88);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfoFlag, m_w90) == 0x90);
C_ASSERT(sizeof(CBattleArenaInfoFlag) == 0x94);

// ---------------------------------------------------------------------------------------------
// CBattleArenaManager: only the members chunk 4 reaches are laid out; +00 .. +17 and the part
// after the map +4C follow the constructor of a later chunk.

class CBattleArenaManager
{
public:
    // sub_6675C0 (manager in edi, world / layer DWORD pushed; GObjPC_CheckPartyInvitee, the
    // game world ...): the arena of the world, NULL without one.
    CBattleArenaInfo* FindArena(DWORD dwWorld);
    // sub_669C80 (owner in eax, caster in ecx, manager pushed; the attack / buff checks): the two
    // are enemies in an arena: both at the same world / layer with an arena, one of them a
    // monster (not both), or the JIDs (a COS takes its owner's) in different teams. 1, else 0.
    BOOL AreEnemies(CGObjChar* pOwner, CGObjChar* pCaster);
    // sub_669F00 (player in eax; manager, stream pushed; CGObjPC::WriteStateToStream): the team
    // BYTE of the player in the arena of his world / layer. 0 without player or arena, else 1.
    BOOL WriteToStream(CGObjPC* pPC, CByteStream* pStream);
    // sub_6676A0 (row in al, manager in ecx, column pushed; the OnDead handlers, sub_669980):
    // the BYTE of the table +0x18 (3 columns a row), zero-extended.
    DWORD GetTableValue(BYTE byRow, BYTE byColumn);
    // sub_669440 (manager in eax, JID pushed; sub_669350): TRUE when the JID is registered.
    BOOL IsRegistered(DWORD dwJID);
    // sub_6697F0 (manager in eax, JID pushed; sub_669350): a registered JID goes to the shard
    // manager (0x74D0 {2, JID, byte 2 of the value, byte 0 of the value}); 1, else 0.
    int SendRegistration(DWORD dwJID);
    // sub_669DD0 (player in eax, NPC in edi, manager pushed; CGObjChar::
    // WriteAvailableInteractions): for "NPC_BATTLE_ARENA_MANAGER" (code name substring) and a
    // player while the shard has the battle arena: 0x8000 for a JID that is not registered,
    // else the WORDs +0x10E | +0x10C. 0 otherwise (ax; the 0x8000 / 0 paths keep the upper
    // half of eax).
    WORD GetNPCFlags(CGObjChar* pPC, CGObjChar* pNPC);
    // sub_667620 (row in al, column in dl, manager in ecx; sub_6685E0): the BYTE of the
    // table +00 and the DWORD of the table +0x68 (3 columns a row) are reset (0 / -1). The
    // caller ignores eax (the index).
    void ResetSlot(BYTE byRow, BYTE byColumn);

    // sub_668080 (__stdcall JID, kind; no manager; sub_667E60): 0 when the player of the JID
    // may join an arena of the kind, else 9 (offline, no player (slot 7), not alive (slot 62),
    // in a free battle team, state byte +6 2 / 4 / 6 / 7, guild byte +0x44, no region (asserted)
    // or a region whose reference byte +2 is 1, riding (+0x1D18), a cart, slot 145 (0x40000)
    // 1) or 13 (job state, slot 71: kind 3 wants 1 / 2 / 3, the others 4). The binary returns
    // al.
    static BYTE CanJoin(DWORD dwJID, BYTE byKind);
    // sub_667E60 (packet in edi; the shard manager's 0x74D1; the caller only asserts the
    // manager): 0xB4D1 {kind, BYTE} to the shard manager with per JID of the packet {JID,
    // CanJoin, slot 74} for an online player, else {JID, 3, 0}. eax: the low byte of the send's
    // result; the caller ignores it.
    void OnJoinCheckReq(CMsg* pMsg);
    // sub_6685E0 (__fastcall packet, manager; sub_667B40): {WORD +0x2E, WORD +0x2C, BYTE kind,
    // BYTE type}: an occupy (0), point (1) or flag (2) arena for the world / layer; the table
    // entries of the kind and type are reset and the arena goes into the map +0x24. Another
    // type asserts. eax: the insert's; the caller ignores it.
    void CreateArena(CMsg* pMsg);
    // sub_6687B0 (manager in edi, packet in esi; sub_667B40): {world, layer, JID}: the JID joins
    // the arena of the world / layer. eax: the member list's; the caller ignores it.
    void AddArenaMember(CMsg* pMsg);
    // sub_668A70 (packet in eax, manager in edi; sub_667B40): {world, layer, BYTE level}: logged,
    // then SetTeamAndInitialize of the arena (asserted without one).
    void SetArenaLevel(CMsg* pMsg);
    // sub_668E20 (__thiscall manager, kind; CGame_BattleArenaSchedule::vf09, sub_667760): the
    // table rows of the kind are closed (m_ab00 rows kind + 4 0, m_abTable 1), m_dw114 0; then
    // per arena slots 2 / 3 (the winner) and per team member online in the arena's world /
    // layer 0x34D2 {9, kind, result 1 won / 2 lost / 3 draw, the reward} with the log 239 / 4.
    // eax (the end node of the arena list) is ignored: sub_667760 passes it on to a dispatcher
    // that drops it.
    void FinishArenas(BYTE byKind);
    // sub_667B40 (packet in eax, manager pushed; the shard manager's 0xB4D0): {BYTE type, JID,
    // BYTE result}; type 1 (registered) / 2 (unregistered) with result 0 also {BYTE value, BYTE
    // value 2}: the JID goes into / out of m_mapRegistered (value 2 | value << 16; a JID already
    // there / missing asserts), the online player gets 0x34D2 {0xFF, 0, type, value} and the log
    // 239 / type; another result goes to the player as the notice of the result. Other types are
    // dropped. The caller ignores eax.
    void OnMsgB4D0(CMsg* pMsg);

public:
    BYTE                                        m_ab00[0x18];       // +00 (BYTE [row * 3 + col])
    BYTE                                        m_abTable[4][3];    // +18
    stdext::hash_map<DWORD, CBattleArenaInfo*>  m_hmArena;          // +24 world -> arena
    std::map<DWORD, DWORD>                      m_mapRegistered;    // +4C JID -> value
    BYTE                                        m_ab58[0x10];       // +58
    DWORD                                       m_adw68[12];        // +68 [row * 3 + col]
    BYTE                                        m_ab98[0x74];       // +98
    WORD                                        m_w10C;             // +10C
    WORD                                        m_w10E;             // +10E
    DWORD                                       m_dw110;            // +110 (sub_667760 sets 1)
    DWORD                                       m_dw114;            // +114 (FinishArenas: 0)
};
C_ASSERT(FIELD_OFFSET(CBattleArenaManager, m_w10C) == 0x10C);

C_ASSERT(FIELD_OFFSET(CBattleArenaManager, m_hmArena) == 0x24);
C_ASSERT(FIELD_OFFSET(CBattleArenaManager, m_mapRegistered) == 0x4C);
C_ASSERT(FIELD_OFFSET(CBattleArenaManager, m_adw68) == 0x68);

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
