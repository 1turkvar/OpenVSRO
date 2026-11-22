#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/PCClientConfig.h"
#include "SR_GameServer/TJ_PenaltyKeeper.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC_COSManager.h"
#include "SR_GameServer/GObjPC_QuestManager.h"
#include "SR_GameServer/GStorage.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/OpenMarketAgent.h"          // COpenMarketAgent (+0x21DC)
#include "SR_GameServer/PotionRecovery.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/TJ_CharParamKeeper.h"
#include "SR_GameServer/WhisperManager.h"
#include <string>
#include "ServerCommon/CollectionBook.h"

class AlchemyMeritOp;

class CByteStream;

class CMsg;

class CInstanceObj;

class CDBRecord;

class CTrainingCampCommon;

class CGame;

class CInstanceShopItemStockQuantity;

class RefObjCommon;

struct GOBJ_SERVICE_ENTRY;

struct GOBJ_SERVICE_SET;

// GObjPC.cpp: CGObjPC, the player character. The class layout follows the constructor
// (CGObjPC::ctor 0x4DE300; sizeof 0x2308 from the pool block sub_4F6530); the slots follow the
// vftable 0xAF59FC (427 slots; CBase at +4 with vftable 0xAF60AC). Slot bodies other than the
// small ones of GObjPC.cpp belong to the CGObjPC parts that follow (0x4DE720 ..).

// ---------------------------------------------------------------------------------------------
// Provided by later parts: the member objects of CGObjPC that have no class yet. Each is the
// size the constructor leaves for it; the owning part replaces the block with the class.

// CGObjPC_COSManager (+0x1CE8, 0x70): GObjPC_COSManager.h (included above).

// CGObjPC_QuestManager (+0x1D98, 0x50): GObjPC_QuestManager.h (included above).

// CGObjPC_SpotManager (+0x1DE8, 0x14): GObjPC_SpotManager.h (included above).

// CTimedJobManagerForPC (+0x1DFC, 0x124): TimedJob.h (included above). Slot 374 returns it
// (OpenMarket.h reads it as GOBJ_SERVICE_SET).

// The cool time block (+0x1F40, 0x60): PC_BLOCK_1F40 (CoolTime.h, included above).

// The trijob block of a player (+0x1FB4, 0x0C; its class name is not known; ctor sub_60D940
// (block in eax), dtor sub_60D950 (block in esi)): the owner, the CInstanceCharTrijob record and
// the CInstanceCharTrijobSafeTrade record (AQTrijob.h). The TrijobBlock_* placeholders of later
// chunks (GObj.h, LogBuilder.h, GObjCombat.h, ...) take its address.
class CInstanceCharTrijob;

class CInstanceCharTrijobSafeTrade;

struct PC_TRIJOB_BLOCK
{
    PC_TRIJOB_BLOCK();                          // sub_60D940
    // sub_60D950: Release (al: its leftover).
    ~PC_TRIJOB_BLOCK();

    // sub_60D960 (block in esi; CGObjPC::vf214, the dtor): both records go back to their owner
    // tables (logged "Cant't find OwnerTable to delete(Trijob / SafeTrade is not NULL)!" without
    // one), the three members NULL. al: a leftover; the callers ignore it.
    void Release();
    // sub_60D9D0 (block in esi; owner, trijob record, safe trade record pushed; CGObjPC::vf212):
    // each member asserted NULL, then set. Returns 1.
    BOOL Init(CGObjPC* pOwner, CDBRecord* pTrijob, CDBRecord* pSafeTrade);
    // sub_60E1E0 (block in esi; GObjPC_OnTrijobRewardReq): the Reward of the trijob record
    // (asserted to exist).
    int GetReward();
    // sub_60E200 (block in esi; GObjPC_OnTrijobRewardReq): the Reward set to 0 (update group 4).
    // eax: the record; the caller ignores it.
    void ClearReward();
    // sub_60E370 (block in edi, stream in ebx, mode pushed; CGObjPC::WriteStateToStream): the job
    // type and level; with mode 1 also the exp, contribution and reward. eax: the stream.
    void WriteToStream(CByteStream* pStream, int nMode);

    CGObjPC*                        m_pOwner;       // +00
    CInstanceCharTrijob*            m_pTrijob;      // +04
    CInstanceCharTrijobSafeTrade*   m_pSafeTrade;   // +08
};

C_ASSERT(sizeof(PC_TRIJOB_BLOCK) == 0x0C);

// The collection book of the player (+0x22C0, 0x10 bytes; members in CollectionBook.cpp): the
// owner and the player's themes (sThemeData, CollectionBook.h) by theme ID. Missing reference
// data, NULL themes and bad slots are logged; several of them disconnect the player (reason 4).
class sThemeData;

struct RefCollectionBookTheme;

struct RefCollectionBookItem;

struct PC_BLOCK_22C0
{
    // sub_69E0B0 (__stdcall): the map, the owner 0, the map cleared once more.
    PC_BLOCK_22C0();
    // sub_69E190 (__stdcall): Release, then the map.
    ~PC_BLOCK_22C0();

    // sub_69E1F0 (owner in eax, block in ecx, list pushed; CGObjPC::vf212): with an owner, the
    // owner set and Load; FALSE (the NULL owner) without one.
    BOOL Init(CGObjPC* pOwner, std::list<CDBRecord*>* pList);
    // sub_69E2D0 (__stdcall block, list): the CInstanceCollectionBook records of the player into
    // their themes (a theme of the reference data is made on its first record; a record of an
    // unknown theme or a slot beyond the theme's CompleteNum is logged and skipped), then the
    // records go back to table 0x37. FALSE for a NULL record or a theme that cannot be made.
    BOOL Load(std::list<CDBRecord*>* pList);
    // sub_69E210 (block in eax; CGObjPC::vf214, the destructor): owner 0, every theme released
    // (slot 0), the map emptied. eax: the map head, a leftover every caller ignores.
    void Release();
    // sub_69E530 (stream in eax; block, mode pushed; CGObjPC::vf294): mode 1 only (else an
    // assert): the theme count, then (theme ID, word index, bits) for every nonzero word of every
    // theme. A NULL theme or one without slot words is logged, asserted and disconnects the
    // player (the stream stops there). eax: a leftover; the caller ignores it.
    void WriteToStream(CByteStream* pStream, int nMode);
    // sub_69E790 (__stdcall block, code name; GObjPC_RegisterCollectionBookItem): the item of the
    // code name into its theme (made when needed) unless its slot is set already, then
    // AQ_CollectionBook posted. FALSE for an unknown item, a NULL theme (disconnect), a set slot
    // or a job that cannot be built. BUG(GS-2053): a theme that fails its Init is released and
    // used anyway.
    BOOL RegisterItem(const char* pszCodeName);
    // sub_69E9B0 (name in esi, block pushed; CGObjPC::vf208) / sub_69EAA0 (ID in esi, block
    // pushed; CGObjPC::vf207): IsThemeComplete of the reference theme (logged when unknown).
    BOOL IsThemeAccomplishedByName(const char* pszTheme);
    BOOL IsThemeAccomplished(DWORD dwThemeID);
    // sub_69EB00 (name in esi, block pushed; CGObjPC::vf210) / sub_69EC00 (slot in eax, theme ID
    // in edi, block pushed; CGObjPC::vf209): IsItemSlotRegistered of the reference item (logged
    // when unknown).
    BOOL IsItemRegisteredByName(const char* pszCodeName);
    BOOL IsItemRegistered(DWORD dwSlot, DWORD dwThemeID);
    // sub_69EC50 (theme row in edi, block pushed): the player's theme has CompleteNum items.
    // FALSE (logged) for a NULL row or theme, FALSE for a theme the player does not have.
    BOOL IsThemeComplete(const RefCollectionBookTheme* pRefTheme);
    // sub_69ECE0 (item row in eax, block pushed): IsSlotSet of the item's slot in the player's
    // theme of the item. A NULL row is logged, asserted and disconnects the player.
    BOOL IsItemSlotRegistered(const RefCollectionBookItem* pRefItem);
    // sub_69EDC0 (slot in eax, block in ebx, slot words in edi): the bit of the 1-based slot; a
    // slot beyond the words is logged, asserted and disconnects the player (FALSE).
    BOOL IsSlotSet(DWORD dwSlot, const std::vector<DWORD>* pvecBits);

    CGObjPC*                m_pOwner;           // +00
    CollectionBookThemeMap  m_mapTheme;         // +04
};

C_ASSERT(sizeof(PC_BLOCK_22C0) == 0x10);

// ---------------------------------------------------------------------------------------------
// The blocks of CGObjPC defined here (GObjPC.cpp)

// The state block of a player (+0x1F28, 0x18): CGObj +0x30 points to it. Bytes 2 / 3 motion
// state / body mode, 4 the pending asynchronous query (CGObjChar), 6 the trade / stall state,
// 0x0C slot 321 (1 or 2), 0x0E slot 336, 0x0F the job state (slot 71), 0x10 the teleport state
// (slot 72). The constructor sets 0x0F to 4, the rest to 0.
struct PC_STATE_BLOCK
{
    BYTE    ab00[8];        // +00
    DWORD   dw08;           // +08
    BYTE    ab0C[9];        // +0C .. +14
    BYTE    pad15[3];       // +15
};

C_ASSERT(sizeof(PC_STATE_BLOCK) == 0x18);

// The make-stuff block of a player (+0x2210; ctor sub_4DD8F0, reset sub_4DD990, dtor
// sub_4DE6A0): reset by slots 214 / 358 / 415, CMakeStuff_Compound and sub_506740 /
// sub_506E20. The elements of the first vector are freed by the reset; the second is only
// emptied. Five {0xFF, 0, 0} entries follow.
#pragma pack(push, 1)
struct PC_MAKESTUFF_ENTRY
{
    DWORD   dwSlot;         // +0 0xFF when unset
    DWORD   dw4;            // +4
    DWORD   dw8;            // +8
};

struct PC_MAKESTUFF_STATE
{
    PC_MAKESTUFF_STATE();
    ~PC_MAKESTUFF_STATE();
    // sub_4DD990 (block in esi): every value back to 0 (the slots to 0xFF), the elements of the
    // first vector freed, both vectors emptied.
    void Reset();

