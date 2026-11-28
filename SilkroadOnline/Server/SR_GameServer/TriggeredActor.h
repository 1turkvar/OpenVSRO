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
#include "SR_GameServer/EventHandlers.h"        // CEVENTHandler, CEventHandlerLinks
#include "BSLib/Util/TimeSpan.h"                // CDateTime

// TriggeredActor.h: leaf functions of the triggered actors of a game world layer
// (CTriggeredActor and its CTriggerData / CTriggerDataPrototype, CTriggeredMsgSender,
// CTriggeredPortalSpawner, CTriggeredWaveSpawner). The classes come with later chunks. The
// trigger data points at its parameters (TriggeredActorStep) at +4.

class CGObj;

class CGObjChar;

class CMsg;

class CTriggeredActor;

struct GOBJ_PLACE;              // GObj.h

// A command for the actors (operator new 0x38, ctor sub_411DA0 with an action and an actor
// name, e.g. "Initialize" / "Chins_Floor6_East"; the field order comes with its ctor). Its
// destructor is the pair<string, string> one (sub_63E5F0 = 0x4121C0).
struct TriggeredActorCommand
{
    std::string     m_str00;        // +00
    std::string     m_str1C;        // +1C
};

C_ASSERT(sizeof(TriggeredActorCommand) == 0x38);

// The entries of the vector +0x4C of an actor (0x1C bytes, deleted with a non-virtual
// destructor by ~CTriggeredActor, sub_640990: the maps +0x10 and +0x04): the parameters of a
// trigger data (CTriggerDataPrototype::m_pStep). The filler comes with the chunk of its user.
struct TriggeredActorStep
{
    // The values of m_mapValue (0x10 bytes; the 8 bytes +08 are read, e.g. "MsgPtr").
    struct Value
    {
        DWORD           m_dwType;           // +00
        __int64         m_nValue;           // +08
    };
    typedef std::map<std::string, std::string> ParamMap;
    typedef std::map<std::string, Value> ValueMap;

    // sub_641F40 (key in eax, step in ecx; sub_641E90, sub_6421A0, sub_642D20; formerly
    // TriggerData_FindValue): the text of the parameter strKey, NULL without one. The key is
    // looked up twice.
    std::string* FindParam(const std::string& strKey);                     // 0x641F40
    // sub_642060 (step in eax, key in edi, out pushed; sub_641FA0): the value of strKey into
    // *pnValue; 0 without one, else 1.
    int FindValue(const std::string& strKey, __int64* pnValue);            // 0x642060
    // sub_641FA0 (__stdcall; CTriggeredMsgSender::CTriggerData slot 1, sub_6428C0): FindValue
    // of "MsgPtr" (the message of a message sender).
    int GetMsgPtr(__int64* pnValue);                                        // 0x641FA0

    DWORD               m_dw00;             // +00
    ParamMap            m_mapParam;         // +04 the text parameters
    ValueMap            m_mapValue;         // +10 the typed values (sub_641310 destroys it)
};

C_ASSERT(FIELD_OFFSET(TriggeredActorStep, m_mapValue) == 0x10);

C_ASSERT(sizeof(TriggeredActorStep) == 0x1C);

// CTriggeredActor::CTriggerDataPrototype (vftable 0xB04698, 0x18 bytes): the base of the
// trigger data (CTriggeredMsgSender::CTriggerData 0xB046A4, ...PortalSpawner 0xB046B0,
// ...WaveSpawner 0xB04700). The constructors of the derived data take the actor in ecx, the
// object and the step pushed.
class CTriggerDataPrototype
{
public:
    // sub_6420D0 (__stdcall this, actor, step)
    CTriggerDataPrototype(CTriggeredActor* pActor, TriggeredActorStep* pStep);
    // sub_642140 (__thiscall): the step pointer cleared, then the links.
    virtual ~CTriggerDataPrototype();                           // 0

    // sub_6421A0 (__fastcall data, key; out pushed; the data's slot 1, sub_642CE0, sub_643920):
    // the parameter of the key (TriggeredActorStep::FindParam, the key built twice) as a 64-bit
    // number (_atoi64). 0 without the step (asserted), without the parameter or when errno is
    // ERANGE afterwards; else 1. *pnValue is written before the errno test.
    int GetParamInt64(const char* pszKey, __int64* pnValue);    // 0x6421A0
    // sub_642CE0 (__fastcall data, key; out pushed; chunk 95): GetParamInt64; on 1 the low
    // DWORD goes to *pdwValue. 1, else 0.
    int GetParamDword(const char* pszKey, DWORD* pdwValue);     // 0x642CE0
    // sub_642D20 (key in ecx, data in edi, out pushed; chunk 95): the parameter of the key
    // (FindParam, twice) as a float (atof of a copy); nothing without it. Without the step it
    // is asserted. Always 0.
    int GetParamFloat(const char* pszKey, float* pfValue);      // 0x642D20

public:
    TriggeredActorStep* m_pStep;            // +04 the parameters (the ctor's third argument)
    CTriggeredActor*    m_pActor;           // +08 the actor of the data
    CEventHandlerLinks  m_Links;            // +0C the event handlers the data registered
};

C_ASSERT(FIELD_OFFSET(CTriggerDataPrototype, m_Links) == 0x0C);

C_ASSERT(sizeof(CTriggerDataPrototype) == 0x18);

