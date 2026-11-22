#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>
#include <deque>
#include <hash_map>
#include <list>
#include <map>
#include <vector>
#include "EngineCommon/EngineMath.h"             // Vector3

// TriggeredActor.h: leaf functions of the triggered actors of a game world layer
// (CTriggeredActor and its CTriggerData / CTriggerDataPrototype, CTriggeredMsgSender,
// CTriggeredPortalSpawner, CTriggeredWaveSpawner). The classes come with later chunks. The
// trigger data has a std::map<std::string, std::string> at +4 (its parameters).

// CTriggeredActor (vftable 0xB04650, 7 slots; slots 4 and 5 pure). The full class comes with a
// later chunk; declared here are the fields of its leaf functions.
class CTriggeredActor
{
public:
    // Slot 0 (0x640B20) gives the vftable pointer +0; its signature and slots 1 .. 6 come with
    // the class.
    virtual void vf00();                                        // 0

    // sub_640D30 (actor in eax; sub_640A40): the DWORDs +0x40 .. +0x48, +0x94 and +0x98 are
    // cleared and the vector +0x4C is emptied. The caller ignores eax (the erase's result).
    void Reset();                                               // 0x640D30
    // sub_641160 (CTriggeredActor::dtor, sub_63F300): the first entry of the deque +0x70, taken
    // out of it; 0 when the deque is empty.
    DWORD PopQueued();                                          // 0x641160

public:
    BYTE                m_ab04[0x40 - 0x04];
    DWORD               m_dw40;             // +40
    DWORD               m_dw44;             // +44
    DWORD               m_dw48;             // +48
    std::vector<DWORD>  m_vec4C;            // +4C (the element type comes with the class)
    BYTE                m_ab5C[0x70 - 0x4C - sizeof(std::vector<DWORD>)];
    std::deque<DWORD>   m_queue;            // +70 the queued entries
    BYTE                m_ab84[0x94 - 0x70 - sizeof(std::deque<DWORD>)];
    DWORD               m_dw94;             // +94
    DWORD               m_dw98;             // +98
};

C_ASSERT(FIELD_OFFSET(CTriggeredActor, m_dw40) == 0x40);

C_ASSERT(FIELD_OFFSET(CTriggeredActor, m_vec4C) == 0x4C);

C_ASSERT(FIELD_OFFSET(CTriggeredActor, m_queue) == 0x70);

C_ASSERT(FIELD_OFFSET(CTriggeredActor, m_dw94) == 0x94);

// sub_641F40 (key in eax, trigger data in ecx; sub_641E90, sub_6421A0, sub_642D20): the value of
// the parameter strKey (map +4), NULL without one.
std::string* TriggerData_FindValue(const std::string& strKey, void* pData);

// FlagWorld.h: the flag world event of the game server (CFlagWorldManager 0xD6A9F4, its matches
// and the FLAG_WORLD_EVENT_HANDLERS). The shard manager (SR_ShardManager CFlagWorldMgr) collects
// the participants (0x74B0), asks for their levels (0x74B7) and opens one layer of the flag world
// per match (0x34B1 kind 6); the game server keeps a CFlagWorldMatch per world / layer.

class CByteStream;

class CGObj;

class CGObjChar;

class CGObjPC;

class CMsg;

struct RefSkill;

// ---------------------------------------------------------------------------------------------
// The per team data of a match (CFlagWorldMatch +0x44, 0x18 bytes; all 0 after the ctor).

struct FlagWorldTeamSpot
{
    DWORD   m_dw00;             // +00
    DWORD   m_dw04;             // +04
    WORD    m_w08;              // +08
    Vector3 m_vPos;             // +0C
};

C_ASSERT(sizeof(FlagWorldTeamSpot) == 0x18);

// The per team values of a match (CFlagWorldMatch +0x94, 0x10 bytes; {1, 1, 0, 0} after the
// ctor).
struct FlagWorldTeamState
{
    DWORD   m_dw00;             // +00 1
    DWORD   m_dw04;             // +04 1
    DWORD   m_dw08;             // +08
    DWORD   m_dw0C;             // +0C
};

C_ASSERT(sizeof(FlagWorldTeamState) == 0x10);

// ---------------------------------------------------------------------------------------------
// CFlagWorldMatch (0xC8 bytes, no vftable; operator new in sub_645520, ctor sub_644380, dtor
// sub_6444E0): one layer of the flag world; the key of the manager's map is its world / layer
// DWORD (+0x34).

class CFlagWorldMatch
{
public:
    typedef std::map<DWORD, BYTE> TeamByJIDMap;

    // sub_644380 (__stdcall this): every member 0 except the WORDs +0x34 / +0x36 (1) and the
    // DWORDs +0 / +4 of the team states (1); then two 0 entries go to the vector +0.
    CFlagWorldMatch();
    // sub_6444E0 (__stdcall this): the members in reverse order.
    ~CFlagWorldMatch();

