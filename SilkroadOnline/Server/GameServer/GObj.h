#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "BSLib/thread/ServiceObject.h"
#include "ServerCommon/GameWorldCommon.h"
#include "GameServer/GameInstance.h"

class CByteStream;
class CCharInstanceGameWorldData;
class CEventArg;
class CEVENTHandler;                        // GObjMob.h
class CGameReferenceData;
class CGameWorld;
class CGameWorldLayer;
class CGObj;
class CGObjChar;
class CGObjEventHandler;                    // GObjEventHandler.h
class CGuild;
class CInstanceObj;
class CMsg;
class CSiegeFortress;
struct RefTeleLink;
struct RefTeleportRow;

// GObj.cpp: the game object interface (IGObj), the game object (CGObj) and the non-virtual
// helpers. Game_FindObjectByID / Game_FindPCByJID / Game_FindPCByCharID (GameServerExtern.h),
// Game_FindPCByName (GameWorldExtern.h), Game_RemoveObject (OpenMarket.h),
// GObjFactory_CreateNPC (GameExtern.h) and GObj_SendToRegion (FleaMarket.h) are defined in
// GObj.cpp as well.

// slot 5 (GetWorldID): the game world and the layer of the object (the DWORD +0x78), written to
// the 4-byte buffer (the first WORD is looked up as a game world ID).
struct GOBJ_POSITION
{
    WORD    wGameWorldID;   // +0
    WORD    wRegionID;      // +2
};

// The place of an object (+0x7C, 0x18 bytes; sub_4115D0 copies it).
struct GOBJ_PLACE
{
    DWORD   dw00;           // +00
    DWORD   dw04;           // +04
    WORD    wRegionID;      // +08 (x in the low byte, y in the high byte)
    WORD    w0A;            // +0A
    float   x;              // +0C
    float   y;              // +10
    float   z;              // +14
};
C_ASSERT(sizeof(GOBJ_PLACE) == 0x18);

// ---------------------------------------------------------------------------------------------
// The links of event handlers to their handler tables (0xC bytes, a std::multimap keyed by the
// table): CEventHandlers::m_mapLink, the list of a handler (CEVENTHandler::m_pList) and the
// lists of the quests. Its destructor first takes every handler out of its table.

class CEventHandlers;

class CEventHandlerLinks : public std::multimap<CEventHandlers*, CEVENTHandler*>
{
public:
    // sub_63CD60 (__stdcall list; ~CEventHandlers, the quests): RemoveAll, then the tree.
    ~CEventHandlerLinks();

    // sub_63C4A0 (list in eax; CEventHandlers::Clear 0x63CF70, the destructor): every link
    // switches its handler off in its table (RemoveHandler without unlink; a link without
    // table or handler asserts) and is erased; then the (empty) tree is cleared. eax is the
    // head node; no caller reads it.
    void RemoveAll();
    // sub_63C360 (__thiscall list; handler, bRemove; CEVENTHandler::Unlink (sub_63CCB0, chunk 30),
    // CEventHandlers::RemoveHandler): the first link of the handler leaves the list (with
    // bRemove after RemoveHandler on its table); a link without table or handler asserts and is
    // skipped. eax: the erase result, or the end of the list; the callers ignore it.
    void Unlink(CEVENTHandler* pHandler, BYTE bRemove);
    // sub_63C400 (list in ebx; the quests' OnAbortQuest): the first link of a kind 0 handler of
    // event 12 is removed from its table (RemoveHandler without unlink) and leaves the list.
    void UnlinkEvent12();
};

C_ASSERT(sizeof(CEventHandlerLinks) == 0xC);

// ---------------------------------------------------------------------------------------------
// Provided by GS88: CEventHandlers (vftable 0xB04578, 0x34 bytes), the event handlers of a game
// object (+0x40) and of a game world layer (+0x34). Kind 0 is fired before, kind 2 after an
// action; the events used here: 3 (enter world), 4 (leave world).

class CEventHandlers
{
public:
    // The handlers of one kind by event (sub_63D750 / sub_63DA70 insert without a duplicate
    // check) and the links of the handlers to their handler tables (the list of a handler,
    // CEVENTHandler::m_pList; sub_63C330 / sub_63C820 insert, keyed by the table).
    typedef std::multimap<int, CEVENTHandler*>              HandlerMap;
    typedef CEventHandlerLinks                              LinkMap;

    // sub_63CE10 (__stdcall)
    CEventHandlers();
    // sub_63CEF0 (scalar deleting 0x63CE80)
    virtual ~CEventHandlers();

    // sub_63D4A0 (kind in eax; handlers, event pushed): TRUE when the event is not fired.
    BOOL IsEventBlocked(int nKind, int nEvent);
    // sub_63D450 (kind in eax, handlers in ecx, event pushed; through sub_63E5D0): TRUE when
    // no handler of the kind is registered for the event.
    BOOL HasNoHandler(int nKind, int nEvent);
    // sub_63E5D0 (handlers in ecx, event in eax, kind pushed; sub_63D4A0 with the global
    // handlers): HasNoHandler with the registers swapped.
    BOOL HasNoHandlerOfEvent(int nEvent, int nKind);
    // sub_63D190 (handlers in ecx): fires the event with the argument; 3: a handler took it
    // (CGObjChar slot 309).
    int Fire(int nKind, int nEvent, CEventArg* pArg);
    // sub_63E560 (argument in eax, kind in edx, event in ecx; handlers pushed; the quest
    // manager, the player's quest manager): Fire; a result above 3 asserts. The result.
    int FireChecked(int nKind, int nEvent, CEventArg* pArg);
    // sub_63CF70 (handlers in eax): drops every handler (CGObj slot 214).
    void Clear();
    // sub_63D070 (kind in eax, event in ecx, handler in edi; handlers, list pushed; the game
    // worlds, the monsters, the quests): the handler gets its kind, event and table, joins the
    // event and is linked in pList (NULL: the table's own m_mapLink). eax 0.
    int AddHandler(int nKind, int nEvent, CEVENTHandler* pHandler, LinkMap* pList);
    // sub_63D0D0 (__stdcall handlers, handler, bUnlink; the quests' OnLeaveWorld, sub_63C360 /
    // sub_63C400): with bUnlink the handler first leaves its list (no removal there); the
    // handler is switched off (+0x20 0) where a map holds it: 0, else 2. It stays in the map.
    int RemoveHandler(CEVENTHandler* pHandler, BYTE bUnlink);

public:
    HandlerMap          m_amapHandler[3];   // +04 kind 0 (before), 1, 2 (after)
    LinkMap             m_mapLink;          // +28
};

C_ASSERT(FIELD_OFFSET(CEventHandlers, m_mapLink) == 0x28);
C_ASSERT(sizeof(CEventHandlers) == 0x34);

// ---------------------------------------------------------------------------------------------
// GameWorldContextEX of the game server (vftable 0xAE8104, 0x68 bytes; ctor 0x4840D0, dtor
// 0x4841B0, scalar deleting 0x484190): the position of a game object (CGObj +0x74), the game
// world and the layer it is in, and the _CharInstanceWorldData records of a player. The
// SR_ShardManager class of the same name (ShardManager/User.h) is another one.

