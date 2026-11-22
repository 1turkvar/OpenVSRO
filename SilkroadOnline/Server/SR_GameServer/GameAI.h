#pragma once

#include <winsock2.h>
#include <windows.h>
#include <hash_map>
#include <map>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "BSNet/Msg.h"
#include "SR_GameServer/AIHive.h"
#include "SR_GameServer/AITactics.h"
#include "SR_GameServer/InstancePool.h"
#include "SR_GameServer/RefClassFactory.h"
#include "SR_GameServer/ScheduledCallbackerM.h"

class CGObj;
class CGameWorldLayer;
struct RefTacticsRow;

// GameAI.h: the AI system: CGameAI (0xD6A96C) with its tactics, AI messages, hives and tactics
// groups, the squads of AI::CSquadManager and the direction helpers. The members of AI::CSquad
// but AddTactics / ReleasePlace / ChangePlace are in AISquad.cpp.

namespace AI
{

class CSquadManager;

// ---------------------------------------------------------------------------------------------
// AI::CSquad (vftable 0xAF9B30): the monsters that attack one target, each on one of the 8
// places around it.

class CSquad
{
public:
    // sub_55DD60 (the element constructor of the squad pool): no target, no places counted;
    // the manager and the places are left as they are.
    CSquad();
    // sub_55DDD0 (AI::CSquad::vector_deleting_dtor 0x421BD0, identical code folded)
    virtual ~CSquad();                                                          // 0

    // sub_55DE20 (target ID in edi, squad in esi, manager pushed): FALSE when the target does
    // not exist; the squad is emptied.
    BYTE Init(DWORD dwTargetID, CSquadManager* pManager);
    // sub_55DF10 (squad in eax, tactics pushed): the place (0 .. 7) of the tactics around the
    // target (+A8 of the tactics), -1 when there is none.
    int TakePlace(CTactics* pTactics);
    // sub_55DE60 (squad in esi; the squad pointer of the caller, tactics pushed): the tactics
    // leaves the squad (an empty squad goes back to the manager and *ppSquad becomes NULL).
    BYTE Leave(CSquad** ppSquad, CTactics* pTactics);
    // sub_55DC30 (tactics in edi, squad pushed): the tactics leaves the members and its place;
    // FALSE when it was no member.
    BYTE RemoveMember(CTactics* pTactics);
    // sub_55DB40 (try counter in eax, slot in ecx, squad in ebx, tactics pushed): the next free
    // place nTry steps after or before the slot; -1 when both are taken (or the slot is -1).
    int FindFreePlace(int* pnTry, int nSlot, CTactics* pTactics);

    // sub_545660 (squad in eax, place in ecx, tactics pushed): the place is freed when the
    // tactics holds it; returns the squad.
    CSquad* ReleasePlace(DWORD dwPlace, CTactics* pTactics);
    // sub_545620 (squad in eax, tactics in edx): the tactics gives up its place (if it holds
    // it) and takes a new one; -1 without a place while the squad has 8 members, else 0.
    int ChangePlace(CTactics* pTactics);

    // sub_53D8A0 (tactics in edi; squad, bForce pushed): the tactics joins (not beyond the
    // owner's squad size unless bForced, not twice) when it gets a place; FALSE otherwise.
    BYTE AddTactics(CTactics* pTactics, BYTE bForce);

public:
    DWORD                           m_dw04;                 // +04
    DWORD                           m_dwTargetID;           // +08
    int                             m_nPlaceCount;          // +0C
    CSquadManager*                  m_pManager;             // +10
    std::map<DWORD, CTactics*>      m_mapMember;            // +14 by tactics ID
    CTactics*                       m_apPlace[8];           // +20
};

C_ASSERT(FIELD_OFFSET(CSquad, m_mapMember) == 0x14);
C_ASSERT(FIELD_OFFSET(CSquad, m_apPlace) == 0x20);

// ---------------------------------------------------------------------------------------------
// AI::CSquadManager (vftable 0xAF967C, 0xCC bytes; CGameAI +3C, made by CGameAI::Initialize).

class CSquadManager
{
public:
    // sub_54A890 (__stdcall)
    CSquadManager();
    // sub_54A900 (deleting AI::CSquadManager::vf00 0x54AAA0): the squads are forgotten, then
    // the members go.
    virtual ~CSquadManager();                                                   // 0

