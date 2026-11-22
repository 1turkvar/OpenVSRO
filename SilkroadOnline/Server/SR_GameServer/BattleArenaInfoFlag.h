#pragma once
#include <winsock2.h>
#include <windows.h>
#include <hash_map>
#include <list>
#include <map>
#include <string>
#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/BattleArenaInfo.h"

class CGObjChar;

class CByteStream;

class CMsg;

// ---------------------------------------------------------------------------------------------
// CBattleArenaManager: only the members chunk 4 reaches are laid out; +00 .. +17 and the part
// after the map +4C follow the constructor of a later chunk.

class CBattleArenaManager
{
public:
    // sub_6675C0 (manager in edi, world / layer DWORD pushed; CGObjPC::CheckPartyInvitee, the
    // game world ...): the arena of the world, NULL without one.
    CBattleArenaInfo* FindArena(DWORD dwWorld);
    // sub_668DE0 (manager in eax, world in esi): "Battle Arena Begin Play %d!!", the arena of the
    // world gets m_dw114 (Set58, see BUG(GS-2313)) and SendBeginPlay. eax: a leftover (ignored).
    void BeginPlay(DWORD dwWorld);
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

// ---------------------------------------------------------------------------------------------
// The binding option operators of a player (CGObjChar::m_apBindingOptionOP 1 .. 3, created by
// CGObjChar::CreateBindingOptionOP): 1 CAlchemyMagicOptionOP, 2 CSetMagicOptionOP, 3
// CSocketOptionOP. CGItemEquip::ApplyItemAbility calls slots 3, 6 and 7 with the owner and the
// item; CGObjPC::Initialize calls slot 0 after the inventory is loaded.

class CGItem;

class CGObjPC;

class IBindingOptionOP
{
public:
    // 0: the equipped items of the owner are bound (CAlchemyMagicOptionOP: nothing).
    virtual void Init(CGObjPC* pOwner) = 0;                                 // 0
    // 1: back to the empty state (CAlchemyMagicOptionOP: nothing).
    virtual void Reset() = 0;                                               // 1
    // 2 (sub_66C050, shared; chunk 62): slot 9.
    virtual void Release();                                                 // 2
    // 3: the options of the bound items go onto the owner; 1, an error code otherwise.
    virtual WORD Apply(CGObjPC* pOwner, CGItem* pItem) = 0;                 // 3
    virtual BYTE AddBindingOption(DWORD dwArg1, DWORD dwArg2) = 0;          // 4
    virtual BYTE RemoveBindingOption(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3) = 0; // 5
    // 6 / 7: an item is put on / taken off.
    virtual void PutOnTheBindingItem(CGObjPC* pOwner, CGItem* pItem) = 0;   // 6
    virtual void PutoutTheBindingItem(CGObjPC* pOwner, CGItem* pItem) = 0;  // 7
    virtual ~IBindingOptionOP() {}                                          // 8
    // 9: back to the pool of the class.
    virtual void Delete() = 0;                                              // 9

public:
    BYTE    m_bInUse;   // +04 set by the allocation (BindingOptionOP_New*), not by the ctor
};

// CSetOptionStatus (vftable 0xB05DC0, 0x10 bytes; its only slot is the scalar deleting
// destructor): the state of one item set of the player.
class CSetOptionStatus
{
public:
    CSetOptionStatus()
        : m_byCount(1), m_bDirty(1), m_dwMagicOptGroup(0)
    {
    }
    virtual ~CSetOptionStatus() {}                                          // 0

    BYTE    m_byCount;          // +04 the equipped items of the set
    DWORD   m_bDirty;           // +08 the count changed since the last Apply
    DWORD   m_dwMagicOptGroup;  // +0C the magic option group applied for the count
};

C_ASSERT(sizeof(CSetOptionStatus) == 0x10);

// CSetMagicOptionOP (vftable 0xB05DC8, 0x14 bytes; ctor sub_66BF20, dtor sub_66BFD0; pool
// 0xD16050 "CSetMagicOptionOP"): the set item bonuses. Every equipped set item counts for its
// SetID; Apply gives the owner the magic options of the _RefSetItemGroup group that the count
// selects.
class CSetMagicOptionOP : public IBindingOptionOP
{
public:
    typedef std::map<DWORD, CSetOptionStatus> SetStatusMap;

    // CSetMagicOptionOP::vf00 (0x66C3F0)
    virtual void Init(CGObjPC* pOwner);                                     // 0
    // CSetMagicOptionOP::vf01 (0x66C020): the map is emptied.
    virtual void Reset();                                                   // 1
    // CSetMagicOptionOP::vf03 (0x66C060)
    virtual WORD Apply(CGObjPC* pOwner, CGItem* pItem);                     // 3
    // CSetMagicOptionOP::vf04 / vf05 (0x66C460 / 0x66C480): logged and asserted, 0.
    virtual BYTE AddBindingOption(DWORD dwArg1, DWORD dwArg2);              // 4
    virtual BYTE RemoveBindingOption(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 5
    // CSetMagicOptionOP::vf06 / vf07 (0x66C4A0 / 0x66C620)
    virtual void PutOnTheBindingItem(CGObjPC* pOwner, CGItem* pItem);       // 6
    virtual void PutoutTheBindingItem(CGObjPC* pOwner, CGItem* pItem);      // 7
    // CSetMagicOptionOP::vf09 (0x66BEE0)
    virtual void Delete();                                                  // 9

    // sub_66C3D0 (count in cl): the mask bit of the set count: 0 below 2 items, else
    // 1 << (count - 2).
    static DWORD GetSetMaskBit(BYTE byCount);                               // 0x66C3D0
    // sub_66C360 (SetID in edi, count in cl, result pushed): the magic option group of the
    // count into *pdwGroup (untouched when the count gives no mask bit). 1, 2 for a SetID
    // that is not in _RefSetItemGroup (logged and asserted).
    static WORD GetSetMagicOptGroup(DWORD dwSetID, BYTE byCount, DWORD* pdwGroup); // 0x66C360
    // sub_66C6F0 (SetID in esi, owner in edi): the options of the set leave the owner (the
    // set items' option level 0, the parameter keeper entries and the resistances of the
    // SetID).
    static void RemoveSetOptions(CGObjPC* pOwner, DWORD dwSetID);           // 0x66C6F0

public:
    SetStatusMap    m_mapStatus;    // +08 by SetID

    static CChunkAllocatorST<CSetMagicOptionOP> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CSetMagicOptionOP, m_mapStatus) == 0x08);

C_ASSERT(sizeof(CSetMagicOptionOP) == 0x14);
