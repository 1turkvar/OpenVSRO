#pragma once

#include <winsock2.h>
#include <windows.h>
#include <hash_map>
#include <list>
#include <map>

#include "GameServer/ZoeZoeRnd.h"

// BattleArena.h: the battle arena of the game server: CBattleArenaInfo (one arena, vftable
// 0xB05898; CBattleArenaInfoFlag / CBattleArenaInfoOccupy derive from it) and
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

    virtual void Slot01();                                                  // 1  0x66B100
    virtual void Slot02();                                                  // 2  0x66B100
    virtual int Slot03();                                                   // 3  0x9A7320
    virtual int Slot04();                                                   // 4  0x662A20
    virtual int Slot05();                                                   // 5  0x662C40
    virtual void Slot06();                                                  // 6  0x9371F0
    virtual void Slot07();                                                  // 7  0x9371F0
    virtual void Slot08();                                                  // 8  0x9371F0
    virtual void Slot09();                                                  // 9  0x934DA0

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
    // DWORD +4 of the game world of the WORD +0x2C (GameWorldMgr_FindWorld); 0 and a log line
    // without the world.
    DWORD GetGameWorldID();

public:
    std::list<DWORD>        m_listMember;       // +04 (sub_662230 finds a DWORD in it)
    std::map<DWORD, BYTE>   m_mapTeamByJID;     // +10 JID -> team
    std::map<DWORD, DWORD>  m_map1C;            // +1C sub_528BD0 / sub_528A70 (stand-in type)
    BYTE                    m_by28;             // +28
    WORD                    m_w2C;              // +2C 1
    WORD                    m_w2E;              // +2E 1
    BYTE                    m_by30;             // +30
    float                   m_afRate[3];        // +34 1.0 each
    BYTE                    m_by40;             // +40 1
    CZoeZoeRnd              m_Rnd;              // +44 the ticket roll (key 1111, sub_662840)
    DWORD                   m_dw54;             // +54
    DWORD                   m_dw58;             // +58
    DWORD                   m_dw5C;             // +5C
};

C_ASSERT(FIELD_OFFSET(CBattleArenaInfo, m_mapTeamByJID) == 0x10);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfo, m_afRate) == 0x34);
C_ASSERT(FIELD_OFFSET(CBattleArenaInfo, m_dw58) == 0x58);

// ---------------------------------------------------------------------------------------------
// CBattleArenaManager: only the members chunk 4 reaches are laid out; +00 .. +17 and the part
// after the map +4C follow the constructor of a later chunk.

class CBattleArenaManager
{
public:
    // sub_6675C0 (manager in edi, world / layer DWORD pushed; GObjPC_CheckPartyInvitee, the
    // game world ...): the arena of the world, NULL without one.
    CBattleArenaInfo* FindArena(DWORD dwWorld);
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

public:
    BYTE                                        m_ab00[0x18];       // +00
    BYTE                                        m_abTable[4][3];    // +18
    stdext::hash_map<DWORD, CBattleArenaInfo*>  m_hmArena;          // +24 world -> arena
    std::map<DWORD, DWORD>                      m_mapRegistered;    // +4C JID -> value
    BYTE                                        m_ab58[0xB4];       // +58
    WORD                                        m_w10C;             // +10C
    WORD                                        m_w10E;             // +10E
};
C_ASSERT(FIELD_OFFSET(CBattleArenaManager, m_w10C) == 0x10C);

C_ASSERT(FIELD_OFFSET(CBattleArenaManager, m_hmArena) == 0x24);
C_ASSERT(FIELD_OFFSET(CBattleArenaManager, m_mapRegistered) == 0x4C);
