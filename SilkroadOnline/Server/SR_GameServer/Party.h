#pragma once

#include <winsock2.h>
#include <windows.h>

#include <hash_map>
#include <list>
#include <map>
#include <vector>

#include "BSNet/Msg.h"
#include "SR_GameServer/GObjChar.h"            // GOBJ_PARTY_SHARE
#include "SR_GameServer/Transaction.h"         // sPartyMember
#include <string>

struct sPartyMember
{
    sPartyMember();
    ~sPartyMember();

    // sub_5BB0B0 (member in eax, packet in esi; sub_5BB0A0 only forwards to it): m_Info.Read.
    BYTE ReadInfo(CMsg* pMsg);
    // sub_5BAE20 (member in eax, party in esi; sub_5BC210): +00 = the party, and the player of
    // the member's ID (when online) gets it (CGObjPC::SetParty). The caller ignores eax.
    void SetParty(CParty* pParty);
    // sub_5BB0C0 (member in edi, player in esi; flags pushed; sub_5BC730, Party.cpp): the parts
    // of the info the flags ask for, from the player (8 level, 2 HP / MP tenths, 1 region /
    // position / world, 0x10 guild name, 0x20 top masteries, 0x40 name / RefObjID). Returns the
    // write mask of the parts (HP / MP only when a tenth changed).
    BYTE UpdateInfo(CGObjPC* pPC, BYTE byFlags);

    DWORD               m_dw00;     // +00 the party (CParty*)
    sPartyMemberInfo    m_Info;     // +04
};

class CGObjPC;

// Party.h: the game server's party (CParty, RTTI CParty, vftable 0xAFE5FC, 0x40 bytes, pooled
// through CQue<CParty>) and the party manager (CPartyManager 0xD6A990, vftable 0xAFE604, the
// object 0xCE2ECC built by the static constructor sub_5BDE00).
//
// The members of later chunks keep their placeholders (Party_* / PartyManager_* with void* /
// BYTE* parties in GObjPC_Party.h, GObjPC_Calls.h, GObjPC_Social.h, GObjCOS_Pet.h, ...).

typedef std::list<sPartyMember*> PartyMemberList;

// The party info CGObjPC::GetPartyInfo (slot 76) fills (packed: the vector sits at +0x11).
#pragma pack(push, 1)
struct PARTY_INFO
{
    DWORD               dwMaxLevel;         // +00
    DWORD               dwAvgLevel;         // +04
    DWORD               nMemberCount;       // +08
    BYTE                byType;             // +0C
    DWORD               dwMasterJID;        // +0D
    std::vector<DWORD>  vecMemberID;        // +11
};
#pragma pack(pop)

typedef std::map<DWORD, GOBJ_PARTY_SHARE> PartyShareMap;     // event ID -> share

// The party. Layout from sub_5BAA60 (the constructor inlined in the pool's sub_5C1DD0) and
// CParty::dtor (0x5BAB00).
class CParty
{
public:
    // CParty::vf00 (0x5BB300, chunk 92): back to the pool ("why do you about to delete already
    // deleted !!! [CParty]" when it is not taken).
    virtual void Release();                                                 // 0

    // sub_5BB650 (party in esi; sub_5BDF90): the player of the master's JID (asserted).
    CGObjPC* GetMasterPC();
    // sub_5BB6D0 (party in eax; two values pushed; sub_5BB670, sub_5BC210, sub_5BC390): slot 419
    // of the player of every member that is online (with both values); NULL entries leave the
    // list. eax (the list, a leftover) is ignored by every caller.
    void CallMembersSlot419(DWORD dwArg1, DWORD dwArg2);
    // sub_5BC340 (__stdcall party; sub_5BC210, sub_5BC390, sub_5BDBD0): the highest member level
    // and the average level (the list is never empty here: a division by the size). Returns the
    // average.
    DWORD CountMembers();
    // sub_5BC650 (party in eax, packet pushed): the mask 0xFF, ID, master JID, type, the member
    // count (asserted against 8 members with type bit 0, else 4) and every member's info with
    // mask 0xFF. The caller ignores eax.
    void WriteToMsg(CMsg* pMsg);
    // sub_5BB930 (player in esi, party pushed; sub_5BC210, sub_5BF150): 0x3065 with WriteToMsg
    // to the player (nothing for NULL).
    void SendInfoTo(CGObjPC* pPC);
    // sub_5BBAE0 (__stdcall party, player; sub_5BC210, sub_5BF150): for a party with type bits 0
    // and 1, every event ID of the player's +0x21F0 gets a share (slot 423 of the player gives
    // its kind) holding the player's JID, or the JID is added to the existing share. FALSE for no
    // player or another type, else TRUE (both callers ignore it).
    BOOL AddMemberShares(CGObjPC* pPC);
    // sub_5BDD70 (party in eax, info pushed; CGObjPC::GetPartyInfo): the levels, the member
    // count, the type, the master JID, and every member's ID appended to the vector. eax: a
    // leftover; the caller ignores it.
    void GetInfo(PARTY_INFO* pInfo);