// CTriggeredActor (vftable 0xB04650, 7 slots; slots 4 and 5 pure; 0xA0 bytes).
class CTriggeredActor
{
public:
    // sub_640A40 (__stdcall this): the strings, containers and maps empty, the world / layer
    // +0x90 the WORDs 1 / 1, then Reset. +04 and +9C are not initialised.
    CTriggeredActor();
    // CTriggeredActor::dtor (0x640B90; deleting slot 0 0x640B20): every step of the vector +4C
    // deleted and the vector emptied, every queued command (+70) deleted, then the members.
    // BUG(GS-2811): the trigger data still queued in +5C are not deleted.
    virtual ~CTriggeredActor();                                 // 0
    // Slots 1 and 6: their signatures come with the class.
    virtual void Slot01();                                      // 1
    // Slot 2 (CTriggeredWaveSpawner 0x643FB0, ...PortalSpawner 0x643540): one queued trigger
    // data; 1 when it is done and may be deleted.
    virtual int ProcessData(CTriggerDataPrototype* pData);      // 2
    // CTriggeredActor::vf03 (0x63E680, all three actor types): the state is 4 (done).
    virtual BOOL IsDone() { return m_dw94 == 4; }               // 3
    // Slot 4 (pure): a new actor of the prototype's type (CTriggeredActorMgr::CreateActor).
    virtual CTriggeredActor* Clone() = 0;                       // 4
    // Slot 5 (CTriggeredWaveSpawner 0x643C50): the set-up of the actor; 0 on failure.
    virtual int Initialize() = 0;                               // 5
    virtual void Slot06();                                      // 6

    // sub_640D50 (__stdcall actor, name; CTriggeredActorMgr::Trigger): an actor in state 0 is
    // set up first (slot 5; a failure is asserted and gives state 4). The counter of the name
    // in the condition map +0x84 goes up (an unknown name is skipped). In state 1 the actor
    // moves to state 2 once every condition counted at least once; another state is logged
    // ("CTriggeredActor::Trigger -> Trigger status is invalid!!") and asserted. eax: leftovers
    // (the callers ignore it).
    void Trigger(const std::string& strName);                   // 0x640D50
    // sub_640E50 (actor in esi; sub_63F300): in state 2 the queued trigger data (deque +0x5C)
    // are handed to slot 2 in order; each done one is deleted and taken out. An empty queue
    // gives state 4.
    void ProcessQueue();                                        // 0x640E50

    // sub_640D30 (actor in eax; sub_640A40): the DWORDs +0x40 .. +0x48, +0x94 and +0x98 are
    // cleared and the vector +0x4C is emptied. The caller ignores eax (the erase's result).
    void Reset();                                               // 0x640D30
    // sub_641160 (CTriggeredActor::dtor, sub_63F300): the first command of the deque +0x70,
    // taken out of it; NULL when the deque is empty.
    TriggeredActorCommand* PopQueued();                                          // 0x641160
    // sub_63E7D0 (__fastcall, ecx unused, text in edx, actor pushed; CTriggeredActorMgr::
    // CreateActor): the type name (+08) from the text.
    void SetTypeName(const char* pszType);                      // 0x63E7D0
    // sub_63E690 (__fastcall, ecx unused, text in edx, actor pushed): SetName of the text.
    void SetName(const char* pszName);                          // 0x63E690
    // sub_63E740 (name in edi, actor in esi): the name (+24) and its hash
    // (TriggeredActor_HashName) into +40 / +44. eax: the hash's low DWORD.
    void SetName(const std::string& strName);                   // 0x63E740
    // sub_6410B0 (second text in ecx, first text in edi, actor pushed; the actors' slot 2, chunk
    // 110): a new command {strFirst, strSecond} (e.g. the actor name and "Initialize") goes to
    // the back of m_queue. eax: the push's; the callers ignore it.
    void QueueCommand(const std::string& strFirst, const std::string& strSecond); // 0x6410B0

public:
    DWORD               m_dw04;             // +04
    std::string         m_strType;          // +08 the prototype name ("WaveSpawner" ...)
    std::string         m_strName;          // +24 the actor name (e.g. "Chins_Floor6_East")
    DWORD               m_dw40;             // +40 the low DWORD of the name hash (SetName)
    DWORD               m_dw44;             // +44 its high DWORD
    DWORD               m_dw48;             // +48
    std::vector<TriggeredActorStep*> m_vec4C; // +4C owned
    std::deque<CTriggerDataPrototype*> m_queueData; // +5C the trigger data to process
    std::deque<TriggeredActorCommand*> m_queue; // +70 the commands for the manager (owned)
    std::map<std::string, int> m_mapCondition; // +84 the trigger names and their counters
    DWORD               m_dw90;             // +90 the world / layer (WORDs 1 / 1 by the ctor)
    DWORD               m_dw94;             // +94 the state: 0 new, 1 waiting, 2 triggered, 4 done
    DWORD               m_dw98;             // +98
    DWORD               m_dw9C;             // +9C not initialised
};

C_ASSERT(FIELD_OFFSET(CTriggeredActor, m_strType) == 0x08);

C_ASSERT(FIELD_OFFSET(CTriggeredActor, m_strName) == 0x24);

C_ASSERT(FIELD_OFFSET(CTriggeredActor, m_dw40) == 0x40);

C_ASSERT(FIELD_OFFSET(CTriggeredActor, m_vec4C) == 0x4C);

C_ASSERT(FIELD_OFFSET(CTriggeredActor, m_queueData) == 0x5C);