    BYTE                    by00;           // +00
    BYTE                    by01;           // +01
    DWORD                   dw02;           // +02
    DWORD                   dw06;           // +06
    DWORD                   dw0A;           // +0A
    DWORD                   dw0E;           // +0E
    std::vector<PC_MAKESTUFF_ENTRY*> vecOwned; // +12 the new'd entries (freed by Reset)
    std::vector<PC_MAKESTUFF_ENTRY> vec22;   // +22 the rondo stacks (CMakeStuff_ResolveMaterial)
    PC_MAKESTUFF_ENTRY      aEntry[5];      // +32
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(PC_MAKESTUFF_STATE, vecOwned) == 0x12);

C_ASSERT(FIELD_OFFSET(PC_MAKESTUFF_STATE, vec22) == 0x22);

C_ASSERT(FIELD_OFFSET(PC_MAKESTUFF_STATE, aEntry) == 0x32);

C_ASSERT(sizeof(PC_MAKESTUFF_STATE) == 0x6E);

// The chat limiter of a player (+0x1FA0; slot 398 refuses a chat while +04 is not reached,
// then asks Check): four messages within 4 s or six within 10 s block the chat for 10 s.
struct PC_CHAT_LIMITER
{
    BYTE    by00;           // +00
    BYTE    pad01[3];       // +01
    DWORD   dwBlockedUntil; // +04 the tick count until which chat is refused
    DWORD   dwFirstShort;   // +08 the first message of the 4 s window
    DWORD   dwFirstLong;    // +0C the first message of the 10 s window
    BYTE    byShortCount;   // +10
    BYTE    byLongCount;    // +11
    BYTE    pad12[2];       // +12

    // sub_4DDAE0 (limiter in esi): 1 when the message may be sent.
    BYTE Check();
};

C_ASSERT(sizeof(PC_CHAT_LIMITER) == 0x14);

// The look of another object a player takes (+0x21A0, 0x34): the reference object (NULL when
// the player looks like himself), the fixed walk / run speeds (CGObjChar::UpdateSpeed reads
// +04 / +08 / +0C) and nine DWORDs (item IDs; the nonzero ones
// are written by PCTransform_Write).
struct PC_TRANSFORM
{
    RefObjCommon*   pRefObj;            // +00
    BYTE            bFixedSpeed;        // +04
    BYTE            by05;               // +05 written after the ID of a player look
    BYTE            pad06[2];           // +06
    float           fWalkSpeed;         // +08
    float           fRunSpeed;          // +0C
    DWORD           adwItem[9];         // +10
};

C_ASSERT(sizeof(PC_TRANSFORM) == 0x34);

// The value types of the containers of CGObjPC whose elements are not known yet.
struct PC_MAP2030_VALUE
{
    DWORD   dw00;           // +0
    DWORD   dw04;           // +4
};

struct PC_LIST2194_ENTRY
{
    DWORD   adw[3];         // +0
};

// ---------------------------------------------------------------------------------------------
// CGObjPC (vftable 0xAF59FC, 427 slots; CBase at +4 with vftable 0xAF60AC): runtime class
// 0xADE9B8 ("CGObjPC", base CGObjChar). The pool is s_Pool (0xCD3A20, 500 objects, "CGObjPC");
// the factory's getter is GObjPool_NewPC (sub_4DE260). Overridden slots keep the names and the
// signatures of the base classes; the new slots 397 .. 426 are vfNNN with neutral DWORD
// arguments (counts from the retn of each body) until their parts name them. The address after
// each slot is the body in the vftable; bodies of other parts are named by IDA there.

class CGObjPC : public CGObjChar
{
    BS_DECLARE_RUNTIME_CLASS(CGObjPC)                   // CBase slot 0 (0x4DE250)

public:
    // CGObjPC::ctor (0x4DE300)
    CGObjPC();
    // CGObjPC::dtor (CBase slot 1 CGObjPC::vf01 0x4F83E0, GS37)
    virtual ~CGObjPC();