class GameWorldContextEX : public GameWorldContext
{
public:
    // 0x4840D0 (__stdcall)
    GameWorldContextEX();
    // 0x4841B0: Clear, then the members.
    virtual ~GameWorldContextEX();

    // sub_484240 (context in esi): no world, layer and controller, the records released,
    // place 0 (the world / layer DWORD and +0C stay).
    void Clear();
    // sub_484290 (context in ebx; CGObjPC::vf212): takes the records of the list; an activated
    // record whose layer is open becomes the active one.
    void AddInstanceData(std::list<CCharInstanceGameWorldData*>* pList);
    // sub_484300 (__fastcall; CGObjPC::vf320): the position into the active record (dirty group
    // 3), its UPDATE statement appended to the list.
    void CollectSaveQuery(std::list<std::string>* pList);
    // sub_4844B0 (context in edx, world ID in ebx): the record of the world, NULL without one.
    CCharInstanceGameWorldData* FindInstanceData(const WORD* pwWorldID);
    // sub_484500 (__stdcall; CWicket::vf08): releases the record of the world; FALSE without
    // one.
    BOOL RemoveInstanceData(const WORD* pwWorldID);
    // sub_484610 (__stdcall): every record back to the _CharInstanceWorldData table.
    void ReleaseInstanceData();
    // sub_484710 (context in eax): the record entered last (LastEnterTime), NULL without one.
    CCharInstanceGameWorldData* FindLastEnteredInstanceData();

public:
    CGameWorld*                                 m_pGameWorld;       // +24 slot 172
    CGameWorldLayer*                            m_pLayer;           // +28 slot 172
    std::vector<CCharInstanceGameWorldData*>    m_vecInstanceData;  // +2C
    CCharInstanceGameWorldData*                 m_pActiveData;      // +3C
    GameWorldContext                            m_Context40;        // +40
    void*                                       m_pController;      // +64 slot 172
};

C_ASSERT(FIELD_OFFSET(GameWorldContextEX, m_vecInstanceData) == 0x2C);
C_ASSERT(FIELD_OFFSET(GameWorldContextEX, m_Context40) == 0x40);
C_ASSERT(sizeof(GameWorldContextEX) == 0x68);

// The objects of a game world layer (+8, CGObj slot 152): game ID -> object.
typedef std::map<DWORD, CGObj*> GObjUserMap;

// ---------------------------------------------------------------------------------------------
// IGObj (vftable 0xAE78F4, 211 slots): the interface of every game object. The names are the
// ones of the log strings of its stubs; slots without a log string have neutral names. Every
// stub logs "## Illegal ##  IGObj::<name> Entered! TypeID: %u" with slot 4 and asserts (IGObj.cpp,
// 0x57D480 ..). Slot 0 is pure, slot 48 (0x559C70) returns 0.