C_ASSERT(FIELD_OFFSET(CTriggeredActor, m_queue) == 0x70);

C_ASSERT(FIELD_OFFSET(CTriggeredActor, m_mapCondition) == 0x84);

C_ASSERT(FIELD_OFFSET(CTriggeredActor, m_dw94) == 0x94);

C_ASSERT(sizeof(CTriggeredActor) == 0xA0);

// The three actor types the manager registers (operator new 0xB0 / 0xA0 / 0xA0). Their
// constructors: the base (sub_640A40), then the vftable. Slot 4 (Clone): a new actor of the
// type (operator new; NULL when it fails).

// CTriggeredWaveSpawner (vftable 0xB04580, 0xB0 bytes): spawns waves of monsters; the monsters
// alive are kept by game ID (+A0), their OnDead handler takes them out.
class CTriggeredWaveSpawner : public CTriggeredActor
{
public:
    // CTriggeredWaveSpawner::CTriggerData (vftable 0xB04700, 0x58 bytes; slot 1 0x643A90 comes
    // with chunk 110): one wave.
    class CTriggerData : public CTriggerDataPrototype
    {
    public:
        // CTriggeredWaveSpawner::CTriggerData::ctor (0x643960): the IDs, the region, the
        // count and +38 zero, the world / layer 1 / 1; the position is not initialised.
        CTriggerData(CTriggeredActor* pActor, TriggeredActorStep* pStep);
        // CTriggeredWaveSpawner::CTriggerData::dtor (0x6439F0)
        virtual ~CTriggerData();

        DWORD           m_dwRefObjID;   // +18 the monster
        DWORD           m_dw1C;         // +1C
        WORD            m_wRegionID;    // +20
        Vector3         m_vPos;         // +24
        DWORD           m_dwCount;      // +30 the monsters of the wave
        DWORD           m_dwWorldLayer; // +34 WORDs 1 / 1 by the ctor
        DWORD           m_dw38;         // +38
        std::string     m_strCodeName;  // +3C
    };

    // CTriggeredWaveSpawner::ctor (0x63E880, __stdcall)
    CTriggeredWaveSpawner();                                    // vftable 0xB04580
    virtual int ProcessData(CTriggerDataPrototype* pData);      // 2 (0x643FB0, chunk 110)
    // CTriggeredWaveSpawner::vf04 (0x63E960)
    virtual CTriggeredActor* Clone();                           // 4
    virtual int Initialize();                                   // 5 (0x643C50, chunk 110)

    // sub_644020 (wave in esi, spawner pushed; slot 2): the m_dwCount monsters of the wave
    // (the reference object asserted to exist, else 0) at its region / position within 20 of
    // it in the world / layer of the wave's actor; each joins m_mapMonster by its game ID and
    // gets an OnDead handler (event 2, kind 0) linked in the wave's m_Links. 0 when a spawn
    // fails (the monsters spawned so far stay), else 1.
    int SpawnWave(CTriggerData* pData);                         // 0x644020
    // sub_644230 (world / layer in ebx; RefObjID, radius, place by value): a monster (TypeID
    // 1-2-1-1 with the bionic bit) of the reference at the place: the world (FindWorld, not
    // checked) must have the region of the place with its +0C set; a place without a cell
    // (dw00 0) is resolved first (g_pRegionManager slot 11). The angle is random; the AI is the
    // one of the reference's byte +89 (its low four bits are the spawn flags). The monster,
    // NULL on failure.
    static CGObj* SpawnMonster(const DWORD* pdwWorldLayer, DWORD dwRefObjID, float fRadius,
                               GOBJ_PLACE place);               // 0x644230
    // sub_640F90 (code name in eax; the wave set-up): FALSE for an empty name; an unknown
    // object (GameReferenceData_FindObjByCodeName) is logged ("TriggeredActor(validate):
    // Reference data not exists! %s") and asserted, FALSE. TRUE otherwise.
    static BOOL CheckRefObjCodeName(const std::string& strCodeName);    // 0x640F90
    // sub_6441D0 (spawner in eax, game ID pushed; WaveSpawnerEventHandler::OnDead): the monster
    // of the game ID leaves m_mapMonster (find, then erase). 1, else 0.
    int RemoveMonster(DWORD dwGameID);                          // 0x6441D0

public:
    std::map<DWORD, CGObj*> m_mapMonster;   // +A0 the alive monsters by game ID
    DWORD                   m_dwAC;         // +AC not initialised
};

C_ASSERT(FIELD_OFFSET(CTriggeredWaveSpawner::CTriggerData, m_dwCount) == 0x30);

C_ASSERT(sizeof(CTriggeredWaveSpawner::CTriggerData) == 0x58);

C_ASSERT(sizeof(CTriggeredWaveSpawner) == 0xB0);

// WaveSpawnerEventHandler::OnDead (vftable 0xB0470C, 2 slots, 0x28 bytes): the OnDead handler of
// a spawned monster (CTriggeredWaveSpawner::SpawnWave).
namespace WaveSpawnerEventHandler
{

class OnDead : public CEVENTHandler
{
public:
    // WaveSpawnerEventHandler::OnDead::ctor (0x643E70, __stdcall; chunk 95's row, ported with
    // its caller): the base, then no spawner.
    OnDead() : m_pSpawner(NULL) {}
    // WaveSpawnerEventHandler::OnDead::vf01 (0x643ED0, chunk 95).
    virtual int Handle(CGameEventArg* pArg);                    // 1

public:
    CTriggeredWaveSpawner*  m_pSpawner;     // +24
};

C_ASSERT(sizeof(OnDead) == 0x28);

}  // namespace WaveSpawnerEventHandler

