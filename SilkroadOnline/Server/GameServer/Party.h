#pragma once

#include <winsock2.h>
#include <windows.h>

#include <hash_map>
#include <list>
#include <map>
#include <vector>

#include "BSNet/Msg.h"
#include "GameServer/GObjChar.h"            // GOBJ_PARTY_SHARE
#include "GameServer/Transaction.h"         // sPartyMember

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