    // sub_53D940 (manager in eax; target ID, tactics, bForce pushed): the tactics joins the
    // squad of the target, a new one when the target has none. The squad, NULL when it did not
    // join (asserts without a tactics, or without a target and a tactics).
    CSquad* JoinSquad(DWORD dwTargetID, CTactics* pTactics, BYTE bForce);
    // sub_54A990 (in eax): the 8 unit directions (X, 0, Z) of the squad places, 22 + 45 * n
    // degrees. Returns the X of the last one (left in eax).
    DWORD InitPlaceDirections();
    // sub_55DCC0 (squad pointer in eax, manager in edi; AISquad.cpp): the squad of the target of
    // *ppSquad goes back to the pool and out of the map; FALSE (asserted) when the map has
    // none.
    BYTE ReleaseSquad(CSquad** ppSquad);

public:
    std::map<DWORD, CSquad*>        m_mapSquad;             // +04 by target ID
    // +10 (sub_542950 / sub_5429A0) "AI::CSquad"
    CChunkAllocatorST<CSquad>       m_SquadAlloc;
    float                           m_avPlaceDir[8][3];     // +6C
};

C_ASSERT(FIELD_OFFSET(CSquadManager, m_SquadAlloc) == 0x10);
C_ASSERT(FIELD_OFFSET(CSquadManager, m_avPlaceDir) == 0x6C);
C_ASSERT(sizeof(CSquadManager) == 0xCC);

} // namespace AI

// ---------------------------------------------------------------------------------------------
// CGameAI (vftable 0xAF968C, 0x16C bytes; the object 0xCE1EC0, 0xD6A96C points to it): the
// tactics, their squads, the AI messages and the hives of every game world.

// The reference tactics of one monster kind (stdext::hash_map +140 of CGameAI, keyed by the
// row's dw04, a RefObjID; 0x20 bytes, sub_54BFA0). vecWithFlag holds the rows with dw8C set.
struct AI_TACTICS_GROUP
{
    std::vector<RefTacticsRow*>     vecWithFlag;            // +00
    std::vector<RefTacticsRow*>     vecWithoutFlag;         // +10
};

C_ASSERT(sizeof(AI_TACTICS_GROUP) == 0x20);

// The singleton registration of CGameAI: inlined first by its constructor (sub_54AC20 asserts
// that 0xD6A96C is free and points it at the object) and last by its destructor (NULL).
class CGameAISingleton
{
protected:
    CGameAISingleton();
    ~CGameAISingleton();
};

class CGameAI : public CGameAISingleton
{
public:
    typedef std::map<DWORD, AI::CAIHive*>                       HiveMap;
    typedef std::map<WORD, HiveMap*>                            WorldHiveMap;
    typedef stdext::hash_map<DWORD, AI_TACTICS_GROUP*>          TacticsGroupMap;

    // sub_54AC20 (the static constructor of the object 0xCE1EC0): the registration, the members,
    // no squad manager. Returns the object.
    CGameAI();
    // CGameAI::dtor (0x54AE40, deleting CGameAI::vf00 0x54AD30): Release, then the members;
    // 0xD6A96C becomes NULL last.
    virtual ~CGameAI();                                                         // 0

    // sub_54B1D0 (in esi; GameAI_Initialize): the AI tick, the tactics groups, the hives of the
    // game worlds, 10000 AI messages, the squad manager and its place directions, the tactics
    // blocks, the dungeon data and the custom states, the 30 s callback, the obstacle
    // directions and the start of every hive. FALSE on a failure.
    BOOL Initialize();
    // DB_Update_tactics (0x54B300, __stdcall; GameAI_Update): the AI pass. The hives of every
    // world instance, the reserved tactics deleted, every tactics updated, the callbacks
    // ticked. Returns the new AI tick.
    DWORD Update();
    // sub_54AF40 (__stdcall): the hives and their maps deleted, the AI messages, the tactics
    // and the squad manager given back, the tactics groups deleted; 1.
    int Release();