// FLAG_WORLD_EVENT_HANDLERS::OnDead_Monster_Key (vftable 0xB049E8, 0x24 bytes; ctor 0x646710:
// the base and the vftable): the death of the key monster of the flag world (chunk 110 hangs
// it on the monster).
namespace FLAG_WORLD_EVENT_HANDLERS
{

class OnDead_Monster_Key : public CEVENTHandler
{
public:
    // FLAG_WORLD_EVENT_HANDLERS::OnDead_Monster_Key::vf01 (0x6463F0): {victim, killer}: a dead
    // character leaves the master key NPC NPC_EVENT_FLAGWAR_MASTERKEY at its place and the
    // handler unlinks itself: 0. 2 without both, for no character or when the key does not
    // appear (both asserted).
    virtual int Handle(CGameEventArg* pArg);                    // 1
};

C_ASSERT(sizeof(OnDead_Monster_Key) == 0x24);

}  // namespace FLAG_WORLD_EVENT_HANDLERS

// CTriggeredPortalSpawner (vftable 0xB045A0, 0xA0 bytes): opens a portal (the teleport object
// INS_QUEST_TELEPORT) to a target place.
class CTriggeredPortalSpawner : public CTriggeredActor
{
public:
    // CTriggeredPortalSpawner::CTriggerData (vftable 0xB046B0, 0x5C bytes; slot 1 0x642FD0,
    // chunk 110).
    class CTriggerData : public CTriggerDataPrototype
    {
    public:
        // CTriggeredPortalSpawner::CTriggerData::ctor (0x642EB0): +18 zero, the target world /
        // layer 1 / 1; the places are not initialised.
        CTriggerData(CTriggeredActor* pActor, TriggeredActorStep* pStep);
        // CTriggeredPortalSpawner::CTriggerData::dtor (0x642F30)
        virtual ~CTriggerData();

        DWORD           m_dw18;                 // +18 0 by the ctor
        WORD            m_wRegionID;            // +1C the portal
        Vector3         m_vPos;                 // +20
        WORD            m_wTargetRegionID;      // +2C the target
        Vector3         m_vTargetPos;           // +30
        DWORD           m_dwTargetWorldLayer;   // +3C WORDs 1 / 1 by the ctor
        std::string     m_str40;                // +40
    };

    // CTriggeredPortalSpawner::ctor (0x63E9E0, __stdcall)
    CTriggeredPortalSpawner();                                  // vftable 0xB045A0
    virtual int ProcessData(CTriggerDataPrototype* pData);      // 2 (0x643540, chunk 110)
    // CTriggeredPortalSpawner::vf04 (0x63EA90)
    virtual CTriggeredActor* Clone();                           // 4
    virtual int Initialize();                                   // 5 (0x643300, chunk 110)

    // sub_643580 (data in eax, actor pushed; slot 2): the portal of the data in the world /
    // layer of the actor (+90). 1; 0 (asserted) when CreatePortal fails.
    int SpawnPortal(CTriggerData* pData);                       // 0x643580
    // sub_6435F0 (__stdcall): a teleport object INS_QUEST_TELEPORT (a new record of instance
    // table 27 whose RefObjID is that of the reference; the table asserted to exist, the ID
    // asserted) enters the world / layer at the place with a random angle and gets the custom
    // teleport to the target (point kind 2; spawn condition GOBJ_SPAWN_NOT_IN_SET). NULL
    // without the table or the reference object, when the NPC cannot be created (the record
    // goes back to its table) or cannot enter / take the teleport (the object is removed).
    static CGObjChar* CreatePortal(DWORD dwWorldLayer, WORD wRegionID, float x, float y,
                                   float z, DWORD dwTargetWorldLayer, WORD wTargetRegionID,
                                   float tx, float ty, float tz);   // 0x6435F0
};

C_ASSERT(FIELD_OFFSET(CTriggeredPortalSpawner::CTriggerData, m_dwTargetWorldLayer) == 0x3C);

C_ASSERT(sizeof(CTriggeredPortalSpawner::CTriggerData) == 0x5C);

C_ASSERT(sizeof(CTriggeredPortalSpawner) == 0xA0);

// CTriggeredMsgSender (vftable 0xB045C0, 0xA0 bytes): sends a message to the shard manager or
// to a player.
class CTriggeredMsgSender : public CTriggeredActor
{
public:
    // CTriggeredMsgSender::CTriggerData (vftable 0xB046A4, 0x5C bytes; slot 1 0x642560,
    // chunk 110).
    class CTriggerData : public CTriggerDataPrototype
    {
    public:
        // CTriggeredMsgSender::CTriggerData::ctor (0x642400): +18, the message and the JID
        // zero.
        CTriggerData(CTriggeredActor* pActor, TriggeredActorStep* pStep);
        // CTriggeredMsgSender::CTriggerData::dtor (0x642490): the JID and the message pointer
        // cleared (a message still held is not freed), then the strings.
        virtual ~CTriggerData();