    virtual void Reset();                                   // 0 0x4DE9B0 sub_4DE9B0
    virtual DWORD GetJID();                                 // 2 0x4E5920
    virtual const char* GetNickName();                      // 60 0x4DDC50 GObjPC.cpp
    virtual BYTE IsTargeting();                             // 70 0x4F0550
    virtual BYTE GetJobState();                             // 71 0x4DDC80 GObjPC.cpp
    virtual BYTE GetTeleportState();                        // 72 0x4DDC90 GObjPC.cpp
    virtual BYTE GetMaxLevel();                             // 74 0x4EF470
    virtual int GetPartyInfo(DWORD dwArg1);                 // 76 0x4F09D0
    // 84 0x4EC930
    virtual int ShowMenu(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4, DWORD dwArg5,
                         DWORD dwArg6, DWORD dwArg7, DWORD dwArg8);
    virtual void TerminateMenu();                           // 85 0x4ECB60
    virtual int GetMenuContext();                           // 86 0x4ECBB0
    virtual int CompareGold(DWORD dwArg1);                  // 90 0x4ECB70
    virtual BOOL OffsetGold(__int64 nAmount, int nReason, int nArg3, int nArg4); // 91 0x4E4B60
    // 92 0x4E5250
    virtual BOOL OffsetExpPoint(int nArg1, DWORD dwValue, int nArg3, int nArg4, int nArg5,
                                int nArg6);
    virtual BOOL OffsetSkillPoint(DWORD dwArg1, DWORD dwArg2); // 93 0x4E4C60
    virtual BOOL GetGuildName(std::string* pstrName);       // 94 0x4EA640
    virtual int GetPCGuildMemberAverageLevel();             // 95 0x4ECE50
    virtual int GetPCGuildMemberHighestLevel();             // 96 0x4ECE60
    virtual int GetQuestData(DWORD dwArg1);                 // 97 0x4ECE70
    virtual int PrepareQuestData(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 98 0x4ECE90
    virtual int PrepareClosedQuestData(DWORD dwArg1);       // 99 0x4ECEB0
    virtual int SaveClearQuestNow(DWORD dwArg1);            // 100 0x4ECED0
    virtual BYTE GetQuestStatus(DWORD dwArg1);              // 101 0x4ECEF0
    virtual BYTE GetQuestStatusByName(DWORD dwArg1);        // 102 0x4ECF10
    // 103 0x4ECF50
    virtual BOOL UpdateQuestStatus(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4);
    virtual BOOL SaveQuestNow(DWORD dwArg1);                // 104 0x4ECF80
    virtual WORD GetQuestAchievementCount(DWORD dwArg1);    // 105 0x4ECFA0
    virtual int GetQuestEndDate(DWORD dwArg1, DWORD dwArg2); // 106 0x4ECFC0
    virtual WORD GetQuestAchievementCountByName(DWORD dwArg1); // 107 0x4ECFE0
    virtual BOOL AddQuestAchievementCount(DWORD dwArg1);    // 108 0x4ED000
    virtual BOOL SetQuestAchievementCount(DWORD dwArg1, DWORD dwArg2); // 109 0x4ED030
    virtual BYTE GetRecvQuestCount();                       // 110 0x4ED020
    // 111 0x4ED050
    virtual BOOL UpdateQuestContentsString(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4,
                                           DWORD dwArg5, DWORD dwArg6, DWORD dwArg7, DWORD dwArg8,
                                           DWORD dwArg9);
    virtual BOOL UpdateQuestStartDataAll(DWORD dwArg1);     // 112 0x4ED0C0
    // 113 0x4ED090
    virtual BOOL UpdateQuestTimeLimit(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4);
    virtual BOOL UpdateQuestNpcID(DWORD dwArg1, DWORD dwArg2); // 114 0x4ED0E0
    virtual BOOL SendQuestEventMessage(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 115 0x4ED4A0
    virtual BOOL SendQuestNpcChat(DWORD dwArg1, DWORD dwArg2); // 116 0x4ED180
    virtual BOOL SendQuestStartTimeBar(DWORD dwArg1, DWORD dwArg2); // 117 0x4ED1F0
    virtual BOOL SendQuestCatchMobResult(DWORD dwArg1, DWORD dwArg2); // 118 0x4ED240
    virtual int IsCatchMob(DWORD dwArg1);                   // 119 0x4ED290
    virtual int DeleteMobForCatchQuest(DWORD dwArg1, DWORD dwArg2); // 120 0x4ED310
    virtual int SpawnCatchCOSForCatchQuest(DWORD dwArg1, DWORD dwArg2); // 121 0x4ED3F0
    virtual int SearchHaveCatchMob(DWORD dwArg1);           // 122 0x4ED430
    virtual BOOL DeleteCatchCOS(DWORD dwArg1);              // 123 0x4ED450
    virtual BOOL SetInsDungeonInfo(DWORD dwArg1, DWORD dwArg2); // 126 0x4ED460
    virtual int GetInsDungeonInfo(DWORD dwArg1);            // 127 0x4ED470
    virtual BOOL SetEventResultInfo(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 128 0x4ED480
    virtual BYTE GetEventResultInfo(DWORD dwArg1, DWORD dwArg2); // 129 0x4ED490
    virtual int GetVolatileQuestData(DWORD dwArg1);         // 131 0x4ED4E0
    virtual int GetVolatileEventData(DWORD dwArg1);         // 132 0x4ED500
    // 133 0x4ED520
    virtual int RegisterSpot_Object(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4,
                                    DWORD dwArg5);
    // 134 0x4ED5D0
    virtual int RegisterSpot_Position(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4,
                                      DWORD dwArg5, DWORD dwArg6, DWORD dwArg7);
    virtual BOOL UnregisterSpot(DWORD dwArg1);              // 135 0x4ED640
    virtual BOOL UnregisterSpotByQuest(DWORD dwArg1);       // 136 0x4ED660
    // 137 0x4ED680
    virtual int InquireSameItem(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4,
                                DWORD dwArg5);
    virtual BYTE FindEmptySlotNum(DWORD dwArg1, DWORD dwArg2); // 138 0x4ED880
    // 139 0x4EE370
    virtual int AddItem_EXT(int nArg1, const char* pszCodeName, int nCount, DWORD* pdwResult,
                            int nArg5, int nArg6, int nArg7, int nArg8, int nArg9, int nArg10,
                            int nArg11, int nArg12);
    // 140 0x4EEB70
    virtual int DelItem_EXT(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4, DWORD dwArg5,
                            DWORD dwArg6);
    virtual int MutateItemAt(DWORD dwArg1, DWORD dwArg2);   // 141 0x4EFB60
    virtual int CompareMyAndGuildMaster();                  // 142 0x4E4B30
    virtual BOOL QB_ForceBlockOperation(DWORD dwArg1);      // 143 0x4DDD10 GObjPC.cpp
    virtual BOOL QB_ReleaseBlockedJob(DWORD dwArg1);        // 144 0x4DDD20 GObjPC.cpp
    virtual int QB_IsBlocked(DWORD dwFlag);                 // 145 0x4DDD30 GObjPC.cpp
    virtual BYTE GetCurArmorType(DWORD dwArg1);             // 146 0x4EEF20
    virtual void SaveCurPosAsLastTelPosition();             // 153 0x4E0250
    virtual BOOL GetEquipedWeaponType(DWORD dwArg1, DWORD dwArg2); // 154 0x4EF000
    virtual void RefreshEventGuideData();                   // 155 0x4EF030
    virtual BOOL BackupData(int nArg1, int nArg2);          // 157 0x4E64D0
    virtual CMsg* AllocMsgForPeer(WORD wOpcode);            // 158 0x4E0830
    virtual BOOL SendMsgToPeer(CMsg* pMsg);                 // 159 0x4E0860
    virtual int IsFirstTalkMenuEnable();                    // 162 0x4F0730
    virtual void ShowFirstTalkMenu();                       // 163 0x4F05D0
    virtual BOOL EnableTalkMenuItem(DWORD dwArg1, DWORD dwArg2); // 164 0x4F0490
    virtual void ResetQuestBlock();                         // 165 0x4F03B0
    virtual int RegisterNPCInteractionBlock(DWORD dwArg1, DWORD dwArg2); // 166 0x4F03C0
    virtual int UnregisterNPCInteractionBlock(DWORD dwArg1, DWORD dwArg2); // 167 0x4F03E0
    virtual int IsInteractionAble(DWORD dwArg1);            // 168 0x4F0400
    virtual BOOL ChattingByProxy(DWORD dwArg1);             // 169 0x4C48D0 sub_4C48D0
    virtual BOOL ChattingByProxyArg(DWORD dwArg1, DWORD dwArg2); // 170 0x4C4940 sub_4C4940
    virtual BOOL SetCharacterState(DWORD dwArg1, DWORD dwArg2); // 171 0x4F0AD0
    virtual WORD ExpandInventory(DWORD dwArg1, DWORD dwArg2); // 173 0x4E1910
    virtual WORD ExpandInventory2(DWORD dwArg1);            // 174 0x4E19D0
    virtual int IsUsingBunusTimeOfGoldTimeItem();           // 175 0x4F1030
    virtual int IsPremiumItemPlayState();                   // 176 0x4F1080
    virtual int IsQuestByCompositeItem(DWORD dwArg1);       // 177 0x4F0F30
    virtual int UseQuestByCompositeItem(DWORD dwArg1);      // 178 0x4F0F70
    virtual BYTE GetRemainCountOfQuestByCompositeItem(DWORD dwArg1); // 179 0x4F0FD0
    virtual BYTE GetMaxCountOfQuestByCompositeItem(DWORD dwArg1); // 180 0x4F1000
    virtual int GetCurSelectedObj();                        // 185 0x4ED300
    virtual int IHaveTradeItem();                           // 186 0x4EC890
    virtual int IHaveCart();                                // 187 0x4EC8A0
    virtual int GetWorldLayerEventHandlers2();              // 188 0x4EC8B0
    virtual int IHaveMercenary();                           // 189 0x4DDC70 GObjPC.cpp
    virtual BOOL BanToDefaultWorld(DWORD dwArg1);           // 190 0x4F1190
    virtual int EnterScriptMode(DWORD dwArg1, DWORD dwArg2); // 196 0x4F12B0
    // 199 0x4F15B0
    virtual int CountEmptyInventory(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4);
    virtual BOOL EngageBuffSkill(DWORD dwArg1, DWORD dwArg2); // 200 0x4F1800
    virtual int PostTempleReputationSetReq(std::string strArg1, DWORD dwArg2); // 201 0x4F1640
    virtual int PostTempleReputationCheckReq(std::string strArg1); // 202 0x4F1740
    virtual void NotifyClientAPIconStatus();                // 203 0x51ABB0
    virtual int IsActiveBuff(DWORD dwArg1);                 // 204 0x4F1920
    virtual int GetRemainSkillPoint();                      // 205 0x4DDD00 GObjPC.cpp
    // 206 0x4EC8C0
    virtual int ShowRewardWindow(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4);
    virtual int IsAccomplishedCollectionBook_Theme(DWORD dwArg1); // 207 0x4F2AB0
    virtual int IsAccomplishedCollectionBook_Theme2(DWORD dwArg1); // 208 0x4F2A90
    virtual int IsRegisteredCollectionBook_Item(DWORD dwArg1, DWORD dwArg2); // 209 0x4F2AF0
    virtual int IsRegisteredCollectionBook_Item2(DWORD dwArg1); // 210 0x4F2AD0
    // 212 0x4E0DC0
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);
    virtual void FreeToPool(CGObj** ppObj);                 // 213 0x4DE2A0 GObjPC.cpp
    virtual void Release();                                 // 214 0x4DEC10
    virtual void PostInitialize();                          // 215 0x4E2EC0
    virtual BYTE OnDecayed();                               // 218 0x4E6F40
    virtual int CanChangeRegion(DWORD dwArg1, DWORD dwArg2); // 220 0x4EB220
    virtual int CanEnterProxyTerrain() { return 1; }        // 221 0x5ECFD0 ReturnConst_1_3
    // 222 0x4DF590
    virtual int MoveTo(DWORD* pdwWorldRegion, WORD wRegionID, float x, float y, float z, int nMode);
    virtual void SetID64(__int64 nID64);                    // 223 0x699D80 sub_699D80
    virtual __int64 GetID64();                              // 224 0x4DDCC0 GObjPC.cpp
    virtual void WriteAvailableInteractions(DWORD dwArg1, CMsg* pMsg); // 227 0x4EF0C0
    virtual void SetRegion(void* pRegion);                  // 235 0x4E6FE0
    virtual BYTE ReadMoveState(CMsg* pMsg);                 // 291 0x4E6130
    virtual void WriteMoveState(CMsg* pMsg, BYTE byValue);  // 292 0x4E6040
    virtual void WriteStateToStream(CByteStream* pStream, int nMode); // 293 0x4E5B00
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294 0x4E5A10
    virtual void SetRegionLink(void* pLink, DWORD dwArg2);  // 299 0x4E6F60
    virtual void StopMove(float fAngle, int nArg2);         // 300 0x4EF340
    virtual void SetSpeedMode(BYTE byMode);                 // 303 0x4EC820
    virtual BOOL IsMoving();                                // 304 0x4EF380
    virtual int MoveBy(const Vector3* pStep);                 // 305 0x4EF300
    virtual int DieDefault();                               // 306 0x529B10
    virtual int DieInSiege();                               // 307 0x52CDB0
    virtual int UseTeleport(const DWORD* pTarget, int nFlag); // 309 0x4EF480
    virtual void WriteVitalInfo(BYTE byMode, CMsg* pMsg);   // 310 0x4E6330
    virtual void OnDeath(DWORD dwArg1);                     // 311 0x4E67E0
    virtual int OffsetItemDurability(DWORD dwArg1, DWORD dwArg2); // 312 0x4E7100
    virtual BYTE SendVitalChange();                         // 313 0x4E3F30
    // 317 0x52AA30
    virtual int TakeDamageDefault(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5);
    // 318 0x52D860
    virtual int TakeDamageInSiege(int nArg1, int nArg2, int nArg3, int nArg4, int nArg5);
    virtual void BackupDB(int nArg1, int nArg2, DWORD dwGameID); // 320 0x4E63F0
    virtual int vf321();                                    // 321 0x4DDCD0 GObjPC.cpp
    virtual void OnDamageDealt(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 322 0x4E27C0
    virtual void NotifyRelations(DWORD dwFlags);            // 323 0x4EBD50
    virtual int vf329(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 329 0x4E8F20
    virtual int vf330(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 330 0x4E8FC0
    virtual int GetRefObjDword250();                        // 332 0x4E6F30
    virtual int vf333(DWORD dwArg1);                        // 333 0x4F0320
    virtual void SendCharStats();                           // 334 0x4EBE30
    virtual int IsGM();                                     // 335 0x4E5950
    virtual int IsRiding();                                 // 336 0x4DDCA0 GObjPC.cpp
    virtual int IsTraderSideJob();                          // 337 0x4E59C0
    virtual int IsThiefSideJob();                           // 338 0x4E59E0
    virtual int IsJobEnemy(DWORD dwArg1);                   // 339 0x4EB5C0
    virtual int GetUserExtra4(DWORD dwArg1);                // 340 0x4E5980
    virtual int GetUserExtra3(DWORD dwArg1);                // 341 0x4E59A0
    virtual void SetAsyncQueryPending(BYTE byValue);        // 342 0x4E0A60
    virtual void LoadRefParams(DWORD dwArg1);               // 346 0x4E3200
    virtual int vf347();                                    // 347 0x4EAE50
    virtual int CreateInventory(DWORD dwArg1);              // 349 0x4E12E0
    virtual BOOL InventoryHasItem();                        // 351 0x4DDCF0 GObjPC.cpp
    virtual int CreateAvatarInventory(DWORD dwArg1);        // 352 0x4E1340
    virtual void OnCmd(CMsg* pMsg);                         // 358 0x4ECBC0
    virtual BOOL IsCasting();                               // 360 0x4EF880
    virtual void RegenerateHPMP();                          // 362 0x4E2990
    virtual void OnTick1s();                                // 364 0x4EB780
    virtual void OnTick10s();                               // 365 0x4EB7A0
    virtual void OnTick60s();                               // 366 0x4EB7C0
    virtual void OnTick600s();                              // 367 0x4EB850
    virtual void ReleaseRelations();                        // 370 0x4EBD90
    virtual int HasAmmo();                                  // 371 0x4EC510
    virtual int vf372();                                    // 372 0x4EC5A0
    virtual void OnAsyncQueryResult(DWORD dwArg1, DWORD dwArg2); // 373 0x4E9440
    virtual int vf374();                                    // 374 0x4DDD50 GObjPC.cpp
    virtual int vf375(DWORD dwArg1);                        // 375 0x4DDBA0 GObjPC.cpp
    virtual int DispatchMsg(CMsg* pMsg);                    // 376 0x50EEE0
    virtual void StorageOperation(DWORD dwArg1);            // 386 0x50F5C0
    virtual WORD CheckPickItem(DWORD dwArg1);               // 387 0x526AC0
    virtual int OnTownGuardCreated();                       // 391 0x4DF9E0
    virtual int vf392(DWORD dwArg1);                        // 392 0x4F1230
    virtual int CheckAttackableDefault(int nArg1, int nArg2, int nArg3); // 394 0x5293A0
    virtual int CheckAttackableInSiege(int nArg1, int nArg2, int nArg3); // 395 0x52BF90
    virtual int vf397(DWORD dwArg1);                        // 397 0x4E5960
    // 0x4F0C20 (no argument, plain retn): the chat limiter m_ChatLimiter of a region chat
    // (CGObjChar::vf382).
    virtual int CheckChatLimit();                           // 398 0x4F0C20
    virtual int vf399();                                    // 399 0x4EC5D0
    virtual int vf400(DWORD dwArg1);                        // 400 0x4EC600
    virtual int vf401(DWORD dwArg1, DWORD dwArg2);          // 401 0x529770
    virtual int vf402(DWORD dwArg1, DWORD dwArg2);          // 402 0x52CA40 (jumps to 401)
    virtual int vf403(DWORD dwArg1);                        // 403 0x52B6D0
    virtual int vf404(DWORD dwArg1);                        // 404 0x52DA50
    virtual int vf405(DWORD dwArg1);                        // 405 0x52BC10
    virtual int vf406(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 406 0x52BC90
    virtual int vf407(DWORD dwArg1, DWORD dwArg2);          // 407 0x52BD70
    virtual int vf408() { return 0; }                       // 408 0x559C70 ReturnConst_0_6
    virtual int vf409(DWORD dwArg1, DWORD dwArg2);          // 409 0x528F30
    virtual int vf410(DWORD dwArg1);                        // 410 0x528CF0
    virtual int vf411(DWORD dwArg1, DWORD dwArg2);          // 411 0x528E90
    virtual int vf412() { return 0; }                       // 412 0x559C70 ReturnConst_0_6
    virtual int vf413(DWORD dwArg1, DWORD dwArg2);          // 413 0x528F30
    virtual int vf414(DWORD dwArg1, DWORD dwArg2);          // 414 0x4EB670
    virtual int vf415();                                    // 415 0x52AA90
    virtual int vf416();                                    // 416 0x52D9B0
    virtual int vf417();                                    // 417 0x52B030
    virtual int vf418();                                    // 418 0x52DA30
    virtual int vf419(DWORD dwArg1, DWORD dwArg2);          // 419 0x4EF120
    // 420 0x4EA6A0 (GObjPC_Exp.cpp): the experience of a killed character for the damage.
    virtual int GainKillExp(CGObjChar* pTarget, DWORD dwDamage, float fRate, int nFlags);
    virtual int vf421(DWORD dwArg1, DWORD dwArg2);          // 421 0x4EAC40
    virtual int vf422(DWORD dwArg1);                        // 422 0x50F1A0
    virtual int vf423(DWORD dwArg1);                        // 423 0x4ED100
    virtual void vf424(DWORD dwEventID, BYTE byNext, DWORD dwShare02); // 424 0x4ED120
    virtual BOOL vf425(GOBJ_PARTY_SHARE* pShare, DWORD dwEventID); // 425 0x4ED160
    virtual void vf426();                                   // 426 0x4EBE20

    // The storage operation handlers of g_apfnPCStorageOp (GObjPC_StorageManipulator.cpp; the
    // table is filled by the dynamic initializer of GObjPC_StorageOp.cpp). The operations of
    // each handler follow its address.
    WORD StorageOp_MoveItem(STORAGE_UPDATE* pUpdate);              // 0x523860 0x00 / 0x10
    WORD StorageOp_MoveAlliedStorage(STORAGE_UPDATE* pUpdate);     // 0x523AA0 0x1A / 0x1B
    WORD StorageOp_ChestMoveItem(STORAGE_UPDATE* pUpdate);         // 0x523EC0 0x01
    WORD StorageOp_ChestToInventory(STORAGE_UPDATE* pUpdate);      // 0x524090 0x03
    WORD StorageOp_InventoryToChest(STORAGE_UPDATE* pUpdate);      // 0x524160 0x02
    WORD StorageOp_GuildChestGold(STORAGE_UPDATE* pUpdate);        // 0x5243D0 0x20 / 0x21
    WORD StorageOp_InventoryToGuildChest(STORAGE_UPDATE* pUpdate); // 0x524510 0x1E
    WORD StorageOp_GuildChestToInventory(STORAGE_UPDATE* pUpdate); // 0x5247D0 0x1F
    WORD StorageOp_GuildChestMoveItem(STORAGE_UPDATE* pUpdate);    // 0x5248A0 0x1D
    WORD StorageOp_PickItem(STORAGE_UPDATE* pUpdate);              // 0x526090 0x06 / 0x11
    WORD StorageOp_DropItem(STORAGE_UPDATE* pUpdate);              // 0x5264E0 0x07 / 0x12 / 0x17
    WORD StorageOp_BuySilkmallItem(STORAGE_UPDATE* pUpdate);       // 0x526610 0x18
    WORD StorageOp_BuyItem(STORAGE_UPDATE* pUpdate);               // 0x5266A0 0x08 / 0x13 / 0x2B
    WORD StorageOp_SellItem(STORAGE_UPDATE* pUpdate);              // 0x5267F0 0x09 / 0x14
    WORD StorageOp_TradeAddItem(STORAGE_UPDATE* pUpdate);          // 0x526910 0x04
    WORD StorageOp_TradeRemoveItem(STORAGE_UPDATE* pUpdate);       // 0x526A50 0x05
    WORD StorageOp_DropGold(STORAGE_UPDATE* pUpdate);              // 0x526B00 0x0A
    WORD StorageOp_ChestGold(STORAGE_UPDATE* pUpdate);             // 0x526CE0 0x0B / 0x0C
    WORD StorageOp_TradeSetGold(STORAGE_UPDATE* pUpdate);          // 0x526E20 0x0D
    WORD StorageOp_AvatarItem(STORAGE_UPDATE* pUpdate);            // 0x526ED0 0x23 / 0x24
    WORD StorageOp_PushToLinkedStorage(STORAGE_UPDATE* pUpdate);   // 0x526F20 0x27
    WORD StorageOp_PopFromLinkedStorage(STORAGE_UPDATE* pUpdate);  // 0x527090 0x28
    WORD StorageOp_CheckItemData(STORAGE_UPDATE* pUpdate);         // 0x527180 0x2A

    static CChunkAllocatorST<CGObjPC>   s_Pool;                 // 0xCD3A20

public:
    DWORD                       m_bTalking;         // +1CA0 1 when a talk starts (slot 227)
    DWORD                       m_dw1CA4;           // +1CA4
    __int64                     m_nChestGold;       // +1CA8 the gold of the chest
    DWORD                       m_dw1CB0;           // +1CB0
    DWORD                       m_dw1CB4;           // +1CB4
    void*                       m_pParty;           // +1CB8 the party (+08 ID, +10 flags)
    void*                       m_pGuildMember;     // +1CBC the guild member / guild
    DWORD                       m_dwTradeID;        // +1CC0 0 without a trade
    void*                       m_pStall;           // +1CC4 the stall (FleaMarket.h)
    DWORD                       m_dw1CC8;           // +1CC8
    CTrainingCampCommon*        m_pTrainingCamp;    // +1CCC
    DWORD                       m_dwPartyMatchingID; // +1CD0
    DWORD                       m_dw1CD4;           // +1CD4
    float                       m_fExpRate;         // +1CD8
    float                       m_fSpRate;          // +1CDC
    DWORD                       m_dwLostExp;        // +1CE0 the lost experience
    int                         m_nLockCount;       // +1CE4 the counted Unlock (Transaction.h)
    CGObjPC_COSManager          m_COSManager;       // +1CE8
    CPotionRecovery             m_PotionRecovery;   // +1D58 slots 212 / 214 / 415
    CGStorage                   m_Chest;            // +1D74 GOBJ_STORAGE_CHEST
    CGObjPC_QuestManager        m_QuestManager;     // +1D98
    CGObjPC_SpotManager         m_SpotManager;      // +1DE8
    CTimedJobManagerForPC       m_TimedJobMgr;      // +1DFC slot 374
    PC_STATIC_AVATAR            m_StaticAvatar;     // +1F20
    PC_STATE_BLOCK              m_StateBlock;       // +1F28 CGObj::m_pLifeState
    PC_BLOCK_1F40               m_Block1F40;        // +1F40
    PC_CHAT_LIMITER             m_ChatLimiter;      // +1FA0 slot 398
    PC_TRIJOB_BLOCK             m_Trijob;           // +1FB4
    WMGR::CWhisperManager       m_WhisperMgr;       // +1FC0
    CGStorage                   m_GuildChest;       // +1FD8 GOBJ_STORAGE_GUILD_CHEST
    DWORD                       m_dw1FFC;           // +1FFC
    __int64                     m_nGuildChestGold;  // +2000 the gold of the guild chest
    CBuyBackList                m_BuyBackList;      // +2008
    DWORD                       m_adw2018[6];       // +2018
    std::map<DWORD, PC_MAP2030_VALUE> m_map2030;    // +2030 (its size +0x2038 is tested)
    DWORD                       m_dw203C;           // +203C
    STORAGE_UPDATE              m_StorageUpdate;    // +2040
    DWORD                       m_dw2178;           // +2178
    DWORD                       m_dw217C;           // +217C
    DWORD                       m_dw2180;           // +2180 sub_4EB3F0
    DWORD                       m_dw2184;           // +2184
    DWORD                       m_adw2188[3];       // +2188 (LogBuilder.h)
    std::list<PC_LIST2194_ENTRY> m_lst2194;         // +2194
    PC_TRANSFORM                m_Transform;        // +21A0 slot 294 writes it when set
    DWORD                       m_dw21D4;           // +21D4 the DWORD of the 0x30B8 notice
    CDBRecord*                  m_pRecord21D8;      // +21D8 (AQ_StorageExpander kind 3)
    COpenMarketAgent            m_OpenMarketAgent;  // +21DC
    BYTE                        m_byFreeBattleTeam; // +21EC 1 .. 5 in a free battle team
    BYTE                        m_pad21ED[3];       // +21ED
    std::vector<DWORD>          m_vec21F0;          // +21F0
    std::vector<DWORD>          m_vec2200;          // +2200
    PC_MAKESTUFF_STATE          m_MakeStuff;        // +2210
    BYTE                        m_pad227E[2];       // +227E
    float                       m_fDropRate;        // +2280 the drop / pet experience rate
    GOBJ_PLACE                  m_Place2284;        // +2284 (w0A not set by the ctor)
    DWORD                       m_dw229C;           // +229C
    DWORD                       m_dw22A0;           // +22A0
    GObjPCTokenMap              m_mapToken;         // +22A4
    std::vector<AlchemyMeritOp*> m_vecAlchemyMeritOp; // +22B0 AlchemyMeritOp.h
    PC_BLOCK_22C0               m_Block22C0;        // +22C0
    CPCClientConfig             m_ClientConfig;     // +22D0
    BYTE                        m_pad22FF;          // +22FF
    DWORD                       m_dw2300;           // +2300
    DWORD                       m_dw2304;           // +2304
};

C_ASSERT(FIELD_OFFSET(CGObjPC, m_bTalking) == 0x1CA0);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_nChestGold) == 0x1CA8);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_pParty) == 0x1CB8);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_fExpRate) == 0x1CD8);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_COSManager) == 0x1CE8);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_PotionRecovery) == 0x1D58);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_Chest) == 0x1D74);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_QuestManager) == 0x1D98);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_SpotManager) == 0x1DE8);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_TimedJobMgr) == 0x1DFC);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_StaticAvatar) == 0x1F20);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_StateBlock) == 0x1F28);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_Block1F40) == 0x1F40);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_ChatLimiter) == 0x1FA0);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_Trijob) == 0x1FB4);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_WhisperMgr) == 0x1FC0);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_GuildChest) == 0x1FD8);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_nGuildChestGold) == 0x2000);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_BuyBackList) == 0x2008);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_map2030) == 0x2030);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_StorageUpdate) == 0x2040);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_dw2178) == 0x2178);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_lst2194) == 0x2194);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_Transform) == 0x21A0);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_pRecord21D8) == 0x21D8);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_OpenMarketAgent) == 0x21DC);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_byFreeBattleTeam) == 0x21EC);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_vec21F0) == 0x21F0);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_vec2200) == 0x2200);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_MakeStuff) == 0x2210);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_fDropRate) == 0x2280);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_Place2284) == 0x2284);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_mapToken) == 0x22A4);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_vecAlchemyMeritOp) == 0x22B0);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_Block22C0) == 0x22C0);