    // sub_644580 (match in eax, team in ecx): the object of the team.
    CGObj* GetTeamObject(int nTeam) { return m_apTeamObj[nTeam]; }
    // sub_644800 (match in eax, JID pushed; the 0x34B1 kind 7): the JID goes to the member list;
    // asserted when it is there already.
    void AddMember(DWORD dwJID);
    // sub_644880 (match in eax, JID in ebx; the 0x34B1 kind 11): the JID leaves the member list.
    void RemoveMember(DWORD dwJID);
    // sub_6448E0 (JID in eax, team in cl, match pushed; the 0x34B1 kind 8): the team of the JID
    // (insert, an existing entry stays). eax: the insert's; the caller ignores it.
    void SetTeamOfJID(DWORD dwJID, BYTE byTeam);
    // sub_644910 (match in eax, JID pushed; sub_645B70, the flag world handlers): the team of
    // the JID, 0xFF without one. The binary returns al.
    BYTE GetTeamOfJID(DWORD dwJID);
    // sub_644970 (match in eax, JID in ecx; sub_647D40): the JID of the player that holds the
    // flag (+0x90). Returns the match.
    CFlagWorldMatch* SetHolderJID(DWORD dwJID);

    DWORD GetWorldLayer() const { return MAKELONG(m_wWorldID, m_wLayerID); }

public:
    std::vector<DWORD>      m_vecScore;     // +00 two entries (one per team)
    std::list<DWORD>        m_listMember;   // +10 JIDs
    TeamByJIDMap            m_mapTeam;      // +1C JID -> team
    std::map<DWORD, DWORD>  m_map28;        // +28 (element type open)
    WORD                    m_wWorldID;     // +34
    WORD                    m_wLayerID;     // +36
    CGObj*                  m_apTeamObj[3]; // +38 (type open: an object with a vftable)
    FlagWorldTeamSpot       m_aSpot[3];     // +44
    BYTE                    m_by8C;         // +8C set by the 0x34B1 kind 8 (at most 6)
    DWORD                   m_dwHolderJID;  // +90
    FlagWorldTeamState      m_aState[3];    // +94
    DWORD                   m_dwC4;         // +C4
};

C_ASSERT(FIELD_OFFSET(CFlagWorldMatch, m_listMember) == 0x10);

C_ASSERT(FIELD_OFFSET(CFlagWorldMatch, m_mapTeam) == 0x1C);

C_ASSERT(FIELD_OFFSET(CFlagWorldMatch, m_wWorldID) == 0x34);

C_ASSERT(FIELD_OFFSET(CFlagWorldMatch, m_aSpot) == 0x44);

C_ASSERT(FIELD_OFFSET(CFlagWorldMatch, m_dwHolderJID) == 0x90);

C_ASSERT(sizeof(CFlagWorldMatch) == 0xC8);

// ---------------------------------------------------------------------------------------------
// CFlagWorldManager (the static object 0xD15948, no vftable; ctor sub_644AF0 asserts that
// g_pFlagWorldManager was NULL and sets it, dtor sub_644C00 clears it).

class CFlagWorldManager
{
public:
    typedef stdext::hash_map<DWORD, CFlagWorldMatch*> MatchMap;     // world / layer -> match

    CFlagWorldManager();                                                    // 0x644AF0 (chunk 95)
    ~CFlagWorldManager();                                                   // 0x644C00 (chunk 95)

    // sub_64A6F0 (manager in eax; IDA's CTJ_PenaltyKeeper::GetField_0x0, a folded getter): 0
    // while no flag world runs.
    DWORD GetState() const { return m_dwState; }