        // sub_6429D0 (data in ebx; slot 2 0x642990): the message to the shard manager (target
        // "ShardManager") or to the player of m_dwJID (target "Client"); the message and the
        // JID are cleared then. 0 for a NULL data, no message, another target or a player that
        // is not online (BUG(GS-2812): the message then stays and is lost with the data).
        BOOL Send();                                            // 0x6429D0

    public:
        DWORD           m_dw18;         // +18 0 by the ctor
        std::string     m_strTarget;    // +1C "ShardManager" / "Client"
        std::string     m_str38;        // +38
        CMsg*           m_pMsg;         // +54 0 by the ctor
        DWORD           m_dwJID;        // +58
    };

    // CTriggeredMsgSender::ctor (0x63EB10, __stdcall)
    CTriggeredMsgSender();                                      // vftable 0xB045C0
    virtual int ProcessData(CTriggerDataPrototype* pData);      // 2 (0x642990, chunk 110)
    // CTriggeredMsgSender::vf04 (0x63EBC0)
    virtual CTriggeredActor* Clone();                           // 4
    virtual int Initialize();                                   // 5 (0x6427A0, chunk 110)
};

C_ASSERT(FIELD_OFFSET(CTriggeredMsgSender::CTriggerData, m_pMsg) == 0x54);

C_ASSERT(sizeof(CTriggeredMsgSender::CTriggerData) == 0x5C);

C_ASSERT(sizeof(CTriggeredMsgSender) == 0xA0);

// sub_63EC40 (__cdecl, the name by value): the djb2 hash of the name (h = h * 33 + c, start
// 5381, signed chars, 64 bits): the key of the actor maps.
__int64 TriggeredActor_HashName(std::string strName);

// The triggered actors of a game world layer (CGameWorldLayer +0xA4, 0x2C bytes; name ours;
// ctor sub_63ED10, dtor sub_63EE20).
class CTriggeredActorMgr
{
public:
    typedef std::map<__int64, CTriggeredActor*> ActorMap;

    // sub_63EE20 (__stdcall): the members in reverse order (the implicit destructor).
    ~CTriggeredActorMgr() {}

    // sub_63F060 (manager in ebx; Reset): the prototypes and the actors are deleted (deleting
    // destructor; the actors through the folded 0x40B510), both maps emptied. eax: the map
    // head.
    void Clear();                                               // 0x63F060
    // sub_63EE90 (__stdcall; Reset): the prototypes "WaveSpawner", "PortalSpawner" and
    // "MsgSender" (a failed operator new inserts NULL) into the map +0x20 by the name hash.
    void RegisterPrototypes();                                  // 0x63EE90
    // sub_63F1A0 (manager in eax; CGameWorldLayer::vf04 / vf05): Clear, RegisterPrototypes.
    void Reset();                                               // 0x63F1A0
    // sub_63F2E0 (__stdcall manager, command; CGameWorld_Chins_Floor5 / 6::vf47, sub_419900,
    // sub_67C800): a NULL command is asserted, then queued anyway.
    void PushCommand(TriggeredActorCommand* pCommand);          // 0x63F2E0
    // sub_63F650 (__stdcall manager, trigger name, actor name; sub_63F300): the actor of the
    // hash of the actor name (copied) gets Trigger with the trigger name; a NULL actor entry is
    // asserted. eax: leftovers (the caller ignores it).
    void Trigger(const std::string& strTrigger, const std::string& strActor); // 0x63F650
    // sub_63F1B0 (__stdcall manager, value, type name, actor name; CGameWorld_Chins_Floor5 /
    // 6::vf47, sub_419900, sub_67C800): a copy (slot 4) of the prototype of the type name
    // (NULL without one; a NULL copy is asserted, NULL), its +90 the value, its type name and
    // name set, then into the actor map by the name hash (an existing key keeps its entry).
    CTriggeredActor* CreateActor(DWORD dwValue, const char* pszType,
                                 const char* pszName);  // 0x63F1B0
    // sub_63F300 (manager in ecx; CGameWorldLayer::vf06): the queued commands are handed to
    // Trigger (a NULL command is asserted and ends the update) and deleted; then every actor
    // in a queue copy of the map (a NULL actor is asserted and ends the update): a new one is
    // set up (slot 5; a failure is asserted and gives state 4), its data processed
    // (ProcessQueue), its queued commands moved to the manager's queue; the first actor that
    // is done (slot 3) leaves the map and is deleted (asserted when its name hash is not in
    // the map), which ends the update.
    void Update();                                                          // 0x63F300

public:
    std::deque<TriggeredActorCommand*> m_queueCommand;          // +00
    ActorMap                    m_mapActor;                     // +14 by name hash
    ActorMap                    m_mapPrototype;                 // +20 by name hash
};

C_ASSERT(FIELD_OFFSET(CTriggeredActorMgr, m_mapActor) == 0x14);

C_ASSERT(FIELD_OFFSET(CTriggeredActorMgr, m_mapPrototype) == 0x20);

C_ASSERT(sizeof(CTriggeredActorMgr) == 0x2C);

// sub_641F40: TriggeredActorStep::FindParam.

// FlagWorld.h: the flag world event of the game server (CFlagWorldManager 0xD6A9F4, its matches
// and the FLAG_WORLD_EVENT_HANDLERS). The shard manager (SR_ShardManager CFlagWorldMgr) collects
// the participants (0x74B0), asks for their levels (0x74B7) and opens one layer of the flag world
// per match (0x34B1 kind 6); the game server keeps a CFlagWorldMatch per world / layer.

class CByteStream;