C_ASSERT(FIELD_OFFSET(CGObjPC, m_ClientConfig) == 0x22D0);

C_ASSERT(sizeof(CGObjPC) == 0x2308);

// sub_4DE260 (the factory's TypeID 1-1): GObjPool_NewPC (GObjFactory.h), GObjPC.cpp.

// The party of a player (+0x1CB8; BYTE +0x10 bit 0: the experience is shared, bit 1: the items,
// DWORD +0x0C the JID of the master, +0x1C the member count). pChar must be a player.
inline BYTE* GObjPC_GetParty(CGObjChar* pChar)
{
    return (BYTE*)static_cast<CGObjPC*>(pChar)->m_pParty;
}

// sub_5BCF30: CParty::GiveHwanPoints (Party.h).

// ---------------------------------------------------------------------------------------------
// Helpers of the CGObjPC parts in GObjPC.cpp (inlined members of other classes that the
// compiler emitted here)

// sub_4DD590 (TypeID in eax; CGObjCOS_Assaulter::vf356, sub_546E60, sub_547C70): COS 1-2-3-8.
BOOL TypeID_Is1_2_3_8(const WORD* pwTypeID);

// sub_4DD5D0 (key in eax, object in ecx; sub_4E72A0): the map +0x20 of the object has an
// element at or after the key (lower_bound, not find).
BOOL Map20_HasLowerBound(void* pObj, DWORD dwKey);