    // sub_644CB0 (__stdcall this; Game.cpp while the shard's flag event is on): the structure
    // positions "STRUCTURE_POS_EVENT_GATE_BLUE" / "..._RED" go to the vector +0x40 and the skill
    // "SKILL_EVENT_FLAG_GET_01" to both +0x58 and +0x5C (the binary
    // looks the same name up twice; no second name exists). FALSE (logged) without a skill.
    BOOL Initialize();
    // sub_644FA0 (manager in ecx; chunk 110): the shard manager's 0x34B1.
    void OnMsg34B1(CMsg* pMsg);
    // sub_6454B0 (__stdcall this, JID, world / layer, team; the 0x34B1 kind 8): the player of the
    // JID moves to the start position of the team in the region +0x30 (CGObj slot 222, mode 2).
    // 2 without the player, else 1 when the move failed (0) and 0 when it worked.
    int MovePlayerToTeam(DWORD dwJID, DWORD* pdwWorldLayer, BYTE byTeam);
    // sub_645520 (packet in esi, manager pushed; the 0x34B1 kind 6): a match for the world /
    // layer of the packet into the map. eax: the insert's; the caller ignores it.
    void CreateMatch(CMsg* pMsg);
    // sub_645600 / sub_6456A0 (manager in edi, packet in esi; the 0x34B1 kinds 7 / 11): the JID
    // joins / leaves the match of the world / layer (the match lookup is the folded
    // CPartyManager::FindParty code). eax: the list's; the caller ignores it.
    void AddMatchMember(CMsg* pMsg);
    void RemoveMatchMember(CMsg* pMsg);
    // sub_645910 (packet in eax, manager in ecx; the shard manager's 0xB4B0): kind 1 / 2 with a
    // JID and a result; a result of 0 adds / removes the JID in the participant list, then
    // 0x34B1 {0xFF, result} to the player. eax: the send's; the caller ignores it.
    void OnParticipationResult(CMsg* pMsg);
    // sub_648270 (__stdcall JID; no manager): the player of the JID may take part: online, a
    // player (slot 7), alive (slot 62 1), its state byte +6 not 2 / 4 / 6 / 7, the job state
    // (slot 71) 4, not in a free battle team, the guild byte +0x44 0, a region whose reference
    // byte +2 is not 1 and slot 145 (0x40000) not 1.
    static BOOL CanParticipate(DWORD dwJID);
    // sub_648360 (packet in edi; the shard manager's 0x74B7; the caller only asserts the
    // manager): 0xB4B7 to the shard manager with per JID of the packet {JID, 1 / 0
    // (CanParticipate)}, or {JID, 2} for a player that is not online. eax: the low byte of the
    // send's result; the caller ignores it.
    void OnParticipantLevelsReq(CMsg* pMsg);
    // sub_645C40 (manager in eax, JID in edi; sub_645E80): the JID is in the participant list.
    BOOL IsParticipant(DWORD dwJID);
    // sub_645790 (NPC in ecx, player in edx, manager pushed; CGObjChar::WriteAvailableInteractions):
    // the flag of the event NPC "NPC_CH_EVENT_KISAENG1" (code name substring) for a player while
    // the shard's flag event (sShardInfo +0x98) runs: 1 when the player's JID is in the
    // participant list, else 2; 0 otherwise.
    BYTE GetKisaengFlag(CGObjChar* pNPC, CGObjChar* pPC);
    // sub_645E20 (manager in ecx unused, value pushed; sub_645E80): 0x74B0 to the shard manager
    // with BYTE 2 and the value (the packet is not checked for NULL). TRUE.
    BOOL SendShardResult74B0(DWORD dwValue);
    // sub_648220 (world / layer in eax, manager in edi; chunk 93): the map has the world / layer.
    BOOL HasWorld(const DWORD* pdwWorldLayer);
    // sub_646160 (owner in ebx, caster in esi, manager pushed): the two are enemies in a flag
    // world match: both at the same world / layer, the match of the caster's world / layer
    // exists and one of them is a monster, or both are players of different teams. 1, else 0.
    BOOL Sub646160(CGObjChar* pOwner, CGObjChar* pCaster);
    // sub_645B70 (stream in eax, player in ebx, manager pushed): the team BYTE of the player in
    // the match of his world / layer, 0xFF in world 1 or without a match; nothing for no player.
    // eax: the stream (the caller ignores it).
    void WriteToStream(CByteStream* pStream, CGObjPC* pPC);
    // DB_AddFlagEventParticipant (0x6480E0, player in esi; chunk 95; the caller only fetches the
    // manager): exec _AddFlagEventParticipant of the player.
    BOOL AddEventParticipant(CGObjPC* pPC);

public:
    DWORD                       m_dwState;          // +00
    MatchMap                    m_mapMatch;         // +04
    DWORD                       m_dw2C;             // +2C
    WORD                        m_wRegionID;        // +30 0x8009, the region of the flag world
    std::list<DWORD>            m_listParticipant;  // +34 JIDs
    std::vector<const BYTE*>    m_vecGatePos;       // +40 the gate structure positions (entries
                                                    //     of the reference map +0xD0)
    DWORD                       m_dw50;             // +50 -1
    DWORD                       m_dw54;             // +54
    const RefSkill*             m_pFlagSkill1;      // +58
    const RefSkill*             m_pFlagSkill2;      // +5C

public:
    // Former free functions (R4b2, CFlagWorldManager placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own. The static ones
    // take no CFlagWorldManager.
    // sub_645740 (out in eax, team in cl; FLAG_WORLD_EVENT_HANDLERS::OnUpdate_FlagChecker::vf01,
    // sub_6454B0): the start position of the team: team 0 (2104, 0, -8), team 1 (-183, 0, 5),
    // otherwise (0, 0, 0). Returns pfPos.
    static Vector3* GetTeamPosition(Vector3* pPos, BYTE byTeam); // 0x645740
};

C_ASSERT(FIELD_OFFSET(CFlagWorldManager, m_mapMatch) == 0x04);

C_ASSERT(FIELD_OFFSET(CFlagWorldManager, m_wRegionID) == 0x30);

C_ASSERT(FIELD_OFFSET(CFlagWorldManager, m_listParticipant) == 0x34);

C_ASSERT(FIELD_OFFSET(CFlagWorldManager, m_vecGatePos) == 0x40);

C_ASSERT(FIELD_OFFSET(CFlagWorldManager, m_pFlagSkill1) == 0x58);