struct GOBJ_PLACE;              // GObj.h
class CGObj;

class CGObjChar;

class CGObjPC;

class CMsg;

struct RefSkill;

// ---------------------------------------------------------------------------------------------
// The per team data of a match (CFlagWorldMatch +0x44, 0x18 bytes; all 0 after the ctor).

struct FlagWorldTeamSpot
{
    // sub_6445A0 (team in eax, spot in esi; chunk 110's match set-up): every member 0, then
    // for team 0 / 1 / 2 the flag world region 0x8009 and the spot (992, 0, -340) /
    // (1578, 0, 202) / (339, 0, 198); another team asserts. Returns the spot.
    FlagWorldTeamSpot* SetForTeam(int nTeam);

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
    // sub_644590 (match in eax, team in edx, object in ecx; chunk 110): the object of the team.
    // Returns the match.
    CFlagWorldMatch* SetTeamObject(int nTeam, CGObj* pObj)
    {
        m_apTeamObj[nTeam] = pObj;
        return this;
    }
    // sub_644A80 (object in eax, match pushed; chunks 108 / 121): a player's JID leaves the map
    // +0x28 (find, then erase). eax: the erase's or the check's leftover; the callers ignore it.
    void RemovePlayer(CGObj* pObj);
    // sub_644800 (match in eax, JID pushed; the 0x34B1 kind 7): the JID goes to the member list;
    // asserted when it is there already.
    void AddMember(DWORD dwJID);
    // sub_644880 (match in eax, JID in ebx; the 0x34B1 kind 11): the JID leaves the member list.
    void RemoveMember(DWORD dwJID);
    // sub_6448E0 (JID in eax, team in cl, match pushed; the 0x34B1 kind 8): the team of the JID
    // (insert, an existing entry stays). eax: the insert's; the caller ignores it.
    void SetTeamOfJID(DWORD dwJID, BYTE byTeam);
    // sub_644980 (match in eax, player in edi; CFlagWorldManager::OnResurrect): a player in the
    // match's world / layer without a respawn entry (m_map28) gets one (GetTickCount() + 30000)
    // and 0x34B1 {0xFF, 0x0D}. eax: a leftover (the caller ignores it).
    void OnMemberResurrect(CGObj* pObj);
    // sub_644910 (match in eax, JID pushed; sub_645B70, the flag world handlers): the team of
    // the JID, 0xFF without one. The binary returns al.
    BYTE GetTeamOfJID(DWORD dwJID);
    // sub_644970 (match in eax, JID in ecx; sub_647D40): the JID of the player that holds the
    // flag (+0x90). Returns the match.
    CFlagWorldMatch* SetHolderJID(DWORD dwJID);
    // sub_644690 (__stdcall match, the string returned by value; sub_646510): the code name of
    // the event monster of the level class m_by8C: 0 / 1 MOB_EV_BEAR_25, 2 MOB_EV_FOX_45, 3
    // MOB_EV_RAVEN_60, 4 MOB_EV_PENGUIN_75, 5 MOB_EV_KANGAROO_85, 6 MOB_EV_JINN_95; another
    // value asserts and gives MOB_EV_BEAR_25.
    std::string GetEventMonsterCodeName() const;                            // 0x644690