// sub_4DD620 (set in eax; sub_4F14C0): the first entry whose service has kind 10 (slot 26) and
// the value 0x706874 (slot 29), NULL when there is none.
GOBJ_SERVICE_ENTRY* GObjServiceSet_FindKind10Entry(GOBJ_SERVICE_SET* pSet);

// sub_4DD6B0 (stream in eax, look in ecx; CGObjPC::vf294, sub_4F0040, sub_4F00F0): the ID of
// the reference object; for a player look (1-1-1 with bit 1) also +05 and the nonzero DWORDs of
// adwItem behind their count.
void PCTransform_Write(CByteStream* pStream, const PC_TRANSFORM* pTransform);

// sub_4DD770 (index in eax, item in ecx; sub_4EDD20): Desc of Params[nIndex] of the reference
// item (RefObjItem), NULL for an index from 20 on or an item without reference.
const char* GItem_GetRefParamDesc(int nIndex, CGObj* pItem);

// sub_4DDBC0 (__thiscall on the text; the object pushed; sub_4E73D0, sub_5122B0): the text as a
// std::string to sub_4F9980 with the record of the object.
void GObj_PassTextToRecord(const char* pszText, CGObj* pObj);

// sub_4DDDC0 (object in eax; CGObjPC::vf391, sub_4E4170, sub_5E3A20): the element count of the
// std::vector of 4-byte elements at +0x3C of the object.
int Vector3C_Size(const void* pObj);

// sub_4DDDE0 (__thiscall; CQue_CGObjNPCNPC::vf01, sub_4E4A10, sub_5DFCC0 ..): the value of the
// std::map<DWORD, void*> +0x14 for the key (the lower_bound helper checks the key: a find);
// NULL for key 0 or an unknown key.
void* Map14_GetAtLowerBound(void* pObj, DWORD dwKey);

// sub_4DDE40 (name in esi; game and player pushed; sub_4E73D0): the player under the name in the
// second name map of the game unless the name is there already.
void Game_AddPCName2(const char* pszName, CGame* pGame, CGObjPC* pPC);

// sub_4DDFC0 (name in edx, game in edi; sub_4E73D0): the name out of the second name map.
void Game_RemovePCName2(const char* pszName, CGame* pGame);

// sub_4DE0A0 (__thiscall; sub_4EDD20): bytes 0 / 1 / 2 and the DWORD +4 (shifted by 24) as one
// 64-bit value (edx:eax).
unsigned __int64 PackBytes3Dword(const BYTE* pData);

// sub_4DE0F0 (goods in eax; sub_4E73D0, sub_617A50): the package item of the shop goods (+04)
// has exactly one scrap.
BOOL ShopGoods_IsSingleScrap(const void* pGoods);

// 0x616E50 (IDA's j_STL_vector_Xran_74_2, goods in eax; sub_617A50): the first item object of
// the goods' vector at +0x2C, NULL when the vector is empty (the binary repeats the empty check
// of a checked [0]; it never throws).
CGItem* ShopGoods_GetFirstItem(const void* pGoods);

// sub_4DE120 (quantity in cx, stock in esi; sub_4E73D0, sub_6186D0, sub_865D50): the stock
// quantity of the record +0x18 (asserted without the update flag of the table), then its dirty
// bits cleared.
void ShopStock_SetQuantity(short nQuantity, void* pStock);

// sub_865D50 (stock in eax, count in dl; the silkmall packet 0x3167): the stock quantity less
// the count, 0 when it does not reach above the count. The caller ignores eax.
void ShopStock_ReduceQuantity(void* pStock, BYTE byCount);

// sub_4DE170 (count in ax, goods in esi; sub_4E73D0, sub_617A50, sub_6186D0, sub_618FE0): 1 for
// a single scrap of an item 3-3 (bit 1 clear) without data, else the count clamped to 1 .. 5.
BYTE ShopGoods_ClampBuyCount(short nCount, const void* pGoods);

// sub_4D8BF0 (__thiscall on the message; CGObjPC::vf386, CGObjCOS_Pet::vf386): the storage
// operation request: the operation byte, the fields of the operation (a table of the 44 cases),
// then the gold amount clamped (0x0A / 0x18: 100000000, else 1000000000) into the price block.
void Msg_ReadStorageUpdate(CMsg* pMsg, STORAGE_UPDATE* pUpdate);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC.cpp calls.

// GS38 (GObjPCRecord.cpp): sub_4F9980 (record in esi, the text by value): the NickName16 column
// of the CInstancePC record.
void Record_Sub4F9980(CInstanceObj* pRecord, std::string strText);

class CGItem;

class CGObjPC;

class CGameReferenceData;

// AlchemyMeritOp.cpp: the alchemy merit operations of a player (the vector +0x22B0 of CGObjPC,
// seven 8-byte objects made by GObjPC_CreateAlchemyMeritOps). Each one reads one value of an
// item (slot 0) and looks the merit of that value up in the merit table of its group (slots 1 /
// 2, CGameReferenceData). The classes have no destructor slot: the player frees them with
// operator delete.

// ---------------------------------------------------------------------------------------------
// AlchemyMeritOp (vftable 0xAF60B8, 4 slots): groups 3 .. 5. The derived classes override slot 0
// (ATTRGroupOp also slot 2); slots 1 .. 3 are shared.

class AlchemyMeritOp
{
public:
    explicit AlchemyMeritOp(DWORD dwGroup)
        : m_dwGroup(dwGroup)
    {
    }

    // AlchemyMeritOp::vf00 (0x4DDB80): no value.
    virtual __int64 GetValue(CGItem* pItem) { return 0; }                  // 0
    // AlchemyMeritOp::vf01 (0x4F2610): the merit of the value in the table of the group.
    virtual float GetMerit(int nCategory, BYTE byValue);                    // 1
    // AlchemyMeritOp::vf02 (0x4F25B0): the merit of the item's value, 0 for an item without a
    // category.
    virtual float GetItemMerit(CGItem* pItem);                              // 2
    // AlchemyMeritOp::vf03 (0x4F2530): 0 weapon, 1 armor, 2 accessory, 3 shield; any other item
    // is asserted and 4.
    virtual int GetCategory(CGItem* pItem);                                 // 3

    DWORD   m_dwGroup;      // +04 the index in the vector
};

C_ASSERT(sizeof(AlchemyMeritOp) == 8);

// RarityGroupOp (vftable 0xAF60CC): group 0.
class RarityGroupOp : public AlchemyMeritOp
{
public:
    RarityGroupOp() : AlchemyMeritOp(0) {}

    // RarityGroupOp::vf00 (0x4F24A0): Rarity of the reference item, 0 without one.
    virtual __int64 GetValue(CGItem* pItem);                                // 0
};