    // sub_53DA50 (in eax): the tactics is deleted after the pass (its ID goes to the delete
    // list); FALSE (asserted and logged) when CGameAI has no tactics of the ID.
    BYTE ReserveDeleteTactics(DWORD dwTacticsID);
    // sub_53DAD0 (vector in eax; the callers take the singleton first): the angle between +X
    // and the reversed X / Z vector in steps of 10 degrees (0 .. 35; asserted outside 0 .. 35,
    // then clamped).
    int GetDirectionIndex(const float* pvDir);

    // sub_54B710 (__stdcall): the hives of every game world (+118); 1.
    int BuildWorldHives();
    // sub_54B8D0 (__stdcall; world ID, map of the first instance, map of all pushed): every
    // _RefHive row of the world with HatchObjType 2 goes to both maps, with HatchObjType 1 to
    // the second one; hives without nests are deleted. 1.
    int CreateHives(WORD wWorldID, HiveMap* pFirstMap, HiveMap* pAllMap);
    // sub_54BB60 (__stdcall; world ID, map of the first instance, map of all pushed): the
    // spawn slots of the first instance of the world and of every instance of its list; 0
    // without the world or its first instance, else 1.
    int CreateHiveSlots(WORD wWorldID, HiveMap* pFirstMap, HiveMap* pAllMap);
    // sub_54BDE0 (__stdcall): the reference tactics with a dw04 (or the ID 3000) go to the
    // tactics group of their dw04. Returns 1.
    BYTE BuildTacticsGroups();
    // sub_54C000 (__stdcall): Start of every hive; 0 when one fails, else 1.
    BYTE StartHives();
    // sub_54C300 (__stdcall): the tactics groups deleted, the hash map emptied; 1.
    int ReleaseTacticsGroups();
    // sub_54C2A0 (in edi; key pushed): the tactics group of the key, NULL without one.
    AI_TACTICS_GROUP* FindTacticsGroup(DWORD dwKey);
    // sub_54C450 (in eax; world ID, hive ID, nest ID pushed): the nest of the hive of the
    // world, NULL without one.
    AI::CNest* FindNest(WORD wWorldID, DWORD dwHiveID, DWORD dwNestID);
    // sub_54C4F0 (in eax; world ID, nest ID pushed): the first hive of the world that knows the
    // nest answers; NULL without one (a NULL hive or map is asserted).
    AI::CNest* FindNestInWorld(WORD wWorldID, DWORD dwNestID);
    // sub_54C5B0 (in eax; world ID, hive ID pushed): the hive of the world, NULL without one.
    AI::CAIHive* FindHive(WORD wWorldID, DWORD dwHiveID);
    // sub_54C6E0 (__thiscall): the 30 s callback of the scheduler: every hive but those of
    // HatchObjType 2 runs its pass (AI::CAIHive::OnSchedule) in every instance but the first
    // one of its world (a world that does not exist is asserted).
    void OnSchedule();
    // sub_54C8C0 (in eax; instance, world ID pushed; CGameWorldLayer::vf04): the spawn slots of
    // the hives of the world in the new instance. 0 when CGameAI has no hives of the world,
    // else the answer of the slot builder (sub_54BBF0) when it is 1, else 0.
    int CreateInstanceHiveSlots(CGameWorldLayer* pInstance, WORD wWorldID);

public:
    AI::CInstancePool<AI::CTactics>     m_TacticsPool;          // +04
    CScheduledCallbackerM<CGameAI>      m_Scheduler;            // +28
    AI::CSquadManager*                  m_pSquadManager;        // +3C
    CChunkAllocatorST<CMsg>             m_MsgPool;              // +40 "AI::CMsg"
    AI::CRefClassFactory<AI::CAIMsg>    m_AIMsgFactory;         // +9C
    WorldHiveMap                        m_mapWorldHive;         // +118 by world ID
    std::map<DWORD, AI::CTactics*>      m_mapTactics;           // +124 by tactics ID
    std::vector<DWORD>                  m_vecDeleteTactics;     // +130
    TacticsGroupMap                     m_mapTacticsGroup;      // +140 by RefObjID
    DWORD                               m_dwLastUpdate;         // +168 the AI tick of the last pass
};