    DWORD GetWorldLayer() const { return MAKELONG(m_wWorldID, m_wLayerID); }

public:
    std::vector<DWORD>      m_vecScore;     // +00 two entries (one per team)
    std::list<DWORD>        m_listMember;   // +10 JIDs
    TeamByJIDMap            m_mapTeam;      // +1C JID -> team
    std::map<DWORD, DWORD>  m_map28;        // +28 JID -> respawn tick (OnMemberResurrect)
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
    // sub_646A70 (manager in edi; chunks 110 / 121): while m_bEntryOpen is set, 0x74B0 {9} to
    // the shard manager and the flag cleared.
    void CloseEntry();
    // sub_646A20 (manager in edi; FLAG_WORLD_EVENT_HANDLERS::OnUpdate_OnPlayStarted::vf01):
    // unless m_bEntryOpen is 1, 0x74B0 {8} to the shard manager and the flag set
    // (TJ_PenaltyKeeper.cpp by the address).
    void OpenEntry();                                                       // 0x646A20
    // Chunk 93: the 0x34B1 kinds of OnMsg34B1 (each sends 0x34B1 {kind} to every game world,
    // CGameWorldMgr::Broadcast with the game world manager asserted; eax: the broadcast's, the
    // caller ignores it).
    // sub_645450 (manager in eax; kind 2): m_dwLastTick 0, {2}.
    void OnMsgKind2();                                                      // 0x645450
    // sub_645EA0 (manager in esi; kind 4): m_dwState 1, m_dwTickBase GetTickCount(), {4}.
    void OnStarted();                                                       // 0x645EA0
    // sub_645F10 (__stdcall manager; kind 5): m_bEntryOpen 0, m_dwState 0, {5}; for every match
    // whose world and layer exist, every object of the layer gets slot 183 (LeaveWorldReq) and
    // the match is deleted (a match without its world or layer is not deleted: BUG(GS-3050)),
    // then the match map is emptied. 1.
    int OnFinished();                                                       // 0x645F10
    // Chunk 95: the flag world schedule jobs.
    // sub_6484E0 (__fastcall entry state, manager; CGameSJ_FlagWorldParticipation::vf05): the
    // entry state m_bEntryOpen takes the job's m_dw74, then OnMsgKind2. eax: its result.
    void BeginParticipation(DWORD dwEntryOpen);                             // 0x6484E0
    // sub_6484F0 (manager in eax; CGameSJ_FlagWorldParticipation::vf07): the participant list
    // emptied, then 0x34B1 {3} to every game world (SendKindToWorlds).
    void EndParticipation();                                                // 0x6484F0
    // sub_648550 (kind pushed; the flag world jobs, which assert the manager first): 0x34B1
    // {byKind} to every game world (CGameWorldMgr::Broadcast; the world manager asserted).
    static void SendKindToWorlds(BYTE byKind);                              // 0x648550
    // sub_6485A0 (__stdcall manager; CGameSJ_FlagWorld::vf07): the same code as OnFinished
    // (sub_645F10) in a second copy. The binary returns 1.
    void FinishFlagWorld();                                                 // 0x6485A0
    // sub_646AC0 (no object; kind 8): {8, WORD the world ID of "INS_EVENT_RANDOMMATCH"} (the
    // reference asserted, then read).
    static void SendRandomMatchWorld();                                     // 0x646AC0
    // sub_6447A0 (the place returned by value, flag pushed; sub_646510): the spawn place of the
    // event monsters: region 0x8009, (1314, 0, 255) for 0, (607, 0, 200) otherwise.
    static GOBJ_PLACE GetEventMonsterPlace(int nSecond);                    // 0x6447A0
    // GetTickCount_wrap_11 (0x648230, manager in esi; chunks 110 / 121): TRUE once the tick
    // minus 10000 minus m_dwTickBase is more than 10000 ms past m_dwLastTick (which then takes
    // that value); FALSE otherwise.
    BOOL IsIntervalElapsed();
    // FLAG_WORLD_EVENT_HANDLERS::OnUpdate_FlagChecker::GetField_0x54 (0x648260, manager in eax;
    // IDA's name is wrong): m_dwLastTick.
    DWORD GetLastTick() const { return m_dwLastTick; }
    // sub_648220 (world / layer in eax, manager in edi; chunk 93): the map has the world / layer.
    BOOL HasWorld(const DWORD* pdwWorldLayer);
    // sub_6460C0 (__stdcall manager, world / layer, zone; FLAG_WORLD_EVENT_HANDLERS::
    // OnEventZoneEntered): the index of the gate position whose first DWORD is the zone's,
    // counted from the back (the size when there is none), picks the score of the match of the
    // world / layer (m_vecScore, checked: an index past it throws out_of_range); 0 without a
    // match.
    DWORD GetGateTeamScore(const DWORD* pdwWorldLayer, const DWORD* pdwZone);
    // sub_648030 (player in esi, manager pushed; FLAG_WORLD_EVENT_HANDLERS::OnResurrectMyChar):
    // a player gets the respawn wait of the match of his world / layer (CFlagWorldMatch::
    // OnMemberResurrect); nothing without one.
    void OnResurrect(CGObj* pObj);
    // sub_648080 (player in eax, manager in ecx; CGameWorld_Flag::OnPCLeave): a player leaving
    // the flag world drops the flag (OnPlayerDead, ReleaseFlag) and leaves the team map of the
    // match of his world / layer (CFlagWorldMatch::RemovePlayer). eax: a leftover (ignored).
    void OnPlayerLeave(CGObj* pObj);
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
    // sub_646230 (code name in edx, place in edi, world key and radius pushed; the flag world
    // handlers OnDead_Monster_Key / OnPlayerDead, which assert the manager first): a monster of
    // the code name within fRadius of the place, as CGameWorldMgr::SpawnMonsterAt with the flags
    // and the AI of the reference's byte +0x89 (the AI not checked). NULL (asserted) for an
    // unknown code name or world, NULL for a place outside a loaded region or without a cell
    // (the place's cell is resolved in place).
    static CGObj* SpawnMonsterAt(const char* pszCodeName, GOBJ_PLACE* pPlace,
                                 const WORD* pwWorldKey, float fRadius);        // 0x646230
    // sub_647D40 (world / layer in eax; manager, JID pushed; chunk 95): the flag holder of the
    // match changes to dwJID. 0: the old holder (online) loses the flag buff of his team (EndBuff
    // of m_pFlagSkill<team>'s ID, m_dwC4 0) and slot 342 (0). A new holder (online, not the old
    // one) gets the buff of his team (UseSkill; m_dwC4 the tick) and every player of the team map
    // in the match's world / layer gets 0x34B1 {0xFF, 9, the holder's name} (his team) or
    // {0xFF, 10}; then slot 342 (0). A team above 1, no skill or a failed buff is logged and
    // asserted (the holder stays). A missing match is asserted. eax: leftovers (void here).
    void SetFlagHolder(const DWORD* pdwWorldLayer, DWORD dwJID);               // 0x647D40
    // sub_6470A0 (manager in eax, flag NPC in ebx, player in esi; FLAG_WORLD_EVENT_HANDLERS::
    // OnSelectObj, chunk 110): a player selecting the flag NPC: when the region manager's move
    // check from the NPC to the player gives 1 the player gets 0x34B1 {0xFF, 0x18}; else the
    // NPC dies (slot 124: 3, 0xFF, 0.0), the player becomes the holder (SetFlagHolder) and gets
    // slot 426. A missing match is asserted. eax: leftovers (void here).
    void TakeFlagNPC(CGObj* pNPC, CGObj* pPC);                                  // 0x6470A0
    // sub_6471D0 (player in eax, manager in ecx; FLAG_WORLD_EVENT_HANDLERS::OnDead): when the
    // dead player holds the flag of his match, the flag NPC NPC_EVENT_FLAGWAR_FLAG appears at
    // his place (asserted and stopped when it does not), the holder is cleared (SetFlagHolder
    // 0), the three team states reset ({.., 1, 0, 0}) and every player of the team map in the
    // match's world / layer gets 0x34B1 {0xFF, 0x0F}. st0: a leftover (void here).
    void OnPlayerDead(CGObj* pObj);                                             // 0x6471D0
    // sub_646EA0 (manager in eax, player in ebx; chunk 75; a FLAG_WORLD_EVENT_HANDLERS::OnSelectObj
    // helper): the team of the player in the match of his world / layer scores (m_vecScore[team]
    // 1); then 0x34B1 {0xFF, 0x0B, the first DWORD of the gate position counted from the back by
    // the team (0 when there is none), the team, the player's name} to every player of the
    // match's team map who is in the match's world / layer. BUG(GS-2693): a missing match is
    // only asserted, then read (crash). eax: a leftover (the callers ignore it).
    void OnGateSelected(CGObj* pObj);
    // sub_6473B0 (player in ebx, manager pushed; chunk 75): for a player in a match without a
    // flag holder (m_dwHolderJID 0), every team state with m_dw0C set whose m_dw08 is 0 or the
    // player's JID is reset (m_dw04 1, m_dw08 0, m_dw0C 0); then the player's slots 342 (0) and
    // 426.
    void ReleaseFlag(CGObj* pObj);
    // sub_647460 (flag object in eax, manager and player pushed; chunk 110's selection of a
    // flag NPC while the match has no holder): the flag of the team whose object (m_apTeamObj,
    // same game ID) the player selected. Team object 1 needs a player of team 1, team object 2
    // one of team 0; no team object asserts and goes on with m_aState[3] (BUG(GS-2711)). With a
    // state whose m_dw00 is 0: a running take (m_dw0C) sends 0x34B1 {0xFF, 0x12} to the player;
    // a player within 15 of the flag takes it (every object of his layer gets 0x34B1 {0x0A, the
    // player's game ID}; m_dw0C tick + 5000, m_dw04 1, m_dw08 the JID; slots 342 (1) and 426);
    // a player farther away gets the move command 0x7021 to 10 from the flag on the line to him.
    // The binary returns al (a leftover); the caller ignores it.
    void TakeFlag(CGObj* pFlag, CGObj* pObj);
    // sub_647880 (flag object in eax, manager and player pushed; chunk 110, the holder selects
    // a flag NPC): as TakeFlag for the holder of the match (m_dwHolderJID), but team object 0
    // returns, team object 1 needs team 0 and 2 team 1, the state needs m_dw00 1, the busy
    // message is {0xFF, 0x13} and the state is reset (m_dw04 0, m_dw08 0) instead of taken.
    // BUG(GS-2710): every 0x34B1 {0x0A} to the layer is released once more after the send.
    void ReturnFlag(CGObj* pFlag, CGObj* pObj);

public:
    DWORD                       m_dwState;          // +00
    DWORD                       m_bEntryOpen;       // +04 0 after the ctor; CloseEntry clears it
    MatchMap                    m_mapMatch;         // +08 (the ctor builds it at 0xD15950)
    WORD                        m_wRegionID;        // +30 0x8009, the region of the flag world
    std::list<DWORD>            m_listParticipant;  // +34 JIDs
    std::vector<const BYTE*>    m_vecGatePos;       // +40 the gate structure positions (entries
                                                    //     of the reference map +0xD0)
    DWORD                       m_dwTickBase;       // +50 -1
    DWORD                       m_dwLastTick;       // +54
    const RefSkill*             m_pFlagSkill1;      // +58
    const RefSkill*             m_pFlagSkill2;      // +5C
    CDateTime                   m_dt60;             // +60 not built by the ctor (zero as a
                                                    //     static object); OnDead logs its time

public:
    // Former free functions (R4b2, CFlagWorldManager placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own. The static ones
    // take no CFlagWorldManager.
    // sub_645740 (out in eax, team in cl; FLAG_WORLD_EVENT_HANDLERS::OnUpdate_FlagChecker::vf01,
    // sub_6454B0): the start position of the team: team 0 (2104, 0, -8), team 1 (-183, 0, 5),
    // otherwise (0, 0, 0). Returns pfPos.
    static Vector3* GetTeamPosition(Vector3* pPos, BYTE byTeam); // 0x645740
};

C_ASSERT(FIELD_OFFSET(CFlagWorldManager, m_mapMatch) == 0x08);

C_ASSERT(FIELD_OFFSET(CFlagWorldManager, m_wRegionID) == 0x30);

C_ASSERT(FIELD_OFFSET(CFlagWorldManager, m_listParticipant) == 0x34);

C_ASSERT(FIELD_OFFSET(CFlagWorldManager, m_vecGatePos) == 0x40);

C_ASSERT(FIELD_OFFSET(CFlagWorldManager, m_pFlagSkill1) == 0x58);

C_ASSERT(FIELD_OFFSET(CFlagWorldManager, m_dt60) == 0x60);

C_ASSERT(sizeof(CFlagWorldManager) == 0x88);