// OptLvGroupOp (vftable 0xAF60E0): group 1.
class OptLvGroupOp : public AlchemyMeritOp
{
public:
    OptLvGroupOp() : AlchemyMeritOp(1) {}

    // OptLvGroupOp::vf00 (0x4F24C0): the total OptLevel (GItem_GetOptLevel(pItem, 1, 0)).
    virtual __int64 GetValue(CGItem* pItem);                                // 0
};

// ATTRGroupOp (vftable 0xAF60F4): group 2.
class ATTRGroupOp : public AlchemyMeritOp
{
public:
    ATTRGroupOp() : AlchemyMeritOp(2) {}

    // ATTRGroupOp::vf00 (0x4F24E0): the Variance of the item record.
    virtual __int64 GetValue(CGItem* pItem);                                // 0
    // ATTRGroupOp::vf02 (0x4DDB90): always 0 (the variance is weighed per attribute by
    // GObjPC_CalcAlchemyMerit).
    virtual float GetItemMerit(CGItem* pItem) { return 0.0f; }              // 2
};

// ClassGroupOp (vftable 0xAF6108): group 6.
class ClassGroupOp : public AlchemyMeritOp
{
public:
    ClassGroupOp() : AlchemyMeritOp(6) {}

    // ClassGroupOp::vf00 (0x4F24F0): the class within the degree (ItemClass 1 .. 3, BYTE
    // arithmetic), 0 without a reference item.
    virtual __int64 GetValue(CGItem* pItem);                                // 0
};

// ---------------------------------------------------------------------------------------------
// The operations of a player

// OptLvGroupOp::ctor (0x4F2250, __stdcall; CGObjPC::vf212): the seven operations into
// m_vecAlchemyMeritOp in group order (Rarity, OptLv, ATTR, three AlchemyMeritOp, Class); a
// failed allocation is stored as NULL. 1.
BOOL __stdcall GObjPC_CreateAlchemyMeritOps(CGObjPC* pPC);

// sub_4F23C0 (player in edi; CGObjPC::vf214): every operation freed, the vector emptied.
void GObjPC_DeleteAlchemyMeritOps(CGObjPC* pPC);

// sub_4F2640 (__stdcall; sub_50B4E0): the alchemy merit of an item: the merits of the groups
// (but 2 and 5), the attribute merits weighed by the variance, the magic parameters weighed by
// group 4, the sum looked up in the table of group 5. 0 for an item that cannot be traded or
// has no category.
float __stdcall GObjPC_CalcAlchemyMerit(CGObjPC* pPC, CGItem* pItem);

// ---------------------------------------------------------------------------------------------
// Provided by GS107 (CGameReferenceData)

// sub_6BF560 (reference data in ecx, category in ebx; group, value pushed): the merit of the
// value in the merit table of the group (the float +0x20 of the category, 0 from category 4).
float GameReferenceData_GetAlchemyMerit(CGameReferenceData* pRef, int nCategory, DWORD dwGroup,
                                        BYTE byValue);

// GObjPC_Basic.cpp: the small slots of CGObjPC (command source, job, the world context
// controller, the ticks) and the equipment / cooldown helpers of 0x4E5920 .. 0x4EB850. The
// helpers other parts already call are declared where those parts declared them
// (GCharAutoCommandActor.h, GItemCOSSummoner.h, GItemEquip.h, GItemExpendable.h).

class CGObjPC;

class CGObjChar;

class CGItem;

class CGStorage;

class CGObjPC_COSManager;

class RefObjCommon;

// ---------------------------------------------------------------------------------------------
// Defined in GObjPC_Basic.cpp, not declared elsewhere yet

// sub_4E5940 (player in eax): byte 0x11 of the state block is 1.
BOOL GObjPC_IsStateByte11Set(CGObjPC* pPC);

// sub_4E67B0 (player in esi; CGObjPC::vf306 / vf307): the potion recoveries emptied, the
// asynchronous job of type 0 with (6, 6) removed, the DWORD +8 of the state block 0.
void GObjPC_ResetOnDie(CGObjPC* pPC);

// sub_4EAD80 (out in eax, player in ecx): the TypeID of the item in inventory slot 7 (the
// shield / second hand), 0 without one or for a broken one.
WORD* GObjChar_GetSlot7TypeID(WORD* pOut, CGObjChar* pChar);

// sub_4EADC0 (index in eax, player in edx, out in ecx): the TypeID of the equipment of the
// armour slot of the index (the table 0xC63F44: 0x80000000, 0, 2, 1, 4, 3, 5); 0 for an index
// above 6, an empty slot, an item that is not an equipment or a broken one.
WORD* GObjChar_GetArmorTypeID(int nIndex, CGObjChar* pChar, WORD* pOut);

// sub_4EAE20 (out in eax, player in ecx): the TypeID of the item in avatar slot 4, 0 without
// one.
WORD* GObjChar_GetAvatarSlot4TypeID(WORD* pOut, CGObjChar* pChar);

// sub_4EB590 (player in eax, value in esi): slot 8 (+0x20) of the world context controller
// with the value (asserted, 0 without a controller).
int GObjPC_CallController8(CGObjPC* pPC, int nValue);

// sub_4E73D0 (job in edx, player in ecx) / sub_4E9110 (job in eax, player pushed): the
// asynchronous query of the player succeeded / failed (CGObjPC::vf373).
class AQ_Base;

void GObjPC_OnQuerySucceeded(CGObjPC* pPC, AQ_Base* pJob);

