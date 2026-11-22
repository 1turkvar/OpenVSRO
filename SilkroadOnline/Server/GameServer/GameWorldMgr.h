#pragma once

#include <winsock2.h>
#include <windows.h>

#include <hash_map>
#include <map>
#include <string>

// GameWorldMgr.h: the game server's game world manager (CGameWorldMgr: static object 0xD0B380,
// g_pGameWorldMgr 0xD6A9A4, vftable 0xB00570) and the leaf functions of its box office
// (CBoxOffice at +0x38, the wickets CWicket).
//
// The destructors with an empty body are the implicit ones of their classes: CGameWorld_Chins
// (0x5EF040, base CGameWorld::~CGameWorld 0x5EB410) and the event handlers of the battle arena,
// flag and Roc front worlds (base ServerFramework::CTrigger::~CTrigger). Slot 16 of the derived
// worlds (0x5EE990) is a jump to CGameWorld::vf16.

class CGameWorld;
class CBoxOffice;
class CWicket;
class CMsg;
class CGObj;
class CGObjChar;
class CGObjPC;
class CCharInstanceGameWorldData;
class AQ_GameWorld;
class transaction;
class trs_wait_response;
class trs_sm_gameworldjob;
struct GOBJ_PLACE;
struct GAME_GATE;
struct sGameWorldCreateParam;

// ---------------------------------------------------------------------------------------------
// CGameWorldMgr (0x54 bytes). The static constructor sub_5F5950 asserts that there is no manager
// yet, sets g_pGameWorldMgr and builds the members; the destructor sub_5F5AC0 (slot 0 0x5F5A00
// the scalar deleting destructor) frees the worlds of the map +0x04 (sub_5F6CC0), destroys the
// members in reverse order and clears g_pGameWorldMgr.
//
// Members whose binary function gets no manager (the callers assert the singleton and drop it):
// RequestGameWorlds, IsInstanceDataOpen (uses g_pGameWorldMgr itself), OnPCLeave, CreateTeleport,
// ToErrorCode, Sub5F9A20 (uses g_pGameWorldMgr itself).

class CGameWorldMgr
{
public:
    typedef std::map<DWORD, CGameWorld*> WorldMap;                          // +0x04
    typedef stdext::hash_map<std::string, CGameWorld*> WorldByCodeNameMap;  // +0x10
    typedef std::map<DWORD, void*> WorldMap48;                              // +0x48

    CGameWorldMgr();                                        // sub_5F5950 (chunk 108)
    virtual ~CGameWorldMgr();                               // sub_5F5AC0 (chunk 75)

    // The worlds by ID (+0x04; CGameAI / CMap read it, the size as a WORD).
    WorldMap& GetWorlds()
    {
        return m_mapWorld;
    }
    CBoxOffice* GetBoxOffice()
    {
        return (CBoxOffice*)m_abBoxOffice;
    }