    // sub_5BB970 (party in eax; event ID, next, value pushed; CGObjPC::vf424): the share of the
    // event gets the next member and the value. FALSE when the party has no share of the event.
    BOOL SetShareNext(DWORD dwEventID, BYTE byNext, DWORD dw02);
    // sub_5BB9E0 (party in eax; share, event ID pushed; CGObjPC::vf425): copies the share of the
    // event (the JIDs one by one). FALSE without a share; a share without JIDs is asserted.
    BOOL FillShare(GOBJ_PARTY_SHARE* pShare, DWORD dwEventID);
    // sub_5BC7F0 (__stdcall party, player, amount, place of the player; CGObjPC::AddGold): a party
    // that shares the items (type bit 1, else an assert and FALSE) splits a positive amount over
    // the player and every member in the player's world within 1000 of the place (reason 23);
    // the player also gets the rest. FALSE when no member takes part, else TRUE.
    BOOL ShareGold(CGObjPC* pPC, DWORD dwAmount, GOBJ_PLACE place);
    // sub_5BCA60 (party in edx, killer in ecx; NPC, damage, count pushed; CGObjNPC::vf399,
    // CGObjCOS_GoldPet::vf399): the experience of the kill for the living members within 1000
    // of the killer (of the NPC without one), with the bonus of the member countries and the
    // level rate of a party support monster. *pwCount: the members that took part.
    BOOL ShareKillExp(CGObjChar* pKiller, CGObjChar* pNPC, DWORD dwDamage, WORD* pwCount);
    // sub_5BCF30 (party in eax; target, count pushed; sub_593800): a party that shares the
    // experience (type bit 0, else an assert) gives every living member in the target's world
    // the Hwan points (GObjPC_4E4D00 with the target's game ID). eax: a leftover; the only
    // caller ignores it.
    void GiveHwanPoints(CGObjChar* pTarget, DWORD dwCount);
    // sub_5BCFF0 (party in eax; job, player, vector pushed; sub_5BD180, sub_5BD510): the living
    // members in the player's world within 1000 of the player whose job state (slot 71) is
    // byJob, appended to the vector.
    void CollectJobMembersInRange(BYTE byJob, CGObjPC* pPC, std::vector<CGObjPC*>* pvecMember);
    // sub_5BD180 (profit in ecx, player in edx; party, amount pushed; sub_6194E0): the gold of a
    // trade sale. A trader (job 1) gets the amount plus the hunters' rate of the trader profit
    // (minus the old profit, which becomes the new one), the hunters (job 3) in range their
    // part; a thief (job 2) shares the amount with the thieves in range. FALSE for other jobs.
    BOOL ShareTradeProfit(__int64* pnProfit, CGObjPC* pPC, __int64 nAmount);
    // sub_5BD510 (__thiscall on the player; party, value pushed; sub_6194E0): the job experience
    // of a trade sale (CFormulae::CalcValueByKind): a trader gets his own, the hunters in range
    // a rate of theirs; the thieves in range share the thief's. FALSE for other jobs.
    BOOL ShareTradeExp(CGObjPC* pPC, __int64 nValue);

public:
    BYTE                m_bInUse;           // +04 taken from the pool
    DWORD               m_dwID;             // +08
    DWORD               m_dwMasterJID;      // +0C
    BYTE                m_byType;           // +10 bit 0: 8 members (else 4), bit 1: shared
    PartyMemberList     m_listMember;       // +14
    std::list<void*>    m_list20;           // +20
    DWORD               m_dwMaxLevel;       // +2C CountMembers
    DWORD               m_dwAvgLevel;       // +30
    PartyShareMap       m_mapShare;         // +34
};

C_ASSERT(FIELD_OFFSET(CParty, m_dwID) == 0x08);

C_ASSERT(FIELD_OFFSET(CParty, m_byType) == 0x10);

C_ASSERT(FIELD_OFFSET(CParty, m_listMember) == 0x14);