void GObjPC_OnQueryFailed(AQ_Base* pJob, CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Basic.cpp calls

// GS36 (GObjPC_Calls.h): sub_4EB860 / sub_4EBA60 GObjPC_NotifyTrainingCampExpBuff / _Buffs (the
// 60 s tick), sub_4F1550 GObjPC_CheckAvatarRentalItems (10 s), sub_4F1560 GObjPC_SendLocalTime
// (600 s).

// GS38: sub_4FCEF0 / sub_4FCDA0 are CGObjPC_COSManager::CanSummon / ShareGoldExp.
// sub_59E650: CGCharSkillBlock::GetWeaponSkillID (GObjChar.h).
// GS76 / GS77: the slots of the world context controller (GameWorldContextEX +0x64) beyond
// GObjChar.h's: 4 (+0x10), 6 (+0x18), 8 (+0x20), 11 (+0x2C), 12 (+0x30).
int WorldContextController_Slot4(void* pController, CGObjChar* pChar, DWORD dwArg1,
                                 DWORD dwArg2);

void WorldContextController_Slot6(void* pController, CGObjChar* pChar, DWORD dwKind,
                                  WORD* pwResult);

int WorldContextController_Slot8(void* pController, CGObjChar* pChar, int nValue);

void WorldContextController_Slot11(void* pController, CGObjChar* pChar);

void WorldContextController_Slot12(void* pController, CGObjChar* pChar);

// GObjPC_COS.cpp: CGObjPC slots 329 / 330 (the COS summons) and the wrappers GObjPC_SummonNewCOS
// / GObjPC_SummonCOS (GItemCOSSummoner.h).

class CGItem;

class CGObjPC_COSManager;

// GS38: sub_4FBFD0 / sub_4FAA60 / sub_4FAAB0 are CGObjPC_COSManager::FindDataByCOSID /
// PostLoadJob / StoreCOS.

// GObjPC_Death.cpp: CGObjPC slot 311 and the death penalties (0x4E6820 .. 0x4E6EC0).

class CGObjChar;

class CGObjPC;

class CMsg;

struct STORAGE_UPDATE;

// ---------------------------------------------------------------------------------------------
// Defined in GObjPC_Death.cpp

// sub_4E6EC0 (player in eax, killer in esi)
void GObjPC_ApplyDeathPenalty(CGObjPC* pPC, CGObjChar* pKiller);

// sub_4E6820 (player in eax, killer pushed)
void GObjPC_TrijobDeathPenalty(CGObjPC* pPC, CGObjChar* pKiller);

// sub_4E6930 (player in eax)
int GObjPC_GetDeathDropChance(CGObjPC* pPC);

// sub_4E6980 (killer in ecx, player pushed)
void GObjPC_DeathPenalty(CGObjChar* pKiller, CGObjPC* pPC);

// sub_4E6D60 (killer in eax, player in ebx)
void GObjPC_SiegeDeathPenalty(CGObjChar* pKiller, CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Death.cpp calls

// GS34: sub_4E2830 GObjPC_OffsetTrijobExp (GObjPCState.h). GS37: sub_4F76E0
// Msg_WriteStorageUpdate (GObjPC_StorageMsg.h).

// GObjPC_Exp.cpp: CGObjPC slot 92 (OffsetExpPoint), slot 420 (GainKillExp; GObjNPC.h's
// GObjPC_GainKillExp calls it), sub_4E4D90 and sub_4E4D00 (GObjPC_4E4D00, declared in
// GItemExpendableUse.h).

class CGObjPC;

class CGObjPC_COSManager;

class CGObjPC_QuestManager;

class CTrainingCampCommon;

class TrainingCampMember;

class CGObjChar;

class CMsg;

namespace Quest { class CQuestManager; }

// ---------------------------------------------------------------------------------------------
// Defined in GObjPC_Exp.cpp

// sub_4E4D90 (__stdcall player, old level, new level; CGObjPC::vf92): the level change.
void GObjPC_SetLevel(CGObjPC* pPC, BYTE byOldLevel, BYTE byLevel);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Exp.cpp calls

// GS34 (GObjPCState.h): GObjPC_SendStatUpdate (sub_4E3FB0), GObjPC_Sub4E4170,
// GObjPC_UpdateExpRates (sub_4E30D0), GObjPC_SetStateByte0D (sub_4E2910), GObjPC_Sub4E4360 /
// _Sub4E43E0 / _Sub4E43A0, GObjPC_OnGainExpInCamp (sub_4E41F0). GS38: sub_4FC960 / sub_4FCB00
// are CGObjPC_COSManager::RefreshCartInventory / ShareExpWithGoldPet.
// sub_511470 (strength points in eax, player in ebx, intellect points pushed;
// GObjPC_StatPoints.cpp): the stat points are invested; 1 on success.
int GObjPC_InvestStatPoints(int nStr, CGObjPC* pPC, int nInt);

// sub_518B80 (player in eax, auto invest byte pushed; sub_4E4D90, sub_518B50): the auto invest
// setting of the record (AutoInvestExp; bit 0 only up to MaxLevel 19), told to the region as
// 0xB402 {GameID, setting}; nothing when it is refused or unchanged.
void GObjPC_SetAutoInvest(CGObjPC* pPC, BYTE byAutoInvest);

// sub_518B50 (__thiscall player, request pushed): the auto invest request (BYTE setting).
void GObjPC_OnAutoInvestReq(CGObjPC* pPC, CMsg* pMsg);

// GS57: sub_570CB0 (quest manager, quest ID pushed) QuestMgr_PrepareQuestData (GObjPC_Calls.h):
// the default quest of a new level.

// GS59: sub_580900 QuestManager_FindQuestByName (GItemExpendableUse.h).
// sub_5C3540 is CGuild::OnMemberLevel (Guild.h).
// sub_5C62E0 (player in edi, points pushed; Guild.cpp): the gathered skill points go to the
// shard manager (0x78F7 {8, guild ID, CharID, points}) for a living player in a guild up to
// level 5. 2 without points or player or above level 5, 0x4C07 for a player not alive, 0x4C0D
// without a guild, else 1 (the callers ignore it).
WORD Guild_GatherSkillPoints(CGObjPC* pPC, int nPoints);

// GS73: sub_5DE6C0 (__stdcall camp, CharID, kind, value): the value of the kind of the camp
// member (2 / 6 the level, 3 the honor points of sub_4E9AE0, 7 the RefObjID of a new model).
void __stdcall TrainingCamp_OnMemberChanged(CTrainingCampCommon* pCamp, DWORD dwCharID, int nKind,
                                          DWORD dwValue);
// sub_5E3A20: TrainingCampMember::CountDonorBuffs (TrainingCampCommon.h).


// GObjPC_Jobs.cpp: CGObjPC slots 157 and 320 and the job helpers of 0x4E7210 .. 0x4E7350.
// GameDBJob_Post (sub_4E7350) is declared in BuyBackList.h, GObjPC_SendError (sub_4E7250) in
// GameWorldExtern.h, GObjPC_ApplyRepair (sub_4E7210) in GObjNPCNPC.h.

class CGObjChar;

class CGObjPC;

class CGObjPC_COSManager;

class CGObjPC_QuestManager;

struct PC_TRIJOB_BLOCK;

// ---------------------------------------------------------------------------------------------
// Defined in GObjPC_Jobs.cpp, not declared elsewhere yet

// sub_4E72A0 (out in esi, player in edi, ID pushed; the NPC requests 0x511860 .. 0x513190): the
// NPC of the ID the player talks to; 1, 0x1C0D when the NPC has no relation to the player, or
// the error of the find.
WORD GObjPC_FindInteractionNPC(CGObjPC* pPC, CGObjChar** ppNPC, DWORD dwTargetID);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Jobs.cpp calls (slot 320)

// GS38: sub_4FC770 (list, mask, game ID pushed) is CGObjPC_COSManager::BackupDB (slot 320 of
// the COS with the list and the mask).
// sub_56FDF0 (list in ecx, quest manager pushed): GObjPC_QuestManager.cpp.
void QuestManager_CollectUpdateQueries(std::list<std::string>* pList,
                                       CGObjPC_QuestManager* pMgr);

// GS80: sub_60E240 (block in ecx, list in edx).
void TrijobBlock_CollectUpdateQueries(PC_TRIJOB_BLOCK* pBlock, std::list<std::string>* pList);

// GObjPC_Place.cpp: CGObjPC slots 235, 299 and 312. GObjPC_OffsetItemDurability (the body of
// slot 312) is declared in GItemExpendable.h.

class CInstancePC;

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Place.cpp calls

// GS38: sub_4F9850 InstancePC_SetPosition (GObjPCRecord.h).

// sub_59F0E0 (the skills follow the changed equipment): CGCharSkillBlock::ReapplyItemBuffs
// (GCharSkillBlock.h).

// GObjPC_Query.cpp: the answers of the asynchronous queries of a player (CGObjPC::vf373 calls
// GObjPC_OnQuerySucceeded / GObjPC_OnQueryFailed, declared in GObjPC_Basic.h), the storage
// update answer they send and the equipment swap of a storage update.

class CGObjPC;

class CGObjChar;

class CGItem;

class CDBRecord;

class AQ_COSManipulator;

class CGObjPC_COSManager;

class CTrainingCampCommon;

class TrainingCampMember;

struct STORAGE_UPDATE;

struct PC_TRIJOB_BLOCK;

namespace Quest { class CQuestManager; }

// ---------------------------------------------------------------------------------------------
// Defined in GObjPC_Query.cpp

// sub_4E9480 (owner ID in eax; player, update pushed; sub_4E73D0): the 0xB034 answer of a
// storage update to the player (the storage of the owner: the player's chest for operation 2,
// else the inventory of the owner), with the item data, the events and the pet notices of the
// operation. Operations 4 / 5 assert.
void GObjPC_SendStorageUpdate(DWORD dwOwnerID, CGObjPC* pPC, STORAGE_UPDATE* pUpdate);

// sub_4E9AE0 (player in eax, update in edi; sub_4E9480): the currencies of the price block:
// the silk amounts (bits 2 / 4 / 0x10), the guild points (bit 8) and the honor points of the
// training camp (bit 0x20).
void GObjPC_ApplyUpdatePrice(CGObjPC* pPC, STORAGE_UPDATE* pUpdate);

// sub_4E9C40 (__stdcall; sub_50F1xx): the equipment moves of an inventory / avatar update:
// 0x3038 / 0x3039 to the region, the items put on into pvecEquipped and the items taken off
// into pvecUnequipped, the binding options and the job state of a job suit.
void __stdcall GObjPC_OnEquipMoved(CGObjPC* pPC, STORAGE_UPDATE* pUpdate,
                                   std::vector<CGItem*>* pvecEquipped,
                                   std::vector<CGItem*>* pvecUnequipped);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Query.cpp calls

// GS36 (GObjPC_Calls.h): sub_4F0940 GObjPC_SetSilk, sub_4EDF80 GObjPC_SendGachaNotice.

// GS37: sub_4F1DA0 GObjPC_ReleaseTokens (GObjPC_Token.h). GS38: sub_4FAF60
// CGObjPC_COSManager::OnCOSJob; sub_418100 Game_OnTraderCart (GObjPC_COSManager.h).

// GS59: sub_5804B0 (manager in eax, quest ID in ecx, player in edi, kind in ebx; player, 5, 0
// pushed): the answer of an AQ_QuestDataManager (kinds 0 .. 2). Returns what it leaves in eax
// (the log's or the last virtual call's result; the event raises pass it on).
int QuestManager_OnQuestDataJob(Quest::CQuestManager* pMgr, DWORD dwQuestID, CGObjPC* pPC,
                                int nKind, CGObjPC* pPC2, int nFive, int nZero);

// GS74: sub_5E3760 (member in esi, offset in edx): HonorPoint of the member's record offset
// (asserted below 0, dirty bit 8 on a change); the HonorPoint, 0 without a record.
int TrainingCampMember_OffsetHonorPoint(TrainingCampMember* pMember, int nOffset);

// GS80 (the trijob block +0x1FB4 of the player, PC_TRIJOB_BLOCK; the record +04 asserted in
// each): sub_60DA10 (block in esi, string in edi) the name of the job type ("None", "Trader",
// "Robber", "Hunter"); sub_60DAC0 (block in esi, type in bl; level, experience pushed) the job
// of the record (type +1C, level +1D, experience +20; the type 0 .. 3 asserted, the record
// type 0 asserted); sub_60DA90 (type in dl, level in cl, experience in eax, safe trade record
// in edi; block pushed) the same, type 1 asserted, the safe trade record +08; sub_60DB70
// (__stdcall block; the AQ_Trijob kind 7 answer, the job is left).
void TrijobBlock_GetJobName(PC_TRIJOB_BLOCK* pBlock, std::string* pstrName);

void TrijobBlock_SetJob(PC_TRIJOB_BLOCK* pBlock, BYTE byType, BYTE byLevel, DWORD dwExp);

void TrijobBlock_SetTraderJob(PC_TRIJOB_BLOCK* pBlock, BYTE byType, BYTE byLevel, DWORD dwExp,
                              CDBRecord* pSafeTrade);

void __stdcall TrijobBlock_Sub60DB70(PC_TRIJOB_BLOCK* pBlock);

// The binding option operator 2 of a character (+0x1C64): slot 6 (+0x18) the options of an
// item put on, slot 7 (+0x1C) of an item taken off (__thiscall; character, item).
void BindingOptionOP_OnEquip(void* pOP, CGObjChar* pChar, CGItem* pItem);

void BindingOptionOP_OnUnequip(void* pOP, CGObjChar* pChar, CGItem* pItem);


// GObjPC_Social.cpp: the party, guild, training camp, trade and murder (PK) helpers of CGObjPC
// (0x4E6590, 0x4E7310, 0x4EA050 .. 0x4EB6B0). The helpers other parts already call are declared
// where those parts declared them (TradeMgr.h, GObjChar.h, GObj.h, AQCharData.h, GObjNPC.h,
// GItem.h, GItemExpendable.h, GObjCOS_Summoned.h, GCharAbnormalStatusMgr.h, GameExtern.h).

class CGObj;

class CGObjChar;

class CGObjPC;

class CAlliance;

class CGuildManager;

class CGuildMember;

class CFlagWorldManager;

class CBattleArenaManager;

class transaction;

struct GOBJ_PLACE;

// ---------------------------------------------------------------------------------------------
// Defined in GObjPC_Social.cpp, not declared elsewhere yet

// sub_4E7310 (job in esi): starts the transaction in the overlapped job manager (0xD6A950,
// asserted); when it does not start, its slot 3 gets the error 2 and the result is FALSE.
BOOL Trs_Start(transaction* pJob);

// sub_4EA260 (party in eax, player in ecx): the party (+0x1CB8); byte 7 of the state block is
// 2 with a party, 0 without.
void GObjPC_SetParty(void* pParty, CGObjPC* pPC);

// sub_4EA290 (guild in ecx, player in esi): the guild (+0x1CBC); a changed guild ID goes into
// GuildID of the record (the update flag of the table asserted, no dirty bit) and slot 323
// gets 0x10.
void GObjPC_SetGuild(void* pGuild, CGObjPC* pPC);

// sub_4EA2F0 (__thiscall; CGObjPC::vf391, the guild parts): the guild of the player (0x30FF) to
// the region; nothing without a guild.
void GObjPC_SendGuildInfo(CGObjPC* pPC);

// sub_4EA590 (__thiscall): the player is the master of his guild (CGuildCommon::IsMemberMaster),
// 0 without a guild.
BOOL GObjPC_IsGuildMaster(CGObjPC* pPC);

// sub_4EA5C0 (__thiscall): the player is the master (+0x0C) of his party.
BOOL GObjPC_IsPartyMaster(CGObjPC* pPC);

// sub_4EA5F0 (player in eax): the ID of the training camp (+0x1CCC), 0 without one.
DWORD GObjPC_GetTrainingCampID(CGObjPC* pPC);

// sub_4EA600 (player in esi): HonorPoint of the player's training camp member record, 0
// without a camp or a member.
DWORD GObjPC_GetHonorPoint(CGObjPC* pPC);

// sub_4EA690 (player in eax): sub_4FDC70 of the COS manager (void there: the original returns
// what it leaves in eax, 0 here; no caller reads it).
int GObjPC_Sub4EA690(CGObjPC* pPC);

// sub_4EB390 (character in esi, other player pushed): the character is a player and the guild
// of the other is hostile to his guild (CGuildCommon slot 7 of the other's guild).
BOOL GObjPC_IsHostileGuild(CGObjChar* pChar, CGObjPC* pOther);

// sub_4EB3D0 (player in eax): the byte +0x44 of the guild, 0 without a guild.
BYTE GObjPC_GetGuildByte44(CGObjPC* pPC);

// sub_4EB620 (player in edi, other in esi): the other is a player whose job is the enemy of
// the player's (thief 3 against trader / hunter, trader / hunter 1 / 2 against thief).
BOOL GObjPC_IsJobEnemyOf(CGObjChar* pPC, CGObjChar* pOther);

// sub_4EAE70 (amount in eax, player in ecx): PKPenaltyPoint offset (0 .. 200000), the murder
// state, the penalty job of a murderer and 0x30CD.
void GObjPC_OffsetPKPenaltyPoint(int nAmount, CGObjPC* pPC);

// sub_4EAFD0 (amount in edx, player in edi, save flag pushed): TotalPK offset (0 .. 15) and
// 0x30D3; returns the new value.
int GObjPC_OffsetTotalPK(int nAmount, CGObjPC* pPC, BOOL bSave);

// sub_4EB080 (player in esi, save flag pushed): TotalPK and PKPenaltyPoint back to 0 and 0x30D3.
void GObjPC_ClearPK(CGObjPC* pPC, BOOL bSave);

// sub_4EB140 (amount in eax, player in esi, save flag pushed): DailyPK offset (the amount at
// most 15, the value 0 .. 15) and 0x30CE.
void GObjPC_OffsetDailyPK(int nAmount, CGObjPC* pPC, BOOL bSave);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Social.cpp calls

// GS34: sub_4E2940 GObjPC_SetPKState (GObjPCState.h). GS38: sub_4FDC70 is
// CGObjPC_COSManager::ApplyMercenaryGuildBonus.

// sub_5BC7F0: CParty::ShareGold (Party.h); sub_5B9350 (alliance in esi): CurCrestRev of the
// record (asserted).
// sub_5BDB30 (place in eax, character in ecx; GObjPC_Social.cpp): TRUE when the character is
// within 1000 of the place (FALSE without a character).
BOOL Party_IsInShareRange(const GOBJ_PLACE* pPlace, CGObjChar* pChar);

DWORD Alliance_GetCurCrestRev(CAlliance* pAlliance);

// Slot 9 (+0x24) of the guild manager is CGuildMgrCommon::FindAlliance (GuildCommon.h).
// sub_5D0070: CGuildMember::GetNickname (GuildCommon.h).
// sub_648220 / sub_646160: CFlagWorldManager::HasWorld / Sub646160 (FlagWorld.h).
// GS96: sub_6676C0 (world / layer in eax, manager in ecx): an arena world. sub_669C80 is
// CBattleArenaManager::AreEnemies (BattleArena.h).
BOOL BattleArenaManager_HasWorld(CBattleArenaManager* pMgr, const DWORD* pdwWorldLayer);

// GObjPC_Stream.cpp: CGObjPC slots 291 .. 294 and 310.

class CByteStream;

class CGObjPC;

class CGCharSkillBlock;

class CGObjPC_COSManager;

class CGObjPC_QuestManager;

class CGObjPC_SpotManager;

class CFlagWorldManager;

class CBattleArenaManager;

struct PC_TRIJOB_BLOCK;

struct PC_BLOCK_22C0;

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Stream.cpp calls

// GS38: sub_4FD7E0 is CGObjPC_COSManager::GetRideID.
// sub_570010 (stream in eax, quest manager pushed; GObjPC_QuestManager.cpp); sub_579A60
// (stream in eax, spot manager in ecx; GObjPC_SpotManager.cpp, returns the stream); GS63:
// sub_59D040 (CGCharSkillBlock::WriteSkillListToStream); GS103: sub_69E530 (stream in eax; block,
// mode pushed): their parts of the mode 1 stream (slot 294).
void QuestManager_WriteToStream(CByteStream* pStream, CGObjPC_QuestManager* pMgr);

CByteStream* SpotManager_WriteToStream(CByteStream* pStream, CGObjPC_SpotManager* pMgr);
// sub_69E530 is PC_BLOCK_22C0::WriteToStream (GObjPC.h).
// sub_60E370: PC_TRIJOB_BLOCK::WriteToStream (GObjPC.h).
// sub_645B70: CFlagWorldManager::WriteToStream (FlagWorld.h).
// sub_669F00: CBattleArenaManager::WriteToStream (BattleArena.h).

class CMsg;

class CGameReferenceData;

struct PC_BLOCK_22C0;

// GObjPC_TailHelpers.cpp: small helpers the compiler emitted after the members of CGObjPC
// (0x4F2A80 .. 0x4F8A50): inlined members of other classes, and the collection book calls of
// the player (CGObjPC slots 207 .. 210 and GObjPC_RegisterCollectionBookItem).

// The request of an instance world (0x30 bytes): the world and the layer, then the create
// parameters (CGameWorldMgr::CreateInstanceWorld takes the first DWORD as the key and the
// parameters). The teleport answer of the player and the quest scripts (CQNO_*::vf103) build it
// on the stack.
struct GAMEWORLD_CREATE_REQUEST
{
    // sub_4F37F0 (__stdcall): world and layer 1, the parameters constructed.
    GAMEWORLD_CREATE_REQUEST();
    // sub_4F3850 (__stdcall): the parameters destructed.
    ~GAMEWORLD_CREATE_REQUEST();

    WORD                    wWorldID;       // +00
    WORD                    wLayer;         // +02
    sGameWorldCreateParam   Param;          // +04
};

C_ASSERT(FIELD_OFFSET(GAMEWORLD_CREATE_REQUEST, Param) == 0x04);

C_ASSERT(sizeof(GAMEWORLD_CREATE_REQUEST) == 0x30);

// sub_4F8240 (data in eax, message in esi; sub_530D60): the WORD +0 and the BYTEs +2 / +3 of the
// data (the four bytes +0x20 of the game in the 0x3027 message).
void Msg_WriteWordByteByte(const BYTE* pData, CMsg* pMsg);

// sub_4F8820 (TypeID in eax; sub_4F2B50): TypeID 4-1-1-1.
BOOL TypeID_Is4_1_1_1(const WORD* pwTypeID);

// sub_4F8860 (time in ecx, out in esi; sub_4F0A00): the time packed into one DWORD from bit 0:
// year - 2000 (6 bits; wYear - 16), month (4), day (5), hour (5), minute (6), second (6).
DWORD* SystemTime_Pack(const SYSTEMTIME* pTime, DWORD* pdwOut);

// sub_4F88D0 (object in eax; CGObjPC::vf309): the first element of the std::vector of 4-byte
// elements at +0x3C of the object (see Vector3C_Size, GObjPC.h), 0 when it is empty.
DWORD Vector3C_Front(const void* pObj);

// sub_4F89F0 (map in eax, key pushed; CGObjPC::vf309, CGameWorld_Siege::vf43, sub_4F2B50,
// sub_6A7460, sub_6B5200, sub_6E3570, sub_6E4960): the value of the key, NULL without one.
typedef std::map<DWORD, void*> DwordPtrMap;

void* DwordPtrMap_Find(DwordPtrMap* pMap, DWORD dwKey);

// sub_4F8A50 (name in edx, reference data in esi; CBasicQuest::vf99, CGObjPC::vf139,
// CNormalEvent::vf26, sub_51DE90, sub_6A61B0, sub_6ADB60, sub_6AE030, sub_865910): the value of
// the code name in the hash map +0xB0C of the game reference data, 0 without one.
DWORD GameReferenceData_FindB0CByName(const char* pszName, CGameReferenceData* pRef);

// ---------------------------------------------------------------------------------------------
// Provided by GS103 (the collection book of the player, PC_BLOCK_22C0)

// sub_69E790, sub_69E9B0, sub_69EAA0, sub_69EB00, sub_69EC00: the members of PC_BLOCK_22C0
// (GObjPC.h, CollectionBook.cpp).

class CGObjPC;

struct STORAGE_UPDATE;

// GObjPC_Token.cpp: the token items of a player (CGObjPC::m_mapToken, +0x22A4): per kind the
// inventory stacks of the token item (6 .. 9 ITEM_ETC_SD_TOKEN_01 .. 04, 10 ITEM_ETC_ARENA_COIN)
// that the token shops are paid with.

// sub_4F1A30 (__stdcall; sub_4F1EE0, sub_617360): the stacks of the kind; with bRefresh 1 the
// inventory (from slot 13) is searched first and a non-empty result replaces the entry (an empty
// one leaves it). NULL without an entry. Another kind is asserted (no item name then).
std::vector<GOBJPC_TOKEN>* __stdcall GObjPC_GetTokens(CGObjPC* pPC, int nKind, int bRefresh);

// sub_4F1DA0 (player in ecx; CGObjPC::vf214, sub_4E73D0, sub_4E9110, sub_4E9480, sub_617360,
// sub_617950, sub_618FE0): the token map emptied.
void GObjPC_ReleaseTokens(CGObjPC* pPC);

// sub_4F1EE0 (player in ecx, update in edx, kind pushed; sub_618930): the price of the kind
// (the value nKind of the price block of the update) is taken from the stacks of the kind in
// their order; one sub-update 0x0F per stack used goes into the update.
void GObjPC_PayWithTokens(CGObjPC* pPC, STORAGE_UPDATE* pUpdate, int nKind);