class IGObj
{
public:
    virtual void Reset() = 0;                               // 0
    virtual DWORD GetRefObjID();                            // 1
    virtual DWORD GetJID();                                 // 2
    virtual DWORD GetGameID();                              // 3
    virtual WORD GetTypeID();                               // 4
    virtual GOBJ_POSITION* GetWorldID(GOBJ_POSITION* pOut); // 5
    virtual BOOL IsChar();                                  // 6
    virtual BOOL IsPC();                                    // 7
    virtual BOOL IsNPC();                                   // 8
    virtual BOOL IsNPCNPC();                                // 9
    virtual BOOL IsMonster();                               // 10
    virtual BOOL IsCOS();                                   // 11
    virtual BOOL IsCart();                                  // 12
    virtual BOOL IsVehicle();                               // 13
    virtual BOOL IsPet();                                   // 14
    virtual BOOL IsMercenary();                             // 15
    virtual BOOL IsAttackableCOS();                         // 16
    virtual BOOL IsStruct();                                // 17
    virtual BOOL IsItem();                                  // 18
    virtual BOOL IsExpendables();                           // 19
    virtual BOOL IsContainerItem();                         // 20
    virtual BOOL IsContainerSummonerItem();                 // 21
    virtual BOOL IsSpecialty();                             // 22
    virtual BOOL IsPotion();                                // 23
    virtual BOOL IsScroll();                                // 24
    virtual BOOL IsBullet();                                // 25
    virtual BOOL IsArrow();                                 // 26
    virtual BOOL IsBolt();                                  // 27
    virtual BOOL IsHPPotion();                              // 28
    virtual BOOL IsMPPotion();                              // 29
    virtual BOOL IsElixir();                                // 30
    virtual BOOL IsGold();                                  // 31
    virtual BOOL IsTownPortal();                            // 32
    virtual BOOL IsEquip();                                 // 33
    virtual BOOL IsWeapon();                                // 34
    virtual BOOL IsShield();                                // 35
    virtual BOOL IsAccessory();                             // 36
    virtual BOOL IsTeleportGate();                          // 37
    virtual BOOL IsRobe();                                  // 38
    virtual BOOL IsArmor();                                 // 39
    virtual BOOL IsBow();                                   // 40
    virtual BOOL IsCrossBow();                              // 41
    virtual BOOL IsSummonScroll();                          // 42
    virtual BOOL IsReinforceRecipe();                       // 43
    virtual BOOL IsReinforceProbUP();                       // 44
    virtual BOOL IsFreeBattleEquip();                       // 45
    virtual BOOL IsQuest_n_EventItem();                     // 46
    virtual BOOL IsCashItem();                              // 47
    virtual int IsSkillObject() { return 0; }               // 48 0x559c70 in both tables
    virtual int CanTrade();                                 // 49
    virtual int CanSell();                                  // 50
    virtual int CanBorrow();                                // 51
    virtual int CanDrop();                                  // 52
    virtual int CanPick();                                  // 53
    virtual int CanRepair();                                // 54
    virtual int CanRevive();                                // 55
    virtual int CanUse();                                   // 56
    virtual int CanThrow();                                 // 57
    virtual const char* GetCodeName();                      // 58
    virtual const char* GetCharName();                      // 59
    virtual const char* GetNickName();                      // 60
    virtual int GetPosInfo(void* pOut);                     // 61
    virtual BYTE GetLifeState();                            // 62
    virtual BYTE GetMotionState();                          // 63
    virtual BYTE GetBodyMode();                             // 64
    virtual float GetParam(WORD wParam);                    // 65
    virtual int GetCurHP();                                 // 66
    virtual int GetCurMP();                                 // 67
    virtual int GetMaxHP();                                 // 68 IGObj log string: GetCurHP
    virtual int GetMaxMP();                                 // 69 IGObj log string: GetCurMP
    virtual BYTE IsTargeting();                             // 70
    virtual BYTE GetJobState();                             // 71
    virtual BYTE GetTeleportState();                        // 72
    virtual BYTE GetLevel();                                // 73
    virtual BYTE GetMaxLevel();                             // 74
    virtual BYTE GetMonsterClass();                         // 75
    virtual int GetPartyInfo(DWORD dwArg1);                 // 76
    virtual int AttachCustomTeleportCapability(DWORD dwArg1); // 77
    virtual void* RegisterEventHandler(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 78
    virtual int UnregisterEventHandler(DWORD dwArg1);       // 79
    virtual int RaiseEvent(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4); // 80
    // 81 second RaiseEvent of the log strings
    virtual int RaiseEvent2(int nEvent, int nArg2, void* pParam);
    virtual int SetEventResult(DWORD dwArg1);               // 82
    virtual void* RaiseEventSingle(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 83
    // 84
    virtual int ShowMenu(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4, DWORD dwArg5,
                         DWORD dwArg6, DWORD dwArg7, DWORD dwArg8);
    virtual void TerminateMenu();                           // 85
    virtual int GetMenuContext();                           // 86
    virtual void OutputChatMsg(const char* pszFormat, ...); // 87
    virtual BOOL SetCharName(const char* pszName);          // 88
    virtual int AddAvailableInteraction(DWORD dwArg1);      // 89
    virtual int CompareGold(DWORD dwArg1);                  // 90
    virtual BOOL OffsetGold(__int64 nAmount, int nReason, int nArg3, int nArg4); // 91
    // 92
    virtual BOOL OffsetExpPoint(int nArg1, DWORD dwValue, int nArg3, int nArg4, int nArg5,
                                int nArg6);
    virtual BOOL OffsetSkillPoint(DWORD dwArg1, DWORD dwArg2); // 93
    virtual BOOL GetGuildName(std::string* pstrName);       // 94
    virtual int GetPCGuildMemberAverageLevel();             // 95
    virtual int GetPCGuildMemberHighestLevel();             // 96
    virtual int GetQuestData(DWORD dwArg1);                 // 97
    virtual int PrepareQuestData(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 98
    virtual int PrepareClosedQuestData(DWORD dwArg1);       // 99
    virtual int SaveClearQuestNow(DWORD dwArg1);            // 100
    virtual BYTE GetQuestStatus(DWORD dwArg1);              // 101
    virtual BYTE GetQuestStatusByName(DWORD dwArg1);        // 102
    virtual BOOL UpdateQuestStatus(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4); // 103
    virtual BOOL SaveQuestNow(DWORD dwArg1);                // 104
    virtual WORD GetQuestAchievementCount(DWORD dwArg1);    // 105
    virtual int GetQuestEndDate(DWORD dwArg1, DWORD dwArg2); // 106
    virtual WORD GetQuestAchievementCountByName(DWORD dwArg1); // 107
    virtual BOOL AddQuestAchievementCount(DWORD dwArg1);    // 108
    virtual BOOL SetQuestAchievementCount(DWORD dwArg1, DWORD dwArg2); // 109
    virtual BYTE GetRecvQuestCount();                       // 110
    // 111
    virtual BOOL UpdateQuestContentsString(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4,
                                           DWORD dwArg5, DWORD dwArg6, DWORD dwArg7, DWORD dwArg8,
                                           DWORD dwArg9);
    virtual BOOL UpdateQuestStartDataAll(DWORD dwArg1);     // 112
    // 113
    virtual BOOL UpdateQuestTimeLimit(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4);
    virtual BOOL UpdateQuestNpcID(DWORD dwArg1, DWORD dwArg2); // 114
    virtual BOOL SendQuestEventMessage(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 115
    virtual BOOL SendQuestNpcChat(DWORD dwArg1, DWORD dwArg2); // 116
    virtual BOOL SendQuestStartTimeBar(DWORD dwArg1, DWORD dwArg2); // 117
    virtual BOOL SendQuestCatchMobResult(DWORD dwArg1, DWORD dwArg2); // 118
    virtual int IsCatchMob(DWORD dwArg1);                   // 119
    virtual int DeleteMobForCatchQuest(DWORD dwArg1, DWORD dwArg2); // 120
    virtual int SpawnCatchCOSForCatchQuest(DWORD dwArg1, DWORD dwArg2); // 121
    virtual int SearchHaveCatchMob(DWORD dwArg1);           // 122
    virtual BOOL DeleteCatchCOS(DWORD dwArg1);              // 123
    virtual BYTE SetLifeState(BYTE byState, BYTE byArg2, float fTime); // 124
    virtual void SetChangeObjActiveState();                 // 125
    virtual BOOL SetInsDungeonInfo(DWORD dwArg1, DWORD dwArg2); // 126
    virtual int GetInsDungeonInfo(DWORD dwArg1);            // 127
    virtual BOOL SetEventResultInfo(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 128
    virtual BYTE GetEventResultInfo(DWORD dwArg1, DWORD dwArg2); // 129
    virtual int Zoe(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4); // 130
    virtual int GetVolatileQuestData(DWORD dwArg1);         // 131
    virtual int GetVolatileEventData(DWORD dwArg1);         // 132
    // 133
    virtual int RegisterSpot_Object(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4,
                                    DWORD dwArg5);
    // 134
    virtual int RegisterSpot_Position(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4,
                                      DWORD dwArg5, DWORD dwArg6, DWORD dwArg7);
    virtual BOOL UnregisterSpot(DWORD dwArg1);              // 135
    virtual BOOL UnregisterSpotByQuest(DWORD dwArg1);       // 136
    // 137
    virtual int InquireSameItem(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4,
                                DWORD dwArg5);
    virtual BYTE FindEmptySlotNum(DWORD dwArg1, DWORD dwArg2); // 138
    // 139
    virtual int AddItem_EXT(int nArg1, const char* pszCodeName, int nCount, DWORD* pdwResult,
                            int nArg5, int nArg6, int nArg7, int nArg8, int nArg9, int nArg10,
                            int nArg11, int nArg12);
    // 140
    virtual int DelItem_EXT(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4, DWORD dwArg5,
                            DWORD dwArg6);
    virtual int MutateItemAt(DWORD dwArg1, DWORD dwArg2);   // 141
    virtual int CompareMyAndGuildMaster();                  // 142
    virtual BOOL QB_ForceBlockOperation(DWORD dwArg1);      // 143
    virtual BOOL QB_ReleaseBlockedJob(DWORD dwArg1);        // 144
    virtual int QB_IsBlocked(DWORD dwFlag);                 // 145
    virtual BYTE GetCurArmorType(DWORD dwArg1);             // 146
    virtual BYTE GetGender();                               // 147
    virtual void AddDisplayEffect(const char* pszFormat, ...); // 148
    // 149
    virtual int ForceDropItem(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4, DWORD dwArg5,
                              DWORD dwArg6, DWORD dwArg7, DWORD dwArg8);
    virtual int GetWorldLayerData(DWORD dwArg1);            // 150
    virtual int SetWorldLayerData(DWORD dwArg1, DWORD dwArg2); // 151
    virtual GObjUserMap* GetInstanceWorldUsers();           // 152
    virtual void SaveCurPosAsLastTelPosition();             // 153
    virtual BOOL GetEquipedWeaponType(DWORD dwArg1, DWORD dwArg2); // 154
    virtual void RefreshEventGuideData();                   // 155
    virtual BOOL SetAvailableInteractionPerGObj(DWORD dwArg1); // 156
    virtual BOOL BackupData(int nArg1, int nArg2);          // 157
    virtual CMsg* AllocMsgForPeer(WORD wOpcode);            // 158
    virtual BOOL SendMsgToPeer(CMsg* pMsg);                 // 159
    virtual BOOL SetTalkMenuTitle(DWORD dwArg1);            // 160
    virtual BOOL RegisterTalkMenuItem(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 161
    virtual int IsFirstTalkMenuEnable();                    // 162
    virtual void ShowFirstTalkMenu();                       // 163
    virtual BOOL EnableTalkMenuItem(DWORD dwArg1, DWORD dwArg2); // 164
    virtual void ResetQuestBlock();                         // 165
    virtual int RegisterNPCInteractionBlock(DWORD dwArg1, DWORD dwArg2); // 166
    virtual int UnregisterNPCInteractionBlock(DWORD dwArg1, DWORD dwArg2); // 167
    virtual int IsInteractionAble(DWORD dwArg1);            // 168
    virtual BOOL ChattingByProxy(DWORD dwArg1);             // 169
    virtual BOOL ChattingByProxyArg(DWORD dwArg1, DWORD dwArg2); // 170
    virtual BOOL SetCharacterState(DWORD dwArg1, DWORD dwArg2); // 171
    // 172
    virtual BOOL EnterWorld(DWORD dwWorldRegion, GOBJ_PLACE place, GOBJ_PLACE place2, float f,
                            DWORD dwFlag);
    virtual WORD ExpandInventory(DWORD dwArg1, DWORD dwArg2); // 173
    virtual WORD ExpandInventory2(DWORD dwArg1);            // 174 second ExpandInventory
    virtual int IsUsingBunusTimeOfGoldTimeItem();           // 175
    virtual int IsPremiumItemPlayState();                   // 176
    virtual int IsQuestByCompositeItem(DWORD dwArg1);       // 177
    virtual int UseQuestByCompositeItem(DWORD dwArg1);      // 178
    virtual BYTE GetRemainCountOfQuestByCompositeItem(DWORD dwArg1); // 179
    virtual BYTE GetMaxCountOfQuestByCompositeItem(DWORD dwArg1); // 180
    virtual CEventHandlers* GetEventHandlers();             // 181
    virtual CEventHandlers* GetWorldLayerEventHandlers();   // 182
    virtual WORD LeaveWorldReq();                           // 183
    virtual int REH_OnTrapped(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 184
    virtual int GetCurSelectedObj();                        // 185
    virtual int IHaveTradeItem();                           // 186
    virtual int IHaveCart();                                // 187
    // 188 IGObj stub, log string GetWorldLayerEventHandlers
    virtual int GetWorldLayerEventHandlers2();
    virtual int IHaveMercenary();                           // 189
    virtual BOOL BanToDefaultWorld(DWORD dwArg1);           // 190
    virtual BOOL ActivateAI(DWORD dwArg1);                  // 191
    virtual BYTE GetMonsterType();                          // 192
    virtual int IsPartySupportMonster();                    // 193
    virtual BOOL ConsumeHpMp(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 194
    virtual int IsChinsTombMonster();                       // 195
    virtual int EnterScriptMode(DWORD dwArg1, DWORD dwArg2); // 196
    virtual BOOL UpdateHwanLevel(DWORD dwArg1);             // 197
    virtual BOOL SetBodyMode(BYTE byArg1, BYTE byArg2, float fArg3, DWORD dwArg4); // 198
    virtual int CountEmptyInventory(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4); // 199
    virtual BOOL EngageBuffSkill(DWORD dwArg1, DWORD dwArg2); // 200
    virtual int PostTempleReputationSetReq(std::string strArg1, DWORD dwArg2); // 201
    virtual int PostTempleReputationCheckReq(std::string strArg1); // 202
    virtual void NotifyClientAPIconStatus();                // 203
    virtual int IsActiveBuff(DWORD dwArg1);                 // 204
    virtual int GetRemainSkillPoint();                      // 205
    virtual int ShowRewardWindow(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4); // 206
    virtual int IsAccomplishedCollectionBook_Theme(DWORD dwArg1); // 207
    virtual int IsAccomplishedCollectionBook_Theme2(DWORD dwArg1); // 208 second of the log name
    virtual int IsRegisteredCollectionBook_Item(DWORD dwArg1, DWORD dwArg2); // 209
    virtual int IsRegisteredCollectionBook_Item2(DWORD dwArg1); // 210 second of the log name
};

C_ASSERT(sizeof(IGObj) == 4);

// ---------------------------------------------------------------------------------------------
// CGObj (vftable 0xAE7C44, 300 slots; CBase at +4 with vftable 0xAE80F8): the base of the
// characters (CGObjMobile) and the items (CGItem). Runtime class 0xADEBB8 ("CGObj", size 0x14C,
// no factory, base CBase). The type predicates test the TypeID of the reference object
// (GetTID). The body of slot 219 (0x490210) is in GItem.cpp.

class CGObj : public IGObj, public CBase
{
    BS_DECLARE_RUNTIME_CLASS(CGObj)                     // CBase slot 0 (0x4847F0)

public:
    // CGObj::ctor (0x484800)
    CGObj();
    // sub_484980 (CBase slot 1, the deleting destructor 0x487E40)
    virtual ~CGObj();

    virtual void Reset();                                   // 0
    virtual DWORD GetRefObjID();                            // 1
    virtual DWORD GetGameID() { return m_dwGameID; }        // 3
    virtual WORD GetTypeID();                               // 4
    virtual GOBJ_POSITION* GetWorldID(GOBJ_POSITION* pOut); // 5
    virtual BOOL IsChar();                                  // 6
    virtual BOOL IsPC();                                    // 7
    virtual BOOL IsNPC();                                   // 8
    virtual BOOL IsNPCNPC();                                // 9
    virtual BOOL IsMonster();                               // 10
    virtual BOOL IsCOS();                                   // 11
    virtual BOOL IsCart();                                  // 12
    virtual BOOL IsVehicle();                               // 13
    virtual BOOL IsPet();                                   // 14
    virtual BOOL IsMercenary();                             // 15
    virtual BOOL IsAttackableCOS();                         // 16
    virtual BOOL IsStruct();                                // 17
    virtual BOOL IsItem();                                  // 18
    virtual BOOL IsExpendables();                           // 19
    virtual BOOL IsContainerItem();                         // 20
    virtual BOOL IsContainerSummonerItem();                 // 21
    virtual BOOL IsSpecialty();                             // 22
    virtual BOOL IsPotion();                                // 23
    virtual BOOL IsScroll();                                // 24
    virtual BOOL IsBullet();                                // 25
    virtual BOOL IsArrow();                                 // 26
    virtual BOOL IsBolt();                                  // 27
    virtual BOOL IsHPPotion();                              // 28
    virtual BOOL IsMPPotion();                              // 29
    virtual BOOL IsElixir();                                // 30
    virtual BOOL IsGold();                                  // 31
    virtual BOOL IsTownPortal();                            // 32
    virtual BOOL IsEquip();                                 // 33
    virtual BOOL IsWeapon();                                // 34
    virtual BOOL IsShield();                                // 35
    virtual BOOL IsAccessory();                             // 36
    virtual BOOL IsTeleportGate();                          // 37
    virtual BOOL IsRobe();                                  // 38
    virtual BOOL IsArmor();                                 // 39
    virtual BOOL IsBow();                                   // 40
    virtual BOOL IsCrossBow();                              // 41
    virtual BOOL IsSummonScroll();                          // 42
    virtual BOOL IsReinforceRecipe();                       // 43
    virtual BOOL IsReinforceProbUP();                       // 44
    virtual BOOL IsFreeBattleEquip();                       // 45
    virtual BOOL IsQuest_n_EventItem();                     // 46
    virtual BOOL IsCashItem();                              // 47
    virtual int CanTrade();                                 // 49
    virtual int CanSell();                                  // 50
    virtual int CanBorrow();                                // 51
    virtual int CanDrop();                                  // 52
    virtual int CanPick();                                  // 53
    virtual int CanRepair();                                // 54
    virtual int CanRevive();                                // 55
    virtual int CanUse();                                   // 56
    virtual int CanThrow();                                 // 57
    virtual const char* GetCodeName();                      // 58
    virtual int GetPosInfo(void* pOut);                     // 61
    virtual BYTE GetLifeState();                            // 62
    virtual int GetPartyInfo(DWORD dwArg1) { return 0; }    // 76
    virtual int AttachCustomTeleportCapability(DWORD dwArg1); // 77 (GOBJ_SPAWN_INFO*)
    virtual void* RegisterEventHandler(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 78
    virtual int UnregisterEventHandler(DWORD dwArg1);       // 79
    virtual int RaiseEvent(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4); // 80
    virtual int RaiseEvent2(int nEvent, int nArg2, void* pParam); // 81
    virtual int SetEventResult(DWORD dwArg1);               // 82
    virtual void* RaiseEventSingle(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 83
    virtual int AddAvailableInteraction(DWORD dwArg1);      // 89
    virtual BYTE SetLifeState(BYTE byState, BYTE byArg2, float fTime); // 124
    virtual void AddDisplayEffect(const char* pszFormat, ...); // 148
    virtual int GetWorldLayerData(DWORD dwArg1);            // 150
    virtual int SetWorldLayerData(DWORD dwArg1, DWORD dwArg2); // 151
    virtual GObjUserMap* GetInstanceWorldUsers();           // 152
    virtual void SaveCurPosAsLastTelPosition() {}           // 153
    // 172
    virtual BOOL EnterWorld(DWORD dwWorldRegion, GOBJ_PLACE place, GOBJ_PLACE place2, float f,
                            DWORD dwFlag);
    virtual CEventHandlers* GetEventHandlers();             // 181
    virtual CEventHandlers* GetWorldLayerEventHandlers();   // 182
    virtual WORD LeaveWorldReq();                           // 183
    virtual int IsChinsTombMonster();                       // 195
    virtual void Update(float fElapsed);                    // 211
    // 212
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);
    // 213: back to the pool of the class; the factory passes the address of its pointer.
    virtual void FreeToPool(CGObj** ppObj) = 0;
    virtual void Release();                                 // 214
    virtual void PostInitialize() {}                        // 215
    virtual CGObj* CloneItem(const DWORD* pdwPlace);        // 216
    virtual void LeaveWorld();                              // 217
    virtual BYTE OnDecayed();                               // 218
    virtual void Despawn();                                 // 219 0x490210 (GItem.cpp)
    virtual int CanChangeRegion(DWORD dwArg1, DWORD dwArg2) { return 0; } // 220
    virtual int CanEnterProxyTerrain() { return 0; }        // 221
    // 222
    virtual int MoveTo(DWORD* pdwWorldRegion, WORD wRegionID, float x, float y, float z, int nMode);
    virtual void SetID64(__int64 nID64) = 0;                // 223
    virtual __int64 GetID64() = 0;                          // 224
    virtual void ClearDirty(unsigned int nGroup);           // 225
    virtual BYTE SetSpawnLifeState();                       // 226
    virtual void WriteAvailableInteractions(DWORD dwArg1, CMsg* pMsg); // 227
    virtual BOOL HasAvailableInteraction(BYTE byKind);      // 228
    virtual void RemoveAvailableInteraction(BYTE byKind);   // 229
    virtual void SetDirection(float fAngle);                // 230
    virtual int MoveToPlace(GOBJ_PLACE place, BYTE byReason); // 231
    virtual BYTE vf232();                                   // 232
    virtual int GetEventZoneID() { return 0; }              // 233
    virtual int GetRefPrice();                              // 234
    virtual void SetRegion(void* pRegion);                  // 235
    virtual BOOL ChangeRegionLink(void* pLink, DWORD dwArg2, BYTE byReason); // 236
    virtual BOOL IsThiefMonster();                          // 237
    virtual BOOL IsMonsterType1();                          // 238
    virtual BOOL IsHunterMonster();                         // 239
    virtual BOOL IsMonsterType5();                          // 240
    virtual BOOL IsSiegeObject();                           // 241
    virtual BOOL IsSiegeObjectType1();                      // 242
    virtual BOOL IsSiegeObjectType4();                      // 243
    virtual BOOL IsSiegeObjectType2();                      // 244
    virtual BOOL IsSiegeObjectType3();                      // 245
    virtual BOOL IsTypeID_3_3_6_2();                        // 246
    virtual BOOL IsPotionType10();                          // 247
    virtual BOOL IsSiegeStruct();                           // 248
    virtual BOOL IsSiegeStructType1();                      // 249
    virtual BOOL IsSiegeStructType2();                      // 250
    virtual BOOL IsSiegeStructType3();                      // 251
    virtual BOOL IsSiegeStructType4();                      // 252
    virtual BOOL IsSiegeStructType5();                      // 253
    virtual BOOL IsSiegeStructType6();                      // 254
    virtual BOOL IsWeaponType16();                          // 255
    virtual BOOL IsEventZone();                             // 256
    virtual BOOL IsSpecialtyType2();                        // 257
    virtual BOOL IsSpecialtyType1();                        // 258
    virtual BOOL IsGoldType1();                             // 259
    virtual BOOL IsJobEquip();                              // 260
    virtual BOOL IsJobSuit();                               // 261
    virtual BOOL IsTraderSuit();                            // 262
    virtual BOOL IsJobSuitType2();                          // 263
    virtual BOOL IsJobSuitType3();                          // 264
    virtual BOOL IsAvatarType4();                           // 265
    virtual BOOL IsLightArmor();                            // 266
    virtual BOOL IsHeavyArmor();                            // 267
    virtual BOOL IsReinforceType4();                        // 268
    virtual BOOL IsAlchemyItem();                           // 269
    virtual BOOL IsGoldPet();                               // 270
    virtual BOOL IsSilkPet();                               // 271
    virtual BOOL IsTypeID_3_3_14();                         // 272
    virtual BOOL IsTypeID_3_3_14_1();                       // 273
    virtual BOOL IsTypeID_3_3_14_2();                       // 274
    virtual BOOL IsTypeID_3_3_15();                         // 275
    virtual BOOL HasFortressID();                           // 276
    virtual BOOL IsAvatarItem();                            // 277
    virtual BOOL vf278();                                   // 278
    virtual BOOL IsAvatarType3();                           // 279
    virtual BOOL IsAvatarType1();                           // 280
    virtual BOOL IsAvatarType2();                           // 281
    virtual BOOL IsAvatarType3_2();                         // 282
    virtual BOOL IsAvatarType4_2();                         // 283
    virtual BOOL IsDevilSpirit();                           // 284
    virtual BOOL IsScrollType10();                          // 285
    virtual int CanDropFlag2();                             // 286
    virtual int CanBeVehicle();                             // 287
    virtual int CanControl();                               // 288
    virtual int CanBorrowFlag80();                          // 289
    virtual int CanBorrowFlag40();                          // 290
    virtual BYTE ReadMoveState(CMsg* pMsg);                 // 291
    virtual void WriteMoveState(CMsg* pMsg, BYTE byValue);  // 292
    virtual void WriteStateToStream(CByteStream* pStream, int nMode); // 293
    virtual void WriteToStream(CByteStream* pStream, int nMode) = 0; // 294
    virtual void OnCustomTeleportChanged() {}               // 295
    virtual void DetachCustomTeleportCapability();          // 296 drops slot 77
    virtual void RaiseEventToWorldUsers(int nEvent, int nArg2, void* pParam); // 297
    // 298: returns the life state pointer (what the original leaves in eax).
    virtual int vf298(BYTE byValue);
    virtual void SetRegionLink(void* pLink, DWORD dwArg2);  // 299

    // CGObj::GetTID (0x485C90): GObj_GetTID.
    const WORD* GetTID(WORD* pwTypeID);
    // sub_485C10 (buffer in eax): the region of the place.
    WORD* GetRegionID(WORD* pwRegionID);
    // sub_485C20 (position in esi): the angle of the direction to the position in the region.
    float GetAngleTo(const float* pPos, WORD wRegionID);
    // sub_484D60 (message in eax, object in esi; CGObjChar slots 316 / 361): the position
    // (sub_487C80), then the game ID.
    void WritePositionAndID(CMsg* pMsg);
    // sub_485D00 (object in esi): one of the available interactions 8, 28, 9, 30.
    BOOL HasAnyInteraction_8_28_9_30();
    // sub_485D60 (object in eax, ID in edi): the link of the teleport of the reference object to
    // the teleport dwTargetID, NULL when the object has no teleport.
    RefTeleLink* FindTeleportLink(DWORD dwTargetID);
    // sub_4862A0 (object in eax, guild in ebx): the tax rate of the fortress of the object, 0
    // for the owner guild and its allies.
    WORD GetFortressTaxRate(DWORD dwGuildID);

protected:
    // sub_4858E0 (__stdcall): the place, the region and its link of slot 231.
    BOOL UpdatePlace(GOBJ_PLACE place, BYTE byReason);
    // sub_486140 (object in edi): the fortress of an NPC or a structure (AssocFile1 of the
    // reference object, "xxx": none) into +0x148.
    BOOL InitFortressID();

public:
    DWORD               m_dwGameID;         // +008 slot 3
    DWORD               m_dw0C;             // +00C
    DWORD               m_dw10;             // +010
    WORD                m_w14;              // +014
    WORD                m_w16;              // +016
    float               m_f18;              // +018
    float               m_f1C;              // +01C
    float               m_f20;              // +020
    float               m_vDir[3];          // +024 slot 230: cos, 0, sin
    BYTE*               m_pLifeState;       // +030 written by slot 124
    CInstanceObj*       m_pRecord;          // +034 the instance record (+0x18 the reference)
    DWORD               m_dw38;             // +038 1 after slot 0
    float               m_fLifeStateTime;   // +03C slot 124
    CEventHandlers      m_EventHandlers;    // +040 slot 181
    // +074: +0x78 the world and the layer (slot 5), +0x7C the place (GOBJ_PLACE: +0x84 the
    // region, +0x88 the position), +0x98 the world, +0x9C the layer.
    GameWorldContextEX  m_WorldContext;
    GOBJ_SPAWN_INFO     m_SpawnInfo;        // +0DC slot 227
    void*               m_pRegion;          // +128 slot 235
    void*               m_pRegionLink;      // +12C slot 299 (GObjRegionLink_Slot6)
    // +130 the available interactions (slots 89, 227 .. 229; sub_488AD0 / sub_488970).
    std::set<BYTE>      m_setInteraction;
    DWORD               m_dwEventResult;    // +13C slot 82, 1 after slot 0 / 80 / 81
    BYTE                m_byInUse;          // +140
    BYTE                m_pad141[3];        // +141
    CGObjEventHandler*  m_pEventHandlerList; // +144 slots 78 .. 83
    DWORD               m_dwFortressID;     // +148 sub_486140
};

C_ASSERT(FIELD_OFFSET(CGObj, m_dwGameID) == 0x08);
C_ASSERT(FIELD_OFFSET(CGObj, m_pRecord) == 0x34);
C_ASSERT(FIELD_OFFSET(CGObj, m_EventHandlers) == 0x40);
C_ASSERT(FIELD_OFFSET(CGObj, m_WorldContext) == 0x74);
C_ASSERT(FIELD_OFFSET(CGObj, m_SpawnInfo) == 0xDC);
C_ASSERT(FIELD_OFFSET(CGObj, m_pRegion) == 0x128);
C_ASSERT(FIELD_OFFSET(CGObj, m_setInteraction) == 0x130);
C_ASSERT(FIELD_OFFSET(CGObj, m_pEventHandlerList) == 0x144);
C_ASSERT(sizeof(CGObj) == 0x14C);

// CGObj::GetTID (0x485C90, object in eax, buffer in edi): the TypeID of the reference object
// (record +0x34 -> reference data +0x18 -> WORD +0x80) into *pwTypeID. Without a record it is
// asserted, logged and *pwTypeID is 0.
const WORD* GObj_GetTID(CGObj* pObj, WORD* pwTypeID);

inline const WORD* CGObj::GetTID(WORD* pwTypeID)
{
    return GObj_GetTID(this, pwTypeID);
}

// The game objects of later parts are CGObj at offset 0 (single primary base), so the calls of
// the earlier parts dispatch through this cast until their classes are declared.
template <class T>
inline CGObj* GObj_Cast(T* pObj)
{
    return (CGObj*)pObj;
}

// ---------------------------------------------------------------------------------------------
// The TypeID tests of GObj.cpp (0x488DB0 .. 0x489440; TypeID in eax). Names by TypeID1-2-3(-4).

BOOL TypeID_Is3_3_3_10(const WORD* pwTypeID);       // sub_488DB0
// sub_488DF0: TypeID 3-1-13 with TypeID4 1, 2 or 4 (slot 278).
BOOL TypeID_Is3_1_13_124(const WORD* pwTypeID);
BOOL TypeID_Is3_3_14_1(const WORD* pwTypeID);       // sub_488E70
// sub_488EB0: TypeID 3-1 with TypeID3 2, 3, 1, 10, 11 or 9 (armors, slot 39).
BOOL TypeID_IsArmor(const WORD* pwTypeID);
BOOL TypeID_Is4_1(const WORD* pwTypeID);            // sub_488F00
// sub_488F60: TypeID 3-1-4 with TypeID4 1 or 2 (shields, slot 35).
BOOL TypeID_IsShield(const WORD* pwTypeID);
BOOL TypeID_Is3_1_6(const WORD* pwTypeID);          // sub_488FB0
// sub_489020: TypeID 3-1-7 with TypeID4 1, 2 or 3 (slot 261).
BOOL TypeID_Is3_1_7_123(const WORD* pwTypeID);
BOOL TypeID_Is3_3_1_2(const WORD* pwTypeID);        // sub_489070
BOOL TypeID_Is3_3_1_1(const WORD* pwTypeID);        // sub_4890B0
BOOL TypeID_Is3_3_4(const WORD* pwTypeID);          // sub_4890F0
BOOL TypeID_Is3_3_3(const WORD* pwTypeID);          // sub_489120
BOOL TypeID_Is4_2(const WORD* pwTypeID);            // sub_489150
BOOL TypeID_Is1_2_5_6(const WORD* pwTypeID);        // sub_489170 (bit 1 set)
BOOL TypeID_Is1_2_5_5(const WORD* pwTypeID);        // sub_4891B0 (bit 1 set)
BOOL TypeID_Is1_2_3_1(const WORD* pwTypeID);        // sub_489310 (bit 1 set)
BOOL TypeID_Is1_2_3_2(const WORD* pwTypeID);        // sub_489350 (bit 1 set)
BOOL TypeID_Is1_2_1_3(const WORD* pwTypeID);        // sub_489390 (bit 1 set)
BOOL TypeID_Is1_2_1_2(const WORD* pwTypeID);        // sub_4893D0 (bit 1 set)
BOOL TypeID_Is1_2_1(const WORD* pwTypeID);          // sub_489410 (bit 1 set)
BOOL TypeID_Is1_2_2(const WORD* pwTypeID);          // sub_489440 (bit 1 set)
BOOL TypeID_Is3_3_1_8(const WORD* pwTypeID);        // sub_51DC30
// sub_51DC70: TypeID 3-3-12 with TypeID4 1, 2 or 3.
BOOL TypeID_Is3_3_12_1to3(const WORD* pwTypeID);

// ---------------------------------------------------------------------------------------------
// The position helpers of GObj.cpp

// The position and the direction of an object in a message or a stream (0x0E bytes, packed):
// the position, the angle 0 .. 2 pi as 0 .. 65535.
#pragma pack(push, 1)
struct GOBJ_POS_ANGLE
{
    // sub_488050 (__fastcall: this, position; angle pushed)
    GOBJ_POS_ANGLE(const float* pPos, float fAngle);

    float   x;              // +00
    float   y;              // +04
    float   z;              // +08
    WORD    wAngle;         // +0C
};
#pragma pack(pop)
C_ASSERT(sizeof(GOBJ_POS_ANGLE) == 0x0E);

// sub_4885A0 (__cdecl; CGObjCOS_Pet::vf386, sub_526090): atan2(fY, fX) as a float.
float GameMath_Atan2(float fY, float fX);
// sub_487C80 (object in eax, message in edi): region, position and angle of the object.
void GObj_WritePosition(CGObj* pObj, CMsg* pMsg);
// sub_487CE0 (object in eax, stream pushed): the same into a byte stream (slot 293); the
// position goes through sub_487D90, CByteStream::Write<GOBJ_POS_ANGLE>.
void GObj_WritePositionToStream(CGObj* pObj, CByteStream* pStream);
// sub_486DB0 (pObj in eax, pOther in ecx; CGObjPC::vf415 and the skill parts): both in the
// same world (slot 5) and pOther within fRange of pObj (X / Z offset, Y 0).
BOOL GObj_IsInRange(CGObj* pObj, CGObj* pOther, float fRange);
// sub_486330 (object in eax): a positive amount goes to the tax income of the fortress of the
// object (+0x148), which is then saved (sub_6201A0).
void GObj_AddFortressTax(CGObj* pObj, __int64 nAmount);
// sub_486390 (object in eax, guild in ebx): the fortress tax of the amount for the guild
// (GetFortressTaxRate percent).
__int64 GObj_GetFortressTax(CGObj* pObj, DWORD dwGuildID, __int64 nAmount);

// sub_486AC0 (__stdcall): the spawn description into the message (slot 227): the point count,
// then per point its kind and the record code name (kind 1) or the region and the position as
// integers (kind 2).
void __stdcall GObjSpawnInfo_Write(GOBJ_SPAWN_INFO* pInfo, CMsg* pMsg);
// sub_4883B0 (reference data in edx, name pushed): the fortress ID of the code name (the list
// +0x9FC of the reference data, compared without case), 0 without one.
DWORD GameReferenceData_FindFortressID(CGameReferenceData* pRef,
                                       const std::string& strCodeName);
// sub_4884C0 (teleport in ecx, ID in edi): the link to the teleport dwTargetID, NULL without one.
RefTeleLink* RefTeleport_FindLink(RefTeleportRow* pTeleport, DWORD dwTargetID);

// ---------------------------------------------------------------------------------------------
// GObjFactory.cpp

// sub_484050 (factory +4 in edi, ID pushed; it lies in GObj.cpp's code but works on the game ID
// map of the factory: find, then erase when found): CGObj slot 214.
class CGObjFactory;
void GObjFactory_ReleaseGameID(CGObjFactory* pFactory, DWORD dwGameID);

// ---------------------------------------------------------------------------------------------
// Provided by the owner of the object at +0x12C of a game object (set by CGObj slot 299,
// 0x484040; its class is not identified yet)

// slot 6 (+0x18): the packet for the region of the object.
void GObjRegionLink_Slot6(void* pLink, WORD wRegionID, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// The event handler list of slots 78 .. 83 (CGObj +0x144): GObjEventHandler.cpp

// sub_56ABC0: a new list from its pool (+4 = 1).
CGObjEventHandler* GObjEventHandlerList_New();
// sub_56ABD0 (the pointer in esi): the handlers released, the list back to its pool,
// *ppList = NULL.
void GObjEventHandlerList_Delete(CGObjEventHandler** ppList);
// 0x9C0260 (a folded setter, list in eax, object in ecx): the owner (+8).
inline void GObjEventHandlerList_SetOwner(CGObjEventHandler* pList, CGObj* pOwner)
{
    *(CGObj**)((BYTE*)pList + 8) = pOwner;
}
// sub_56B440 (event in edi; type, ID pushed), sub_56B4B0 (handler in eax), sub_56B570 (event in
// eax, list in edi; ID, argument 3, argument 4 pushed), sub_56B540 (list in edi, event in esi;
// filter ID, argument pushed), sub_56B5A0 (list in edi; handler, argument 2, argument 3 pushed).
void* GObjEventHandlerList_Register(CGObjEventHandler* pList, DWORD dwType, DWORD dwID,
                                    DWORD dwEvent);
int GObjEventHandlerList_Unregister(CGObjEventHandler* pList, DWORD dwHandler);
int GObjEventHandlerList_RaiseEvent(CGObjEventHandler* pList, DWORD dwID, DWORD dwEvent,
                                    DWORD dwArg3, DWORD dwArg4);
int GObjEventHandlerList_RaiseEvent2(CGObjEventHandler* pList, int nEvent, int nArg2,
                                     void* pParam);
void* GObjEventHandlerList_RaiseEventSingle(CGObjEventHandler* pList, DWORD dwHandler,
                                            DWORD dwArg2, DWORD dwArg3);
// sub_568090 (window in edx, place in ecx; __cdecl; DisplayWindow.cpp): the text at the place
// on the display window (slot 148).
class CDisplayWindow;
void DisplayWindowGame_AddEffect(CDisplayWindow* pWnd, GOBJ_PLACE* pPlace,
                                 const char* pszFormat, ...);

// ---------------------------------------------------------------------------------------------
// Provided by GS76 / GS77 (CGameWorldMgr, CGameWorld, CGameWorldLayer) and GS46 (CMap)

class CGameWorldMgr;
// sub_5F6E20 (record in eax): the world and the layer of the record are open (the layer's
// create time matches the record's OpenedTime).
BOOL GameWorldMgr_IsInstanceDataOpen(CCharInstanceGameWorldData* pData);
// sub_5F7330 (manager in ecx): the object enters the instance world; 1 on success.
BYTE GameWorldMgr_EnterInstanceWorld(CGameWorldMgr* pMgr, DWORD dwWorldLayer, CGObj* pObj);
// sub_5F7580 (object in eax, manager in ebx): slot 183.
WORD GameWorldMgr_LeaveWorld(CGameWorldMgr* pMgr, CGObj* pObj);
// j_STL_vector_Xran_128 (world in eax, layer in ecx): the layer of the world, NULL without one.
CGameWorldLayer* GameWorld_GetLayer(CGameWorld* pWorld, WORD wLayerID);
// CGameWorld slot 23 (+0x5C): GetWorldContextController.
void* GameWorld_GetWorldContextController(CGameWorld* pWorld);
// CGameWorldLayer slots 2 (+8) / 3 (+0xC): the layer data of slots 150 / 151; +8 the objects
// (slot 152), +0x34 the event handlers (slot 182).
int GameWorldLayer_GetData(CGameWorldLayer* pLayer, DWORD dwArg1);
int GameWorldLayer_SetData(CGameWorldLayer* pLayer, DWORD dwArg1, DWORD dwArg2);
inline GObjUserMap* GameWorldLayer_GetUsers(CGameWorldLayer* pLayer)
{
    return (GObjUserMap*)((BYTE*)pLayer + 8);
}
inline CEventHandlers* GameWorldLayer_GetEventHandlers(CGameWorldLayer* pLayer)
{
    return (CEventHandlers*)((BYTE*)pLayer + 0x34);
}
// sub_530C70 (__stdcall; g_pMap asserted by the caller): the region of the world / layer, NULL
// without one. Region slots 3 (+0xC, enter: object, old region), 6 (+0x18, the link of the
// place), 11 (+0x2C); +0x10 points to the region ID.
void* Map_FindRegion(DWORD* pdwWorldLayer, WORD wRegionID);
int GameRegion_Enter(void* pRegion, CGObj* pObj, void* pOldRegion);
void* GameRegion_GetLink(void* pRegion, GOBJ_PLACE place);
int GameRegion_Slot11(void* pRegion);

// ---------------------------------------------------------------------------------------------
// Provided by the owner of the region link (the object at +0x12C): slots 2 (+8, enter: object,
// old link, reason), 3 (+0xC, leave: object, new link), 4 (+0x10, 0 when the place is not in it)

void GObjRegionLink_Enter(void* pLink, CGObj* pObj, void* pOldLink, BYTE byReason);
void GObjRegionLink_Leave(void* pLink, CGObj* pObj, void* pNewLink);
int GObjRegionLink_Slot4(void* pLink, GOBJ_PLACE place);

// ---------------------------------------------------------------------------------------------
// Provided by the owner of 0xCC387C (g_pCC387C, GameWorldExtern.h): slot 12 (+0x30), the move of
// an object from pCur to pNew (bit 0x10000000: refused, pCur kept; bit 1: a collision).

class CGameObjIDAllocator;
DWORD GameObjIDAllocator_ResolveMove(CGameObjIDAllocator* pAlloc, int nPCorCOS, DWORD dwArg,
                                     GOBJ_PLACE* pCur, GOBJ_PLACE* pNew, int nZero, CGObj* pObj);

// ---------------------------------------------------------------------------------------------
// Provided by GS83 / GS74 (the siege fortresses, the guilds)

// sub_61D280 (fortress in eax): the owner guild, NULL without one.
CGuild* SiegeFortress_GetOwnerGuild(CSiegeFortress* pFortress);
// sub_5E4390 (guild in eax; GuildMember_GetGuildID of AQGameJobs.h is the same function;
// Guild.cpp).
DWORD Guild_GetID(CGuild* pGuild);
// sub_61D300 (fortress in eax; SiegeFortress.cpp): TRUE when the guild is in the alliance of the
// owner guild.
BOOL SiegeFortress_IsAllianceGuild(CSiegeFortress* pFortress, DWORD dwGuildID);
// sub_62A550 (fortress in esi): adds the amount to the tax income of the fortress.
void SiegeFortress_AddTaxIncome(CSiegeFortress* pFortress, __int64 nAmount);
// sub_6201A0 (flag in al, fortress in esi): saves the fortress (called with 0).
void SiegeFortress_Save(BYTE byFlag, CSiegeFortress* pFortress);

// ---------------------------------------------------------------------------------------------
// Provided by GS80 / GS35 (the player parts read by the spawn conditions)

// sub_60E040 (block in esi): the trijob type (1 trader, 2 hunter, 3 thief) of the trijob block of
// a player (+0x1FB4).
BYTE TrijobBlock_GetType(void* pBlock);
// sub_4EA280 (player in eax): the ID (+8) of the party of the player (+0x1CB8), 0 without one.
DWORD GObjPC_GetPartyID(CGObj* pPC);
