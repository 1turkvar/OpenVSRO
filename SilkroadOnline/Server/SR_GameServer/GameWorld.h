#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "ServerCommon/GameWorldCommon.h"
#include "SR_GameServer/AIHive.h"
#include "SR_GameServer/GObj.h"

// GameWorld.h: the game server's game worlds (CGameWorld, vftable 0xAFF5E4, 55 slots) and their
// layers (instances; CGameWorldLayer, vftable 0xB000EC). The worlds are created by
// CGameWorldMgr (GameWorldMgr.h) per _RefGame_World row: CGameWorld_Default 0x4C, the siege
// world CGameWorld_Siege 0x90, CGameWorld_Flag 0x54 (operator new sizes in sub_5F5B60). The
// layers come from a pool (CQue_CGameWorldLayer); a world keeps them in its slot vector +0x0C
// (index = layer ID). GameWorldLayer.cpp / GameWorldSiege.cpp hold the members ported so far;
// the other members and slots come with the chunks of their classes.

class CGObjPC;
class CGItem;
class CMsg;
class CWorldMap;
class CSiegeFortress;
struct GOBJ_ENTRY_POINT;
struct RefTeleportLinkedEvent;

// ---------------------------------------------------------------------------------------------
// CGameWorldLayer (0xF4 bytes; ctor sub_5F26C0, dtor sub_5F2820, pooled: s_Pool)

class CGameWorldLayer
{
public:
    // sub_5F26C0 (__thiscall)
    CGameWorldLayer();
    // sub_5F2820 (vector deleting CGameWorldLayer slot 0 0x5F45A0)
    virtual ~CGameWorldLayer();                                                     // 0
    // CGameWorldLayer::vf01 (0x5F2680): the pool release ("CGameWorldLayer").
    virtual void Release();                                                         // 1
    // CGameWorldLayer slots 2 (+8) / 3 (+0xC): the layer data of CGObj slots 150 / 151.
    virtual int GetData(DWORD dwArg1);                                              // 2
    virtual int SetData(DWORD dwArg1, DWORD dwArg2);                                // 3
    // CGameWorldLayer::vf04 (0x5F28F0): world ID, instance ID, layer ID, the DWORD +0x14 and the
    // create parameters; the hive slots of the AI (CGameAI::CreateInstanceHiveSlots).
    virtual int Init(DWORD dwWorldID, DWORD dwInstanceID, WORD wLayerID, const DWORD* pdw14,
                     const sGameWorldCreateParam* pParam);                          // 4
    // CGameWorldLayer::vf05 (0x5F2DD0): the reset of the pool.
    virtual void ResetForPool();                                                    // 5
    // CGameWorldLayer::vf06 (0x5F2BA0).
    virtual BYTE Slot06();                                                          // 6

    // sub_5F3310 (layer in ecx, zone pushed): the event zone object of the _RefEventZone row
    // ("STORE_EVENTZONE_DEFAULT", TypeID 4-2) is created in this layer at the zone's place (the
    // row's +0xDC); NULL on failure.
    CGObjChar* CreateEventZoneObject(const RefTeleportLinkedEvent* pZone);
    // sub_5F2A40 (__stdcall layer; the shard manager's 0xBC10 / 0x3C15): one event zone object
    // per zone of every region of the layer's world (each asserted). The callers ignore eax.
    void CreateEventZoneObjects();

    WORD GetLayerID() const { return m_wLayerID; }
    GObjUserMap* GetUsers() { return &m_mapUser; }
    CEventHandlers* GetEventHandlers() { return &m_EventHandlers; }
    std::vector<AI::AI_HIVE_SLOT>* GetHiveSlots() { return &m_vecHiveSlot; }

public:
    // +0x00 vftable 0xB000EC
    BYTE                            m_bInUse;           // +04 (pool)
    GObjUserMap                     m_mapUser;          // +08 the objects of the layer
    DWORD                           m_dw14;             // +14
    std::vector<AI::AI_HIVE_SLOT>   m_vecHiveSlot;      // +18 the spawn slots of the hives
    BYTE                            m_abData28[0x0C];   // +28 map, the layer data (sub_5F36F0)
    CEventHandlers                  m_EventHandlers;    // +34
    DWORD                           m_dwWorldID;        // +68
    DWORD                           m_dw6C;             // +6C
    DWORD                           m_dwInstanceID;     // +70
    WORD                            m_wLayerID;         // +74
    sGameWorldCreateParam           m_Param;            // +78
    BYTE                            m_abA4[0x2C];       // +A4 (sub_63ED10 / sub_63EE20)
    BYTE                            m_abD0[0x0C];       // +D0 map (sub_5F2420)
    BYTE                            m_abDC[0x0C];       // +DC map (sub_5F2530)
    BYTE                            m_abTriggerE8[0x0C];// +E8 the game triggers ("Layer")