C_ASSERT(FIELD_OFFSET(CParty, m_list20) == 0x20);

C_ASSERT(FIELD_OFFSET(CParty, m_dwMaxLevel) == 0x2C);

C_ASSERT(FIELD_OFFSET(CParty, m_mapShare) == 0x34);

C_ASSERT(sizeof(CParty) == 0x40);

typedef stdext::hash_map<DWORD, CParty*> PartyHashMap;      // party ID -> party

// The party manager (the hash map from sub_5C0390; the rest of the object is not known yet).
class CPartyManager
{
public:
    // CPartyManager::vf00 (0x5BDE80): the scalar deleting destructor of sub_5BDEF0.
    virtual ~CPartyManager();                                               // 0

    // sub_5BACD0 (manager in edi, party ID pushed; CWicket::vf10 and the party code): the party
    // of the ID, NULL when there is none.
    CParty* FindParty(DWORD dwPartyID);

    // The answers of the shard manager's party messages (sub_5BEB80):
    // sub_5BFAC0 (__stdcall packet; kind 17; no manager): JID, kind, result (WORD). When the
    // player is online: kind 2 or a result other than 1 clears byte 7 of its state block when it
    // is 1; then 0xB06D {kind, result} to the player. The packet is read to its end.
    static void OnMatchingJoinAnswer(CMsg* pMsg);
    // sub_5BFD80 (manager in edi, packet in esi; kind 18): party ID, JID, matching ID; for a known
    // party and an online player a matching ID other than 0 goes to the player's +0x1CD0.
    void OnMatchingIDChanged(CMsg* pMsg);

public:
    PartyHashMap        m_hashParty;        // +04
};

C_ASSERT(FIELD_OFFSET(CPartyManager, m_hashParty) == 0x04);

class CGObjPC;

// GameMsg3833.h: the teleports of the shard manager's 0x3833 message (GameMsg_5BA170,
// GameExtern.h, kinds 1 and 4). The player goes to the point (world region, region, position)
// through a teleport job of state 1 / 3 that owns a new AJ_TELEPORT_POINT (AJ_TARGET_POINT).

// sub_5BA520 (player in edx, position in ecx; world region pointer, region pushed; kind 4,
// answer 1 of the target): log 0xF4 (1, 0), the last teleport position, StopMove facing the move
// angle, the teleport with a timer of 5 s, then 0x7CE6 {6, the world region, the JID} to the
// shard manager. FALSE (asserted) when the point cannot be allocated, else TRUE.
BOOL GameMsg3833_TeleportAndReport(CGObjPC* pPC, const Vector3* pPos,
                                   const DWORD* pdwWorldRegion, WORD wRegionID);

// sub_5BA690 (player in edx, position in ecx; world region pointer, region pushed; kind 1):
// FALSE for a player blocked for 0x20000 (slot 145), in a teleport (slot 72), in state 2 of
// its state block (+0x30 -> +0x0C) or with a cart (slot 187); else log 0x51 (1, 0), the last
// teleport position, StopMove and the teleport with timer 0 (it becomes 0.1 s); TRUE. FALSE
// (asserted) when the point cannot be allocated.
BOOL GameMsg3833_Teleport(CGObjPC* pPC, const Vector3* pPos, const DWORD* pdwWorldRegion,
                          WORD wRegionID);

// sub_5BA490 (player in edi, world / layer key in esi; kind 4): 2 for an unknown world, 0x1C0B
// for a player in state 6 of its state block, 1 when the world's slot 20 lets the player into
// the layer, else the error code of its entry result (CGameWorldMgr::ToErrorCode) (ax).
WORD GameMsg3833_CheckEnterWorld(CGObjPC* pPC, const WORD* pwWorldLayer);

class CGObjPC;

// ---------------------------------------------------------------------------------------------
// Provided by GS62 / GS67 / GS68 / GS69 / GS70 / GS72 / GS73 / GS77 / GS18 (the managers that
// own the query types). The managers pass the job; the getters before the calls only assert.

// sub_59B8D0: CGCharSkillBlock::UseSkill (GCharSkillBlock.h; CGItemMonsterCapsule::vf307 passes
// the item serial and the item Data, CGItemExpendable::vf309 the item serial).

// A member of a game server party (0x68 bytes): sub_5BAD30 ctor (Party.cpp: the info, then
// +00 = 0), sub_5BAD90 dtor (the lock of the player is cleared), sub_46C6A0 the deleting
// destructor; sub_5BAE80 (member in eax, player in esi) fills the member info from the player.
class CParty;