    // sub_5F5B60 (chunk 108): the game world instances; 0 on failure.
    BYTE Initialize();
    // sub_5F6B80 (world ID in ax): an ID 0 or above the world count is asserted like a missing
    // world; NULL then.
    CGameWorld* FindWorld(WORD wWorldID);
    // sub_5F6BF0 (code name in eax, manager in esi): the game world template of the code name in
    // the hash map +0x10, NULL without one; its +4 is the reference (WORD +0 the world ID), its
    // +8 the regions.
    CGameWorld* FindByCodeName(const std::string& strCodeName);
    // sub_5F6C40 (world ID in ax; sub_669F70): the world ID is a key of the map +0x48.
    BOOL HasWorld48(WORD wWorldID);
    // sub_5F6C90 (position DWORD pushed): slot 30 (+0x78) of the game world of the position's
    // world ID (asserted FALSE without one); a world the item may not be used in.
    BOOL Sub5F6C90(DWORD dwWorldRegion);
    // sub_5F6DF0 (chunk 52): asks the shard manager for the game worlds (0x7C10) when connected.
    void RequestGameWorlds();
    // sub_5F6E20 (record in eax; chunk 108): the world and the layer of the record are open (the
    // layer's create time matches the record's OpenedTime).
    BOOL IsInstanceDataOpen(CCharInstanceGameWorldData* pData);
    // sub_5F6EB0 (place in eax): spawns the object at a random place within fRadius (fitted to
    // the map); without an owner and argument 6 both places must get a cell. A refused move
    // keeps the given place only with flags & 0x0F or a COS of TypeID 1-2-3-3 / 4; a collision
    // with a result pointer sets it to 1. The world (slot 6) creates the object; a unique
    // monster with bNotify 1 is announced to the shard manager (0x7808: 0x300C, 0x0C05, the
    // reference ID, region, position). Two monsters are traced in the log. The new object, NULL
    // on failure.
    void* SpawnMonster(GOBJ_PLACE* pPlace, DWORD dwWorldRegion, int nOwner, const BYTE* pRefObj,
                       int nArg6, int nAI, float fAngle, float fRadius, BYTE byFlags, int nArg11,
                       int nResultPtr, float f3, int bNotify);
    // sub_5F7330 (chunk 80): the object enters the instance world; 1 on success.
    BYTE EnterInstanceWorld(DWORD dwWorldLayer, CGObj* pObj);
    // sub_5F7360 (player in eax): slot 15 of the player's game world (+0x98) with the player and
    // its layer; asserted without a world. The caller ignores al (the slot's result, 6 without
    // a world).
    void OnPCLeave(CGObjPC* pPC);
    // sub_5F6D80 (manager in ebx; sub_5F7730): slot 5 of every world of the map +0x04 (a NULL
    // entry is skipped), then slot 3 of the box office +0x38; its result.
    int ResetWorlds();
    // sub_5F7440 (player in ecx, manager in edx; chunk 108): creates the instance world of the
    // parameters and moves the player in; 1 on success, 7 when the world is full.
    WORD CreateInstanceWorld(CGObjChar* pPC, const DWORD* pdwKey, sGameWorldCreateParam* pParam);
    // sub_5F7520 (player in edi, key in esi, manager in ebx; chunk 54): the player enters the
    // instance of the key; 1 on success.
    WORD Sub5F7520(CGObjPC* pPC, const DWORD* pdwKey);
    // sub_5F7580 (object in eax, manager in ebx; chunk 54): slot 183.
    WORD LeaveWorld(CGObj* pObj);
    // sub_5F75F0 (key in edi; chunk 54).
    BYTE Sub5F75F0(const WORD* pwKey);
    // sub_5F7660 (job in eax; chunk 93): the answer of a game world job.
    void OnQueryDone(AQ_GameWorld* pJob, BOOL bSucceeded);
    // sub_5F83B0 (job in ecx, packet pushed; chunk 93).
    void OnJobResult(trs_sm_gameworldjob* pJob, CMsg* pMsg);
    // sub_5F8510 (job in esi; chunk 93).
    void OnTrsFailed(transaction* pJob);
    // sub_5F8550 (job in esi; answer pushed; chunk 57).
    void OnWaitResponse(trs_wait_response* pJob, BYTE byAnswer);
    // sub_5F85A0 (world ID in ax; chunk 93): only its low WORD is read; the world may be
    // returned to.
    BOOL CanReturnTo(DWORD dwWorldID);
    // sub_5F8620 (chunk 93): the packet to every player of the game worlds.
    void Broadcast(CMsg* pMsg);
    // sub_5F86C0 (chunk 58): the packet to the players of the game world and layer.
    void SendToWorldLayer(DWORD dwWorldLayer, CMsg* pMsg);
    // sub_5F87E0 (world / instance pushed; chunk 44): the open state of an instance world (the
    // Seth temple teleport, sub_52B040).
    BYTE Sub5F87E0(DWORD dwWorldKey);
    // sub_5F88C0 (world / layer, player pushed; chunk 43; CGObjPC::vf391): the player entered a
    // siege world.
    void Sub5F88C0(DWORD dwWorldLayer, CGObjPC* pPC);
    // sub_5F88F0 (world pushed as a DWORD, only its low WORD goes to FindWorld; chunk 43): slot
    // 31 (+0x7C) of the game world, asserted 0 without one. 1 for a siege world (the weapon
    // ranges of sub_4AE590, the login position checks).
    BOOL IsSiegeWorld(DWORD dwWorld);
    // sub_5F8920 (chunk 43): 0 unless IsSiegeWorld is 1; slot 32 (+0x80) of the game world, the
    // fortress ID of the world (CGItemExpendable::vf330).
    DWORD OnLoginInSiegeWorld(WORD wGameWorldID);
    // sub_5F89E0 (manager in esi, the world pushed; chunk 43): a siege world allows the attack of
    // the fortress gate (CGObjPC slot 395, 0x3046 when not).
    BOOL Sub5F89E0(DWORD dwWorld);
    // sub_5F8A20 (manager in esi, world key pushed; sub_61D540): 0 unless the world of the key
    // is a siege world (IsSiegeWorld 1); its slot 45 (asserted to exist; 0 without it).
    DWORD GetSiegeWorldSlot45(DWORD dwWorldKey);
    // sub_5F8D40 (code name in ecx, gate pushed; chunk 66): the teleport of the gate.
    void CreateTeleport(const char* pszCodeName, GAME_GATE* pGate);
    // sub_5F8F90 (key pointer in edx; sub_60A7F0, sub_6232C0): slot 6 of the box office +0x38
    // with the key and 0; its result.
    void* Sub5F8F90(const DWORD* pdwKey);
    // NoOp_8 (0x5F9910; world ID in ax; chunk 75): slot 52 (+0xD0) of the game world (0 without
    // one).
    int Sub5F9910(WORD wWorldID);
    // NoOp_9 (0x5F9930; world ID in ax; chunk 94): slot 53 (+0xD4) of the game world (0 without
    // one); when set a monster above level 110 is not spawned.
    int Sub5F9930(WORD wWorldID);
    // sub_5F9950 (result in eax, entry result in ecx): the error code of an entry result (the
    // WORD at pdwResult; eax: pwError, the callers ignore it).
    void ToErrorCode(WORD* pwError, const DWORD* pdwResult);
    // sub_5F9A20 (name in ecx; world / layer, JID pushed; chunk 108): 1 on success.
    int Sub5F9A20(const std::string* pName, DWORD dwWorldLayer, DWORD dwJID);
    // sub_5F7390 (in eax): slot 16 of every world of the map +0x04 (a NULL entry is skipped).
    void Update();
    // The shard manager's packets (GameMsg.cpp): sub_5F7730 (chunk 94) 0xBC10, sub_5F7B50
    // (manager in ebx; chunk 108) 0x3C15.
    void OnMsgBC10(CMsg* pMsg);
    void OnMsg3C15(CMsg* pMsg);

private:
    // +0x00 vftable 0xB00570
    WorldMap            m_mapWorld;             // +0x04 (sub_5F9BC0)
    WorldByCodeNameMap  m_hashWorldByCodeName;  // +0x10 (sub_5F9D20)
    BYTE                m_abBoxOffice[0x10];    // +0x38 CBoxOffice (sub_602E30 / sub_602F00)
    WorldMap48          m_map48;                // +0x48 (sub_5F9BC0)
};
C_ASSERT(sizeof(CGameWorldMgr) == 0x54);