    // CQue_CGameWorldLayer (the pool; defined with the chunk of the layer's constructor).
    static CChunkAllocatorST<CGameWorldLayer> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_mapUser) == 0x08);
C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_vecHiveSlot) == 0x18);
C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_EventHandlers) == 0x34);
C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_dwWorldID) == 0x68);
C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_wLayerID) == 0x74);
C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_Param) == 0x78);
C_ASSERT(FIELD_OFFSET(CGameWorldLayer, m_abD0) == 0xD0);
C_ASSERT(sizeof(CGameWorldLayer) == 0xF4);

// ---------------------------------------------------------------------------------------------
// CGameWorld (0x4C bytes; ctor sub_5EB360, dtor CGameWorld::dtor 0x5EB410)
//
// Slots without a name yet are declared with the argument count of their ret; the shared stubs
// of the vftable: ReturnConst_0_6 (0x559C70, return 0), ReturnConst_1_3 (0x5ECFD0, return 1),
// sub_5ECF80 (assert, return 0), nullsub_7 (0x934DA0, 3 arguments).

class CGameWorld
{
public:
    typedef std::vector<CGameWorldLayer*>   LayerVector;
    typedef std::list<CGameWorldLayer*>     LayerList;

    // sub_5EB360 (__stdcall)
    CGameWorld();
    // CGameWorld::vf00 (scalar deleting) / CGameWorld::dtor (0x5EB410)
    virtual ~CGameWorld();                                                          // 0
    // CGameWorld::vf01 (0x5EB4D0): the reference, slots 2 and 3, the game triggers
    // ("Gameworld"); the result of the trigger build.
    virtual int Init(const BYTE* pRef);                                             // 1
    virtual int Slot02();                                                           // 2
    virtual int Slot03();                                                           // 3
    virtual int Slot04();                                                           // 4
    // Slot 5 (+0x14; CGameWorldMgr::ResetWorlds).
    virtual void Slot05();                                                          // 5
    // Slot 6 (+0x18; CGameWorldMgr::SpawnMonster): a new object of the reference object in the
    // world at the place (world / region, owner, reference, argument 6, AI, the place, the
    // angle, the flags, argument 11, the float); NULL on failure.
    virtual void* SpawnObject(DWORD dwWorldRegion, int nOwner, const BYTE* pRefObj, int nArg6,
                              int nAI, GOBJ_PLACE* pPlace, float fAngle, DWORD dwFlags,
                              int nArg11, float f3);                                // 6
    // Slots 7 / 8: the same function (0x5EBF30).
    virtual int Slot07(DWORD a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5, DWORD a6); // 7
    virtual int Slot08(DWORD a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5, DWORD a6); // 8
    // CGameWorld::vf09 (0x5EB2C0): the world map (+0x08).
    virtual void SetWorldMap(CWorldMap* pMap);                                      // 9
    // CGameWorld::vf10 (0x5EB7E0): dispatches by the kind to slots 11 / 12 (CGameWorld_Siege
    // also 55 .. 58).
    virtual int Slot10(const WORD* pwWorldID, WORD wKind, DWORD a3, DWORD a4);      // 10
    virtual int Slot11(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 11
    virtual int Slot12(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 12
    virtual int Slot13(DWORD a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5);           // 13
    virtual int Slot14(DWORD a1, DWORD a2);                                         // 14
    // Slot 15 (+0x3C; CGameWorldMgr::OnPCLeave): the player leaves the layer; al.
    virtual BYTE OnPCLeave(CGObjPC* pPC, WORD wLayerID);                            // 15
    // Slot 16 (+0x40): the 300 ms pass (CGameWorldMgr::Update).
    virtual void Update();                                                          // 16
    virtual int Slot17(DWORD a1);                                                   // 17
    // Slot 18 (+0x48; CGameWorld 1): whether the item may be put into equipment slot 8 here.
    virtual BOOL CheckEquipItem(CGItem* pItem);                                     // 18
    virtual int Slot19();                                                           // 19
    // Slot 20 (+0x50; GameMsg3833_CheckEnterWorld, MainProcess): the player may enter the
    // layer, 1 or an entry result.
    virtual DWORD CheckEnter(CGObjPC* pPC, WORD wLayerID);                          // 20
    // Slot 21 (+0x54; CGameWorld 1; CDataDrivenGameWorld 0x60A230): FALSE with the error code
    // in *pdwResult when the player may not go there.
    virtual BOOL CanEnter(CGObjPC* pPC, DWORD* pdwResult);                          // 21
    virtual int Slot22(DWORD a1);                                                   // 22
    // Slot 23 (+0x5C, Obj::GetField_0xE 0x8240B0): the DWORD +0x38.
    virtual void* GetWorldContextController();                                      // 23
    virtual int Slot24(DWORD a1);                                                   // 24
    // Slot 25 (+0x64): the packet to the players of an instance.
    virtual void SendToInstance(DWORD dwInstanceID, CMsg* pMsg);                    // 25
    // Slots 26 (+0x68) / 27 (+0x6C): the entry of the player. Slot 27 tells the kind (1 a fixed
    // instance, 3 one slot 26 creates, 30 refused) and the instance in *pdwInstance; slot 26
    // creates it (1, 15 when the world is being created, else the entry result).
    virtual WORD CreateEntry(CGObjPC* pPC, DWORD* pdwInstance);                     // 26
    virtual BYTE GetEntryKind(CGObjPC* pPC, DWORD* pdwInstance);                    // 27
    // Slot 28 (+0x70): the value slot 198 of an entering player gets.
    virtual float Slot28();                                                         // 28
    // CGameWorld::vf29 (0x5EB2E0): the squad size of the monsters of the world.
    virtual DWORD GetSquadMax();                                                    // 29
    // Slot 30 (+0x78): a world the item may not be used in.
    virtual BOOL Slot30();                                                          // 30
    virtual int Slot31();                                                           // 31
    virtual int Slot32();                                                           // 32
    virtual int Slot33(DWORD a1, DWORD a2, DWORD a3);                               // 33
    virtual int Slot34(DWORD a1, DWORD a2, DWORD a3);                               // 34
    virtual int Slot35(DWORD a1, DWORD a2);                                         // 35
    // Slot 36 (+0x90): the return point of the player in the world (world, region,
    // position); FALSE without one.
    virtual BOOL GetReturnPoint(CGObjPC* pPC, WORD* pwWorld, WORD* pwRegion,
                                float* pPos);                                       // 36
    virtual int Slot37();                                                           // 37
    virtual void Slot38(DWORD a1);                                                  // 38
    virtual int Slot39();                                                           // 39
    virtual int Slot40();                                                           // 40
    virtual int Slot41();                                                           // 41
    virtual int Slot42();                                                           // 42
    virtual int Slot43(DWORD a1, DWORD a2, DWORD a3);                               // 43
    virtual int Slot44();                                                           // 44
    // Slot 45 (+0xB4; CGameWorld_Siege 0x601C80: the DWORD +0x8C).
    virtual DWORD Slot45();                                                         // 45
    virtual int Slot46(DWORD a1, DWORD a2);                                         // 46
    virtual BYTE Slot47(DWORD a1);                                                  // 47
    virtual int Slot48();                                                           // 48
    virtual int Slot49();                                                           // 49
    // Slot 50 (+0xC8; CGameWorld 0): the entry point of the player.
    virtual int GetEntryPoint(CGObjPC* pPC, WORD* pwWorldID, GOBJ_ENTRY_POINT* pPoint); // 50
    virtual int Slot51(DWORD a1, DWORD a2, DWORD a3, DWORD a4);                     // 51
    // Slots 52 (+0xD0; NoOp_8) / 53 (+0xD4; NoOp_9: a monster above level 110 is not spawned
    // when set); 0 here.
    virtual int Slot52();                                                           // 52
    virtual int Slot53();                                                           // 53
    // Slot 54 (+0xD8; sub_513590): the entry the shard manager completes; 1 with the instance
    // in *pdwInstance, 15 when the world is being created, else the entry result.
    virtual WORD CreateRelayEntry(CGObjPC* pPC, DWORD* pdwInstance);                // 54

    // The reference of the world (_RefGame_World; WORD +0 the world ID, BYTE +0x20, WORD +0x24
    // the level limit).
    const BYTE* GetRef() const { return m_pRef; }
    WORD GetID() const { return *(const WORD*)m_pRef; }
    CWorldMap* GetWorldMap() const { return m_pWorldMap; }
    // j_STL_vector_Xran_128 (0x5EC640, world in eax, layer in cx; not STL): NULL above the
    // layer count of the reference (WORD +0x22), else the slot of the layer (a checked index).
    CGameWorldLayer* GetLayer(WORD wLayerID)
    {
        if (*(const WORD*)(m_pRef + 0x22) < wLayerID)
            return NULL;
        return m_vecLayer.at(wLayerID);
    }
    LayerVector* GetLayers() { return &m_vecLayer; }
    LayerList* GetLayerList() { return &m_listLayer; }

public:
    // +0x00 vftable 0xAFF5E4
    const BYTE*             m_pRef;             // +04 slot 1
    CWorldMap*              m_pWorldMap;        // +08 slot 9 (its map +0x0C: the regions)
    LayerVector             m_vecLayer;         // +0C by layer ID (0 the first layer)
    LayerList               m_listLayer;        // +1C the further layers
    std::vector<DWORD>      m_vec28;            // +28 (element type open)
    void*                   m_pController;      // +38 slot 23
    DWORD                   m_dw3C;             // +3C
    BYTE                    m_abTrigger40[0x0C];// +40 the game triggers ("Gameworld")
};

C_ASSERT(FIELD_OFFSET(CGameWorld, m_vecLayer) == 0x0C);
C_ASSERT(FIELD_OFFSET(CGameWorld, m_listLayer) == 0x1C);
C_ASSERT(FIELD_OFFSET(CGameWorld, m_vec28) == 0x28);
C_ASSERT(FIELD_OFFSET(CGameWorld, m_pController) == 0x38);
C_ASSERT(sizeof(CGameWorld) == 0x4C);

// ---------------------------------------------------------------------------------------------
// CGameWorld_Siege (vftable 0xB00FDC, 62 slots, 0x90 bytes; ctor 0x600C60)

// One timer of the siege world: set, and the tick it was set at.
struct SIEGE_WORLD_TIMER
{
    BYTE    bSet;           // +0
    DWORD   dwTick;         // +4
};

class CGameWorld_Siege : public CGameWorld
{
public:
    // CGameWorld_Siege::ctor (0x600C60)
    CGameWorld_Siege();
    // sub_600D20 (scalar deleting CGameWorld_Siege::vf00 0x600D00)
    virtual ~CGameWorld_Siege();

    // Slots 55 .. 58 (the kinds 2 .. 5 of slot 10).
    virtual int Slot55(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 55
    virtual int Slot56(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 56
    virtual int Slot57(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 57
    virtual int Slot58(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 58
    // CGameWorld_Siege::vf59 (0x600C30) / vf60 (0x600C40): the fortress of the world (+0x7C).
    virtual void SetFortress(CSiegeFortress* pFortress);                            // 59
    virtual CSiegeFortress* GetFortress();                                          // 60
    virtual int Slot61(DWORD a1);                                                   // 61

    // GetTickCount_wrap_7 (0x600D70; world in esi; sub_5F5B60 after slot 59): every timer
    // cleared, then the first one set to now; eax the tick.
    DWORD ResetTimers();

public:
    SIEGE_WORLD_TIMER       m_aTimer[6];        // +4C
    CSiegeFortress*         m_pFortress;        // +7C slot 59
    DWORD                   m_dw80;             // +80
    DWORD                   m_dw84;             // +84 (1)
    DWORD                   m_dw88;             // +88
    DWORD                   m_dw8C;             // +8C slot 45
};

C_ASSERT(FIELD_OFFSET(CGameWorld_Siege, m_aTimer) == 0x4C);
C_ASSERT(FIELD_OFFSET(CGameWorld_Siege, m_pFortress) == 0x7C);
C_ASSERT(sizeof(CGameWorld_Siege) == 0x90);
