#pragma once
#include <winsock2.h>
#include <windows.h>
#include <hash_map>
#include <list>
#include <map>
#include <string>
#include "SR_GameServer/ZoeZoeRnd.h"

class CGObj;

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
    // sub_662D00 (__stdcall arena; CBattleArenaManager::BeginPlay): when the game world manager
    // has the arena's world (m_w2C), every member online gets 0x34D2 {8, m_dw58}.
    void SendBeginPlay();
    // sub_662290 (arena in eax, JID pushed; slots 4 of CBattleArenaInfo / 7 of ...Flag / 9 of
    // ...Occupy, CGObjPC::CheckPartyInvitee ...): the team of the player, 0xFF without one. The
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
    // sub_662DD0 (arena in eax, player in ecx; sub_663910, the flag arena; chunk 60): the name the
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
