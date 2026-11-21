#pragma once

#include <winsock2.h>
#include <windows.h>
#include <sqltypes.h>

#include "GameServer/GObjPC.h"

// What the CGObjPC slot bodies of 0x4EB860 .. 0x4F1A2F (GObjPC_*.cpp) call in the classes of
// later parts. Each block names the part that owns the declarations; the owner replaces them
// with its members (the register conventions of the original are in the comments).

// ---------------------------------------------------------------------------------------------
// Provided by GS56 / GS57: the quest manager of a player (CGObjPC::m_QuestManager, +0x1D98).

// sub_56FF50 (manager in eax, ID pushed): the quest data of the quest ID, NULL without one.
BYTE* QuestMgr_FindQuestData(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
// sub_56FFB0 (manager in eax, ID pushed): the volatile event data of the ID.
BYTE* QuestMgr_FindVolatileEventData(CGObjPC_QuestManager* pMgr, DWORD dwID);
// sub_570CB0 / sub_570F10 / sub_571170 (manager, ID pushed): the AQ_QuestDataManager operations
// 0 / 1 / 2 of the quest (AQQuestDataManager.h).
int QuestMgr_PrepareQuestData(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
int QuestMgr_PrepareClosedQuestData(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
int QuestMgr_SaveClearQuestNow(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
// sub_570C90 (ID in eax, manager pushed): the status of the quest.
BYTE QuestMgr_GetQuestStatus(DWORD dwQuestID, CGObjPC_QuestManager* pMgr);
// sub_5709C0 (manager and the four arguments pushed)
BOOL QuestMgr_UpdateQuestStatus(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2,
                                DWORD dwArg3, DWORD dwArg4);
// sub_571600 (ID in ecx, manager pushed)
BOOL QuestMgr_SaveQuestNow(DWORD dwQuestID, CGObjPC_QuestManager* pMgr);
// sub_5713D0 (ID in eax, manager pushed)
WORD QuestMgr_GetAchievementCount(DWORD dwQuestID, CGObjPC_QuestManager* pMgr);
// sub_5713F0 (ID in eax, out in esi, manager pushed): the end date of the quest into pOut.
void QuestMgr_GetQuestEndDate(DWORD dwQuestID, void* pOut, CGObjPC_QuestManager* pMgr);
// sub_571450 (name in esi, manager pushed)
WORD QuestMgr_GetAchievementCountByName(DWORD dwName, CGObjPC_QuestManager* pMgr);
// sub_571520 (ID in eax, manager pushed)
BOOL QuestMgr_AddAchievementCount(DWORD dwQuestID, CGObjPC_QuestManager* pMgr);
// sub_571590 (ID in eax, manager and count pushed)
BOOL QuestMgr_SetAchievementCount(DWORD dwQuestID, CGObjPC_QuestManager* pMgr, BYTE byCount);
// sub_5714B0 (manager in ecx)
BYTE QuestMgr_GetRecvQuestCount(CGObjPC_QuestManager* pMgr);
// sub_5703B0 (manager and the nine arguments pushed)
BOOL QuestMgr_UpdateContentsString(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2,
                                   DWORD dwArg3, DWORD dwArg4, DWORD dwArg5, DWORD dwArg6,
                                   DWORD dwArg7, DWORD dwArg8, DWORD dwArg9);
// sub_5707E0 (argument in eax, manager pushed)
BOOL QuestMgr_UpdateStartDataAll(DWORD dwArg1, CGObjPC_QuestManager* pMgr);
// sub_570650 (the first argument in ecx, the third in eax; manager, the second and the fourth
// pushed)
BOOL QuestMgr_UpdateTimeLimit(DWORD dwArg1, DWORD dwArg3, CGObjPC_QuestManager* pMgr,
                              DWORD dwArg2, DWORD dwArg4);
// sub_570960 (manager in eax, the first argument in esi, the second pushed)
BOOL QuestMgr_UpdateNpcID(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2);
// sub_572150 / sub_5721D0 / sub_572230 / sub_5722D0 (manager in eax, the arguments of the slot):
// the instance dungeon and the event result infos.
BOOL QuestMgr_SetInsDungeonInfo(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2);
int QuestMgr_GetInsDungeonInfo(CGObjPC_QuestManager* pMgr, DWORD dwArg1);
BOOL QuestMgr_SetEventResultInfo(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2,
                                 DWORD dwArg3);
BYTE QuestMgr_GetEventResultInfo(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2);
// sub_571F10 (manager pushed) / sub_571FB0 (the first argument in ecx, manager in edx, the second
// pushed) / sub_572080 (the first argument in ecx, manager in eax, the second pushed) /
// sub_572100 (manager in eax, argument in edi): the NPC interaction block of the quests.
int QuestMgr_ResetQuestBlock(CGObjPC_QuestManager* pMgr);
BYTE QuestMgr_RegisterNPCInteractionBlock(DWORD dwArg1, CGObjPC_QuestManager* pMgr, DWORD dwArg2);
BYTE QuestMgr_UnregisterNPCInteractionBlock(DWORD dwArg1, CGObjPC_QuestManager* pMgr,
                                            DWORD dwArg2);
int QuestMgr_IsInteractionAble(CGObjPC_QuestManager* pMgr, DWORD dwArg1);

// ---------------------------------------------------------------------------------------------
// Provided by GS59: the quest reference manager (g_pQuestManager).

// sub_580AB0 (argument in eax, manager pushed): CGObjPC::vf423.
BYTE QuestManager_Sub580AB0(DWORD dwArg1, Quest::CQuestManager* pMgr);

// ---------------------------------------------------------------------------------------------
// Provided by GS58: the spot manager of a player (CGObjPC::m_SpotManager, +0x1DE8).

// sub_5797E0 (the first argument in eax; manager, kind, the third, the object ID, the fifth and
// the place pushed): registers a spot; 0x82 / 2 the kind of an object spot, 1 of a position.
int SpotMgr_RegisterSpot(DWORD dwArg1, CGObjPC_SpotManager* pMgr, BYTE byKind, DWORD dwArg3,
                         DWORD dwObjID, DWORD dwArg5, GOBJ_PLACE place);
// sub_5798B0 (ID in ecx, manager pushed)
BOOL SpotMgr_UnregisterSpot(DWORD dwSpotID, CGObjPC_SpotManager* pMgr);
// sub_579950 (manager, quest pushed)
BOOL SpotMgr_UnregisterSpotByQuest(CGObjPC_SpotManager* pMgr, DWORD dwQuestID);

// ---------------------------------------------------------------------------------------------
// Provided by GS38: the COS of a player (CGObjPC::m_COSManager, +0x1CE8).

// sub_4FD150 (manager in eax, out in edi): the first cart with inventory slots (its size into
// *pdwOut), NULL without one.
CGObjChar* COSManager_GetInventoryCOS(CGObjPC_COSManager* pMgr, DWORD* pdwOut);
// sub_4FD990 (the COS in edi, manager pushed): the catched monster COS of the quest.
int COSManager_SpawnCatchCOS(CGObjChar* pCOS, CGObjPC_COSManager* pMgr);
// sub_4FDA20 (manager in eax, ID pushed) / sub_4FDA80 (manager in eax, ID pushed)
void* COSManager_SearchCatchCOS(CGObjPC_COSManager* pMgr, DWORD dwArg1);
BOOL COSManager_DeleteCatchCOS(CGObjPC_COSManager* pMgr, DWORD dwArg1);
// sub_4FC4D0 (manager in ecx, result pushed): the ride can start (GObjPC_MountCOS).
BOOL COSManager_PrepareMount(CGObjPC_COSManager* pMgr, WORD* pwResult);
// sub_4FC6D0 (result in eax, manager in edi): the ride ends (GObjPC_DismountCOS).
BOOL COSManager_Dismount(WORD* pwResult, CGObjPC_COSManager* pMgr);
// sub_4FBE20 (manager in edi; the COS ID, 0, 1 and the result pushed)
void COSManager_Sub4FBE20(CGObjPC_COSManager* pMgr, DWORD dwCOSID, int nZero, int nOne,
                          WORD* pwResult);
// sub_4FD820 (manager in eax, mode pushed): the speed mode of the ridden COS.
void COSManager_SetSpeedMode(CGObjPC_COSManager* pMgr, BYTE byMode);
// sub_4FD620 (manager in eax) / sub_4FD720 (manager in ecx) / sub_4FD6A0 (manager in eax):
// CGObjPC slots 186 / 187 / 188.
int COSManager_HasTradeItem(CGObjPC_COSManager* pMgr);
BOOL COSManager_HasCart(CGObjPC_COSManager* pMgr);
int COSManager_Sub4FD6A0(CGObjPC_COSManager* pMgr);
// sub_4FD5E0 (manager in esi; the angle and the second argument by address): the ridden COS
// stops too.
void COSManager_StopMove(CGObjPC_COSManager* pMgr, float* pfAngle, int* pnArg2);
// sub_4FD1D0 (manager in ebx, step in edi, error out pushed): the step of a player is allowed.
BOOL COSManager_CheckStep(CGObjPC_COSManager* pMgr, const float* pStep, BYTE* pbyError);

// ---------------------------------------------------------------------------------------------
// Provided by GS67: the party (CGObjPC::m_pParty, +0x1CB8).

// sub_5BB970 (party in eax; CGObjPC::vf424) / sub_5BB9E0 (party in eax; CGObjPC::vf425).
void Party_SetAddCountByPublicQuest(void* pParty, DWORD dwEventID, BYTE byNext,
                                    DWORD dwShare02);
BOOL Party_FillShare(void* pParty, GOBJ_PARTY_SHARE* pShare, DWORD dwEventID);
// sub_5BC730 (player in eax; party, flags pushed; CGObjPC::vf323): the notice of a member.
void Party_OnMemberNotify(CGObjPC* pPC, void* pParty, DWORD dwFlags);
// GS68: sub_5BDD70 (party in eax, argument pushed; CGObjPC::vf76).
void Party_GetInfo(void* pParty, DWORD dwArg1);

// ---------------------------------------------------------------------------------------------
// Provided by GS72: sub_5DCE80 (player in eax, camp pushed; CGObjPC::vf323): the notice of a
// training camp member.
void TrainingCamp_OnMemberNotify(CGObjPC* pPC, CTrainingCampCommon* pCamp);
// sub_5DE6C0 (__stdcall camp, CharID, 7, RefObjID; DB_Update_CHAR): the new model of a member.
void TrainingCamp_OnMemberChanged(CTrainingCampCommon* pCamp, DWORD dwCharID, int nKind,
                                  DWORD dwValue);

// ---------------------------------------------------------------------------------------------
// Provided by GS35 / GS38 / GS74: the helpers of the other CGObjPC parts and of the training camp.

class TrainingCampMember;
// GS34: sub_4E2940 (__thiscall player, value pushed), sub_4E2910 (player in eax, value in cl),
// sub_4E0C20 (player in eax, value in bl), sub_4E0DB0 (player in eax, value in dl): the states
// 7 / 8 / 13 / 15 of CGObjPC::vf171 (sub_4E0B20 / sub_4E0B50 are GameServerExtern.h's).
void GObjPC_Sub4E2940(CGObjPC* pPC, DWORD dwValue);
void GObjPC_Sub4E2910(CGObjPC* pPC, BYTE byValue);
void GObjPC_Sub4E0C20(CGObjPC* pPC, BYTE byValue);
void GObjPC_Sub4E0DB0(CGObjPC* pPC, BYTE byValue);
// PackedDateTime_GetLocal (0x4F9320, the code of SR_ShardManager 0x43F8C0,
// ShardManager/PackedDateTime.h).
void PackedDateTime_GetLocal(DWORD* pdwOut);
// GS35: sub_4E3FB0 (player in edi; kind, value pushed; CGObjPC::vf201).
void GObjPC_Sub4E3FB0(CGObjPC* pPC, int nKind, DWORD dwValue);
// GS35: sub_4E4410 (player in esi, kind pushed).
void GObjPC_Sub4E4410(CGObjPC* pPC, int nKind);
// GS38: sub_4F9820 (unit in ebx, stamp pushed): Timestamp_GetSpan (GameTime.h) from the stamp to
// the local time now.
LONG Timestamp_GetSpanToNow(int nUnit, const TIMESTAMP_STRUCT* pFrom);
// GS37: sub_4F76E0 (message in eax; update, 0 pushed): the update as a storage request of the
// client (for slot 386).
void StorageUpdate_WriteRequest(CMsg* pMsg, STORAGE_UPDATE* pUpdate, int nZero);
// GS37: sub_4F8A50 (name in edx, reference data in esi): the binding option list of the name
// (BindingOptionList_Apply, GObjChar.h), NULL without one.
class CGameReferenceData;
void* GameReferenceData_FindBindingOptionList(const char* pszName, CGameReferenceData* pRef);
// GS104: sub_6AD800 (list in eax): the items of the list may go onto a stack (CGObjPC::vf139).
BOOL BindingOptionList_Sub6AD800(void* pList);
// GS107: sub_6BEA80 (reference data from sub_404CA0, record in ecx): the random magic options of
// a new item record.
class CInstanceItem;
void GameReferenceData_RollMagicOptions(CGameReferenceData* pRef, CInstanceItem* pRecord);
// GS38: sub_4F8E90 (values in eax): the values a gacha capsule gives (dwFlags bit 0 the
// variance, 1 the magic parameters, 2 the plus, 3 the data) cleared; GS123: sub_725720 (record
// in esi, values pushed; the reference data asserted by the caller): they go into the record.
struct PC_ITEM_MUTATION
{
    DWORD       dwFlags;            // +00
    BYTE        byOptLevel;         // +04
    __int64     nVariance;          // +08
    DWORD       dwData;             // +10
    BYTE        byMagParamNum;      // +14
    __int64     anMagParam[12];     // +18
};
C_ASSERT(FIELD_OFFSET(PC_ITEM_MUTATION, nVariance) == 0x08);
C_ASSERT(FIELD_OFFSET(PC_ITEM_MUTATION, dwData) == 0x10);
C_ASSERT(FIELD_OFFSET(PC_ITEM_MUTATION, anMagParam) == 0x18);
C_ASSERT(sizeof(PC_ITEM_MUTATION) == 0x78);
void ItemMutation_Init(PC_ITEM_MUTATION* pMutation);
void ItemMutation_Apply(CInstanceItem* pRecord, const PC_ITEM_MUTATION* pMutation);
// GS37: sub_4F89F0 (the teleport map +0xB8 of the reference data in eax, ID pushed) / sub_4F88D0
// (teleport in eax): the teleport of the ID and its first link (the DWORD of the link the
// player goes to).
struct RefTeleportRow;
const RefTeleportRow* GameReferenceData_FindTeleport(void* pMap, DWORD dwTeleportID);
const DWORD* RefTeleport_GetFirstLink(const RefTeleportRow* pTeleport);
// GS42: sub_513A70 (player in ebx, link pushed): 1 when the player may take the link.
WORD GObjPC_CheckTeleportLink(CGObjPC* pPC, const DWORD* pLink);
// GS77: sub_5F9890 (the world pushed, the argument in esi, the event in ebx; the manager
// asserted by the caller): the event of the world (CGObjPC::vf309, 0x10301).
class CGameEventArg;
void GameWorld_RaiseEvent(DWORD dwWorld, CGameEventArg* pArg, const DWORD* pdwEvent);
// GS91: the timed job of a service entry (+0x14): sub_653F70 / sub_653F90 (job in eax) the uses
// left / at the start, slot 7 (+0x1C), sub_653F20 (job in eax) one use; sub_653510 (entry in
// esi) the bonus time runs; slot 32 (+0x80) of a service item (sub_653540).
BYTE TimedJob_GetRemainCount(void* pJob);
BYTE TimedJob_GetMaxCount(void* pJob);
WORD TimedJob_Slot7(void* pJob, int nZero);
void TimedJob_UseOnce(void* pJob);
BOOL ServiceEntry_IsBonusTime(GOBJ_SERVICE_ENTRY* pEntry);
class CGServiceItem;
int GServiceItem_Slot32(CGServiceItem* pItem);
// GS63: sub_59E650 (block in eax, TypeID pushed): the mastery skill of the weapon TypeID;
// sub_59E770 (skill in eax, block in edi): its level.
class CSkillData;
DWORD SkillBlock_GetWeaponSkillID(void* pBlock, WORD wTypeID);
BYTE SkillData_GetMasteryLevel(const CSkillData* pSkill, void* pBlock);
// GS63: sub_59EB30 (block in eax, character pushed; sub_4EFD10): the skills of a COS that
// became another reference object.
void SkillBlock_ResetForOwner(void* pBlock, CGObjChar* pChar);
// GS49: slot 16 (+0x40) of the command source of a COS (sub_4EFD10).
class CCmdSource;
void CmdSource_Slot16(CCmdSource* pSource);
// GS37: sub_4F8860 (time in ecx, out in esi; sub_4F0A00): the time packed into one DWORD.
DWORD* SystemTime_Pack(const SYSTEMTIME* pTime, DWORD* pdwOut);
// GS43: sub_518C20 (__thiscall player, request pushed; CGObjPC::vf358): the 0x7158 request of
// the client configuration (ClientConfig.h).
void GObjPC_OnClientConfigRequest(CGObjPC* pPC, CMsg* pMsg);
// The owner of 0xCC387C (g_pCC387C, GameWorldExtern.h): slot 28 (+0x70; the place, the second
// place, the value pushed).
class CGameObjIDAllocator;
BOOL GameObjIDAllocator_Slot28(CGameObjIDAllocator* pAlloc, const GOBJ_PLACE* pPlace,
                               const GOBJ_PLACE* pPlace2, DWORD dwValue);
// GS74: sub_5E3A20 (member in edi).
void TrainingCampMember_Sub5E3A20(TrainingCampMember* pMember);

// ---------------------------------------------------------------------------------------------
// Defined in GObjPC_*.cpp for the other parts (the callers are named in the comments).

// sub_4EB860 / sub_4EBA60 (CGObjPC::vf366, sub_4DEF90; GObjPC_TrainingCampBuff.cpp).
void GObjPC_NotifyTrainingCampExpBuff(CGObjPC* pPC, int bForce);
void __stdcall GObjPC_NotifyTrainingCampBuffs(CGObjPC* pPC, int bForce);
// sub_4EC220 / sub_4EC250 (player in eax; CheckSkillPreEngageCondition_2, sub_5857B0),
// AutoReloadMagazine (0x4EC290, player in ebx; sub_5857B0), sub_4EC340 (GObjPC_Equipment.cpp).
CGItem* GObjPC_GetAmmo(CGObjPC* pPC);
int GObjPC_GetAmmoCount(CGObjPC* pPC);
int GObjPC_AutoReloadMagazine(CGObjPC* pPC, int nUsed);
int GObjPC_ReloadAmmo(CGItem* pAmmo, CGObjPC* pPC);
// sub_4EC640 (result in ecx, player pushed; sub_4FA430, sub_4FB2C0, sub_5119B0) / sub_4EC750
// (result in eax, player in ecx; sub_4FBDD0, sub_5119B0) / sub_4EC860 (character in esi;
// sub_6182A0) (GObjPC_Ride.cpp).
BOOL GObjPC_MountCOS(WORD* pwResult, CGObjPC* pPC);
BOOL GObjPC_DismountCOS(WORD* pwResult, CGObjPC* pPC);
BOOL GObjChar_HasCartAndJobState1(CGObjChar* pChar);
// sub_4EF8B0 (__stdcall; sub_4ED910, sub_4EDD20) / sub_4EDF80 (capsule in eax, player in edi,
// request pushed; sub_4E73D0) (GObjPC_Gacha.cpp). sub_4ED910 / sub_4EDD20 are GObjPC_Sub4ED910
// / GObjPC_ExchangeGachaItem (GObjNPCNPC.h).
BOOL GObjPC_SaveMutatedItem(CGObjPC* pPC, BYTE bySlot, BYTE byFlags, DWORD dw28, WORD w50,
                            DWORD dw54);
void GObjPC_SendGachaNotice(CGItem* pItem, CGObjPC* pPC, const BYTE* pRequest);
// sub_4F0E80 (player in eax; sub_4E3BB0), sub_4F14C0 (player in eax; CUsedItemLimit::vf07),
// sub_4F14D0 (player in eax; CGObjPC::vf394), sub_4F1550 (player in eax; CGObjPC::vf365),
// sub_4F1560 (player in esi; CGObjPC::vf367) (GObjPC_CharState.cpp). sub_4F0F00 / 0x4F0F20 are
// FleaMarket.h's GObjPC_4F0F00 / GObjPC_SetField21D4.
void GObjPC_SerializeClientConfig(CGObjPC* pPC);
GOBJ_SERVICE_ENTRY* GObjPC_FindKind10Service(CGObjPC* pPC);
BOOL GObjPC_IsMap2030Total1(CGObjPC* pPC);
void GObjPC_CheckAvatarRentalItems(CGObjPC* pPC);
void GObjPC_SendLocalTime(CGObjPC* pPC);
// sub_4F0040 (object in eax, player pushed) / sub_4F00F0 (reference object in ecx, player in ebx)
// (sub_593F50), sub_4F0210 (__stdcall; sub_5829D0) (GObjPC_Transform.cpp). sub_4EFD10 is
// GObjPC_MutateCOS (GObjCOS_GoldPet.h), DB_Update_CHAR is GItemExpendable.h's.
BOOL GObjPC_TransformToObject(CGObjChar* pObj, CGObjPC* pPC);
void GObjPC_TransformToRef(const RefObjCommon* pRef, CGObjPC* pPC);
void __stdcall GObjPC_EndTransform(CGObjPC* pPC);
// sub_4EE090 / sub_4EE1D0 (__thiscall player, request pushed; handlers of the request table),
// sub_4F0940 (the amounts in eax / edx / ecx, player in esi, flag pushed; sub_4E73D0,
// sub_4E9AE0, sub_618930) (GObjPC_Shard.cpp). sub_4F0750 is GameExtern.h's
// GObjPC_OnShardMsgAA00.
void GObjPC_RelayRequestB02E(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_RelayRequestB030(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_SetSilk(int nSilk0, int nSilk1, int nSilk2, CGObjPC* pPC, int nSend);
// sub_4F0E90 (__thiscall player, team pushed; sub_4F0C90), sub_4F1130 (player in edi, result
// pushed; sub_58D480) (GObjPC_Cmd.cpp). sub_4F0A00 / sub_4F0C90 / sub_4F10D0 are FleaMarket.h's
// GObjPC_4F0A00, GameServerExtern.h's GObjChar_4F0C90 and GCharAutoCommandActor.h's
// GObjChar_CanUseStructure.
void GObjPC_SetFreeBattleTeam(CGObjPC* pPC, BYTE byTeam);
void GObjPC_CheckSiegeWeaponAuthority(CGObjPC* pPC, WORD* pwResult);
// sub_4F0540 (player in eax; CGObjPC::vf214, sub_4F0420, sub_5107C0; GObjPC_Talk.cpp). sub_4F0420
// is GObjPC_ShowTalkMenu (GObjChar.h).
void GObjPC_ClearTalkMenu(CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// Provided by GS41: the menu end of a player.

// sub_5107C0 (__thiscall player; CGObjPC::vf85 / vf163): the menu ends (the talk menu items go).
void GObjPC_TerminateMenu(CGObjPC* pPC);