// The world slots CGameWorldMgr calls (Provided by the chunk of CGameWorld): slot 16 (+0x40) the
// 300 ms pass, slot 30 (+0x78) a world the item may not be used in.
void GameWorld_Update(CGameWorld* pWorld);
BOOL GameWorld_Slot30(CGameWorld* pWorld);
// Slot 6 (+0x18; CGameWorldMgr::SpawnMonster): a new object of the reference object in the world
// at the place (world / region, owner, reference, argument 6, AI, the place, the angle, the
// flags, argument 11, the float); NULL on failure.
void* GameWorld_SpawnObject(CGameWorld* pWorld, DWORD dwWorldRegion, int nOwner,
                            const BYTE* pRefObj, int nArg6, int nAI, GOBJ_PLACE* pPlace,
                            float fAngle, DWORD dwFlags, int nArg11, float f3);
// Slot 5 (+0x14; CGameWorldMgr::ResetWorlds), slot 15 (+0x3C; CGameWorldMgr::OnPCLeave: the
// player leaves, the layer; al) and slot 20 (+0x50; GameMsg3833_CheckEnterWorld: the player may
// enter the layer, 1 or an entry result) of a game world. Provided by the chunk of CGameWorld.
void GameWorld_Slot05(CGameWorld* pWorld);
BYTE GameWorld_OnPCLeave(CGameWorld* pWorld, CGObjPC* pPC, WORD wLayerID);
DWORD GameWorld_CheckEnter(CGameWorld* pWorld, CGObjPC* pPC, WORD wLayerID);
// CBoxOffice::vf03 (+0x0C; CGameWorldMgr::ResetWorlds). Provided by chunk 47.
int BoxOffice_vf03(CBoxOffice* pBoxOffice);
// Slot 45 (+0xB4) of a game world (CGameWorld_Siege: 0x601C80, a folded DWORD getter; Provided
// by the chunk of CGameWorld).
DWORD GameWorld_Slot45(CGameWorld* pWorld);

// CBoxOffice::vf06 (0x6030B0) Provided by chunk 47 (the virtual call of sub_5F8F90).
void* BoxOffice_vf06(CBoxOffice* pBoxOffice, const DWORD* pdwKey, int nZero);

// sub_5ECFB0 (wicket in eax; sub_419900, sub_5F80B0, sub_67A820 ..): the object +8 of the wicket
// is set and its WORD +8 (the folded getter 0x53BFA0) is the index of this game server
// (0xC82514).
BOOL Wicket_IsOnThisServer(CWicket* pWicket);