C_ASSERT(FIELD_OFFSET(CGameAI, m_TacticsPool) == 0x04);
C_ASSERT(FIELD_OFFSET(CGameAI, m_Scheduler) == 0x28);
C_ASSERT(FIELD_OFFSET(CGameAI, m_pSquadManager) == 0x3C);
C_ASSERT(FIELD_OFFSET(CGameAI, m_MsgPool) == 0x40);
C_ASSERT(FIELD_OFFSET(CGameAI, m_AIMsgFactory) == 0x9C);
C_ASSERT(FIELD_OFFSET(CGameAI, m_mapWorldHive) == 0x118);
C_ASSERT(FIELD_OFFSET(CGameAI, m_mapTactics) == 0x124);
C_ASSERT(FIELD_OFFSET(CGameAI, m_vecDeleteTactics) == 0x130);
C_ASSERT(FIELD_OFFSET(CGameAI, m_mapTacticsGroup) == 0x140);
C_ASSERT(sizeof(CGameAI) == 0x16C);
C_ASSERT(sizeof(AI::CInstancePool<AI::CTactics>) == 0x24);
C_ASSERT(sizeof(AI::CRefClassFactory<AI::CAIMsg>) == 0x7C);

// 0xCE1EC0: the CGameAI object (constructed by sub_54AC20, a static initializer).
extern CGameAI g_GameAI;

// sub_54C640 (in eax): a message of the pool, reset.
CMsg* GameAI_AllocCmdMsg(CGameAI* pAI);
// sub_54C660 (message in edi, CGameAI in esi): the message is reset and goes back to the pool
// (a NULL message is reset, then asserted). Returns 0 (the original leaves the free queue's
// eax; the callers ignore it).
LONG GameAI_ReleaseCmdMsg(CGameAI* pAI, CMsg* pMsg);
// sub_54C6A0 (CGameAI in eax, type pushed): a message of the AI message factory (+9C) with the
// type, reset (slot 3); NULL (asserted) when the factory is empty.
AI::CAIMsg* GameAI_AllocAIMsg(CGameAI* pAI, WORD wType);
// sub_54C1C0 (group in eax, bWithoutFlag pushed): a random row of one vector of the group
// (the only one without rand); NULL when it is empty.
RefTacticsRow* TacticsGroup_Pick(const AI_TACTICS_GROUP* pGroup, BYTE bWithoutFlag);

// sub_54AB10: the 36 obstacle directions g_afAIDirection (5 + 10 * n degrees). Returns the X
// of the last one (left in eax).
DWORD AI_InitDirections();
// sub_54A680 (out in eax, pA in edx, pB in ecx): the cross product pA x pB.
float* Vec3_Cross(float* pOut, const float* pA, const float* pB);

// sub_545450 (pA in eax, pB in ecx): the angle (radians, acos of the normalised dot product
// clamped to -1 .. 1) between two vectors.
float Vec3_Angle(const float* pA, const float* pB);

// sub_53D7A0 (pFrom in eax, pTo in ecx): the distance of two objects across their regions.
float AI_GetDistance(CGObj* pFrom, CGObj* pTo);

// sub_55E3B0 (vector in eax; AISquad.cpp): the place slot 0 .. 7 of an X / Z offset (see
// GS-1050: 0, 1 only for the exactly reversed +X).
int AI_GetDirectionSlot(const float* pvOffset);
// sub_55E090 (slot in eax, tactics in ecx, place in ebx; target pushed; AISquad.cpp): the place
// of the squad slot around the target (the target's place for a slot below 0); 1.
char AI_GetSquadPlace(int nSlot, AI::CTactics* pTactics, GOBJ_PLACE* pPlace, CGObjChar* pTarget);
