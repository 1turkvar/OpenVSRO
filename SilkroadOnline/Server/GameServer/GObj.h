#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "BSLib/thread/ServiceObject.h"

class CByteStream;
class CGObjEventHandler;
class CInstanceObj;
class CMsg;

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
// IGObj (vftable 0xAE78F4, 211 slots): the interface of every game object. The names are the
// ones of the log strings of its stubs; slots without a log string have neutral names. Every
// stub logs "## Illegal ##  IGObj::<name> Entered! TypeID: %u" with slot 4 and asserts; their
// bodies are provided by GS59. Slot 0 is pure, slot 48 (0x559C70) returns 0.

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
    virtual int vf048() { return 0; }                       // 48 0x559c70 in both tables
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
    virtual int GetInstanceWorldUsers();                    // 152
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
    virtual CGObjEventHandler* GetEventHandlers();          // 181
    virtual int GetWorldLayerEventHandlers();               // 182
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
// (GetTID). Slots 77, 195, 219 and 296 are bodies of GS20 (their code follows GObj.cpp).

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
    virtual int AttachCustomTeleportCapability(DWORD dwArg1); // 77 0x4863c0, provided by GS20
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
    virtual int GetInstanceWorldUsers();                    // 152
    virtual void SaveCurPosAsLastTelPosition() {}           // 153
    // 172
    virtual BOOL EnterWorld(DWORD dwWorldRegion, GOBJ_PLACE place, GOBJ_PLACE place2, float f,
                            DWORD dwFlag);
    virtual CGObjEventHandler* GetEventHandlers();          // 181
    virtual int GetWorldLayerEventHandlers();               // 182
    virtual WORD LeaveWorldReq();                           // 183
    virtual int IsChinsTombMonster();                       // 195 0x486ea0, provided by GS20
    virtual void Update(float fElapsed);                    // 211
    virtual int vf212(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4, DWORD dwArg5); // 212
    virtual void vf213() = 0;                               // 213
    virtual void vf214();                                   // 214
    virtual void vf215() {}                                 // 215
    virtual int vf216(DWORD dwArg1);                        // 216
    virtual BYTE vf217();                                   // 217
    virtual int vf218();                                    // 218
    virtual void vf219();                                   // 219 0x490210, provided by GS20
    virtual int vf220(DWORD dwArg1, DWORD dwArg2) { return 0; } // 220
    virtual int vf221() { return 0; }                       // 221
    // 222
    virtual int MoveTo(DWORD* pdwWorldRegion, WORD wRegionID, float x, float y, float z, int nMode);
    virtual void SetID64(__int64 nID64) = 0;                // 223
    virtual __int64 GetID64() = 0;                          // 224
    virtual void ClearDirty(unsigned int nGroup);           // 225
    virtual BYTE vf226();                                   // 226
    virtual int vf227(DWORD dwArg1, DWORD dwArg2);          // 227
    virtual BOOL vf228(DWORD dwArg1);                       // 228
    virtual int vf229(DWORD dwArg1);                        // 229
    virtual void SetDirection(float fAngle);                // 230
    // 231
    virtual int vf231(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4, DWORD dwArg5,
                      DWORD dwArg6, DWORD dwArg7);
    virtual BYTE vf232();                                   // 232
    virtual int vf233() { return 0; }                       // 233
    virtual int GetRefPrice();                              // 234
    virtual void SetRegion(void* pRegion);                  // 235
    virtual int vf236(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 236
    virtual BOOL vf237();                                   // 237
    virtual BOOL vf238();                                   // 238
    virtual BOOL vf239();                                   // 239
    virtual BOOL vf240();                                   // 240
    virtual BOOL vf241();                                   // 241
    virtual BOOL vf242();                                   // 242
    virtual BOOL vf243();                                   // 243
    virtual BOOL vf244();                                   // 244
    virtual BOOL vf245();                                   // 245
    virtual BOOL vf246();                                   // 246
    virtual BOOL vf247();                                   // 247
    virtual BOOL vf248();                                   // 248
    virtual BOOL vf249();                                   // 249
    virtual BOOL vf250();                                   // 250
    virtual BOOL vf251();                                   // 251
    virtual BOOL vf252();                                   // 252
    virtual BOOL vf253();                                   // 253
    virtual BOOL vf254();                                   // 254
    virtual BOOL vf255();                                   // 255
    virtual BOOL vf256();                                   // 256
    virtual BOOL vf257();                                   // 257
    virtual BOOL vf258();                                   // 258
    virtual BOOL vf259();                                   // 259
    virtual BOOL vf260();                                   // 260
    virtual BOOL vf261();                                   // 261
    virtual BOOL vf262();                                   // 262
    virtual BOOL vf263();                                   // 263
    virtual BOOL vf264();                                   // 264
    virtual BOOL vf265();                                   // 265
    virtual BOOL vf266();                                   // 266
    virtual BOOL vf267();                                   // 267
    virtual BOOL vf268();                                   // 268
    virtual BOOL vf269();                                   // 269
    virtual BOOL vf270();                                   // 270
    virtual BOOL vf271();                                   // 271
    virtual BOOL vf272();                                   // 272
    virtual BOOL vf273();                                   // 273
    virtual BOOL vf274();                                   // 274
    virtual BOOL vf275();                                   // 275
    virtual BOOL vf276();                                   // 276
    virtual BOOL vf277();                                   // 277
    virtual BOOL vf278();                                   // 278
    virtual BOOL vf279();                                   // 279
    virtual BOOL vf280();                                   // 280
    virtual BOOL vf281();                                   // 281
    virtual BOOL vf282();                                   // 282
    virtual BOOL vf283();                                   // 283
    virtual BOOL vf284();                                   // 284
    virtual BOOL vf285();                                   // 285
    virtual int vf286();                                    // 286
    virtual int vf287();                                    // 287
    virtual int vf288();                                    // 288
    virtual int vf289();                                    // 289
    virtual int vf290();                                    // 290
    virtual BYTE vf291(DWORD dwArg1);                       // 291
    virtual WORD vf292(DWORD dwArg1, DWORD dwArg2);         // 292
    virtual int vf293(DWORD dwArg1, DWORD dwArg2);          // 293
    virtual void WriteToStream(CByteStream* pStream, int nMode) = 0; // 294
    virtual void vf295() {}                                 // 295
    virtual void vf296();                                   // 296 0x486430, provided by GS20
    virtual int vf297(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 297
    virtual int vf298(DWORD dwArg1);                        // 298
    virtual int vf299(DWORD dwArg1, DWORD dwArg2);          // 299

    // CGObj::GetTID (0x485C90): GObj_GetTID.
    const WORD* GetTID(WORD* pwTypeID);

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
    // +040 the event handlers (sub_63CE10 / sub_63CEF0; slots 78 .. 83, 181).
    BYTE                m_EventHandlers[0x34];
    // +074 GameWorldContextEX of the game server (0x4840D0 / 0x484190): +0x78 the world and the
    // layer (slot 5), +0x7C the place (GOBJ_PLACE: +0x84 the region, +0x88 the position).
    BYTE                m_WorldContext[0x68];
    // +0DC the spawn description (GOBJ_SPAWN_INFO, GameInstance.h: sub_411370 / sub_418EC0).
    BYTE                m_SpawnInfo[0x4C];
    void*               m_pRegion;          // +128 slot 235
    void*               m_pRegionLink;      // +12C slot 299 (GObjRegionLink_Slot6)
    // +130 a std::map (sub_488AD0 / sub_488970; head +0x134, size +0x138).
    BYTE                m_map130[0xC];
    DWORD               m_dw13C;            // +13C 1 after slot 0
    BYTE                m_by140;            // +140
    BYTE                m_pad141[3];        // +141
    void*               m_p144;             // +144 the object of slots 78 .. 83
    DWORD               m_dw148;            // +148
};

C_ASSERT(FIELD_OFFSET(CGObj, m_dwGameID) == 0x08);
C_ASSERT(FIELD_OFFSET(CGObj, m_pRecord) == 0x34);
C_ASSERT(FIELD_OFFSET(CGObj, m_EventHandlers) == 0x40);
C_ASSERT(FIELD_OFFSET(CGObj, m_WorldContext) == 0x74);
C_ASSERT(FIELD_OFFSET(CGObj, m_SpawnInfo) == 0xDC);
C_ASSERT(FIELD_OFFSET(CGObj, m_pRegion) == 0x128);
C_ASSERT(FIELD_OFFSET(CGObj, m_map130) == 0x130);
C_ASSERT(FIELD_OFFSET(CGObj, m_p144) == 0x144);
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
// Provided by GS20: the TypeID tests of the slots 35, 39 and 261 (TypeID in eax).

// sub_488F60: TypeID 3-1-4 with TypeID4 1 or 2 (shields).
BOOL TypeID_IsShield(const WORD* pwTypeID);
// sub_488EB0: TypeID 3-1 with TypeID3 2, 3, 1, 10, 11 or 9 (armors).
BOOL TypeID_IsArmor(const WORD* pwTypeID);
// sub_489020: TypeID 3-1-7 with TypeID4 1, 2 or 3.
BOOL TypeID_Is3_1_7_123(const WORD* pwTypeID);

// ---------------------------------------------------------------------------------------------
// Provided by the owner of the object at +0x12C of a game object (set by CGObj slot 299,
// 0x484040; its class is not identified yet)

// slot 6 (+0x18): the packet for the region of the object.
void GObjRegionLink_Slot6(void* pLink, WORD wRegionID, CMsg* pMsg);
