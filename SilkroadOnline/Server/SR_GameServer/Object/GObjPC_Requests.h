#pragma once

#include <winsock2.h>
#include <windows.h>

// GObjPC_Requests.cpp: NPC and COS requests of a player (part 41). The request handlers are
// reached through the player's message table (g_apfnPCMsgHandler, GObjPC_Msg.cpp).

class CGObjPC;
class CharData;
class CMsg;

// sub_511570 (player in ecx): the gacha request of an NPC (answer 0xB118 on an error).
void GObjPC_OnGachaReq(CGObjPC* pPC, CMsg* pMsg);
// sub_5115E0 (player in ecx): interaction 18 of an NPC (answer 0xB119 on an error).
void GObjPC_OnInteraction18Req(CGObjPC* pPC, CMsg* pMsg);
// sub_5119B0 (player in ecx): mounting / dismounting a COS (answer 0xB0CB on an error).
void GObjPC_OnMountReq(CGObjPC* pPC, CMsg* pMsg);
// sub_511DE0 (player in ecx): a command for the player's COS of the ID.
WORD GObjPC_OnCOSCommandReq(CGObjPC* pPC, CMsg* pMsg);
// NoOp_4 (0x511EF0; player in ecx, data in edi; CGItemCOSSummoner::vf304): the pet data goes to
// the COS manager (CGObjPC_COSManager::AddPetData).
BOOL GObjPC_AddPetData(CGObjPC* pPC, CharData* pData);

// ---------------------------------------------------------------------------------------------
// GObjPC_Select.cpp (part 41)

// sub_50FAF0 (__thiscall player): the first target of another player is selected (0xB045).
void GObjPC_OnSelectTargetOfReq(CGObjPC* pPC, CMsg* pMsg);
// sub_50FE50 (__thiscall player): an object is selected through the world controller (slot 13).
void GObjPC_OnWorldSelectReq(CGObjPC* pPC, CMsg* pMsg);
// sub_52B040 (__fastcall object, player; GS45, GObjPC_Select.cpp): the select of an object by
// the siege world controller (slot 13 through sub_52DA40).
class CGObjChar;
int GObjPC_SelectObject(CGObjChar* pObj, CGObjPC* pPC);
// sub_50FEE0 (__thiscall player): the resurrection option of a dead player.
void GObjPC_OnResurrectReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// GObjPC_Quest.cpp (part 41)

class CInstanceQuest;

#pragma pack(push, 1)
// The head of a quest entry as sub_50CDE0 reads it (the owner parts own the rest): the record
// and the two quest data values.
struct PC_QUEST_DATA_HEAD
{
    BYTE            ab00[0x0D];     // +00
    CInstanceQuest* pRecord;        // +0D
    __int64         nQuestData1;    // +11
    __int64         nQuestData2;    // +19
};
#pragma pack(pop)

C_ASSERT(sizeof(PC_QUEST_DATA_HEAD) == 0x21);

// sub_50CDE0 (entry in eax; sub_516870, sub_56FDF0, sub_571600): QuestData1 / QuestData2 into
// the _CHARQUEST record (dirty group 2; asserted when the table may not be updated).
void PCQuest_StoreQuestData(PC_QUEST_DATA_HEAD* pQuest);

// ---------------------------------------------------------------------------------------------
// GObjPC_NPCTalk.cpp (part 41); GObjPC_TerminateMenu (sub_5107C0) is declared in GObjPC_Calls.h.

class CGObjChar;

// sub_50CD80 (__stdcall; the NPC requests 0x510250 .. 0x515340): the character offers the
// interaction kind (the set +0x1C78); kind 0 asserts.
BOOL __stdcall GObjChar_HasInteraction(CGObjChar* pChar, BYTE byKind);
// sub_510250 (__thiscall player): the interaction request of an NPC (answer 0xB046).
void GObjPC_OnNPCTalkReq(CGObjPC* pPC, CMsg* pMsg);
// sub_510660 (__thiscall player): the close request of an NPC talk.
void GObjPC_OnCloseNPCReq(CGObjPC* pPC, CMsg* pMsg);
// sub_5106D0 (character in eax; sub_594AC0): the menu end to the players observing the
// character, then every observer leaves.
void GObjChar_EndObserverMenus(CGObjChar* pChar);

// ---------------------------------------------------------------------------------------------
// GObjPC_StatPoints.cpp (part 41); GObjPC_InvestStatPoints (sub_511470) is in GObjPC_Exp.h.

// sub_5112F0 / sub_5113B0 (__thiscall player): one stat point into strength (0xB050) /
// intellect (0xB051).
void GObjPC_OnStrPointReq(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnIntPointReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// GObjPC_UseItem.cpp (part 41)

// sub_510980 (__thiscall player; "PC::UseItem"): the use of an inventory item (0xB04C).
void GObjPC_OnUseItemReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// GObjPC_Requests.cpp (part 41): the service, item mall, buy back, chest and COS requests.

// sub_511640 / sub_511730 (__thiscall player): the two service requests (0xB15F / 0xB160).
void GObjPC_OnServiceUseReq(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnServiceUse2Req(CGObjPC* pPC, CMsg* pMsg);
// sub_511800 (__thiscall player): the item mall shop of an ID (0xB121 on an error).
void GObjPC_OnSilkmallShopReq(CGObjPC* pPC, CMsg* pMsg);
// sub_511860 (ID in eax, player in edi; sub_5118A0): the NPC of the ID for a player's request;
// 1, its error or 3 when it does not offer interaction 1.
WORD GObjPC_FindTradeNPC(DWORD dwTargetID, CGObjPC* pPC);
// sub_5118A0 (__thiscall player): the buy back request (0xB168 on an error).
void GObjPC_OnBuyBackReq(CGObjPC* pPC, CMsg* pMsg);
// sub_511910 (__thiscall player): the chest request of an NPC (0xB03C on an error).
void GObjPC_OnChestReq(CGObjPC* pPC, CMsg* pMsg);
// sub_511A60 (__thiscall player): a pet goes back into its item (0xB116 on an error).
void GObjPC_OnCOSStoreReq(CGObjPC* pPC, CMsg* pMsg);
// sub_511BB0 (__thiscall player): the name of a COS (0xB117 on an error).
void GObjPC_OnCOSRenameReq(CGObjPC* pPC, CMsg* pMsg);
// sub_511D10 (__thiscall player): the option of a gold / silk pet (0xB420).
void GObjPC_OnPetOptionReq(CGObjPC* pPC, CMsg* pMsg);
// sub_511E00 (__thiscall player): the release of a COS (0xB0C6).
void GObjPC_OnCOSReleaseReq(CGObjPC* pPC, CMsg* pMsg);
// sub_511F40 (__thiscall player): the cart is sold to an NPC (0xB0C7).
void GObjPC_OnCOSSellReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// GObjPC_Trijob.cpp (part 42): the job requests at the job NPCs.

// sub_5120F0 / sub_5122B0 / sub_512540 / sub_512C20 / sub_512E70 / sub_513190 (__thiscall
// player): join a job (0xB0E1), leave it (0xB0E2), the nick name (0xB0E3), the ranking
// (0xB0E4), the reward (0xB0E5) and the old jobs (0xB0E6).
void GObjPC_OnTrijobJoinReq(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnTrijobLeaveReq(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnTrijobNickNameReq(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnTrijobRankingReq(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnTrijobRewardReq(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnTrijobOldDataReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// GObjPC_NPCService.cpp (part 42)

// sub_513250 (__thiscall player): the repair requests 0x703E / 0x703F (0xB03E / 0xB03F).
void GObjPC_OnRepairReq(CGObjPC* pPC, CMsg* pMsg);
// sub_513410 (__thiscall player): the NPC becomes the designated return point (0xB059).
void GObjPC_OnDesignateReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Part 42: GObjPC_NPCTalk.cpp / GObjPC_Quest.cpp

// sub_516670 (__thiscall player): the menu entry chosen in the talk with the target NPC.
void GObjPC_OnTalkMenuSelectReq(CGObjPC* pPC, CMsg* pMsg);
// sub_5167D0 (player, request): the quest of the ID to the quest manager (sub_571B80).
void GObjPC_OnQuestReq5167D0(CGObjPC* pPC, CMsg* pMsg);
// sub_516870 (__thiscall player): QuestData1 bits of the QEVENT_GUIDE quest (0xB1EA).
void GObjPC_OnEventGuideReq(CGObjPC* pPC, CMsg* pMsg);

class CGObjPC_QuestManager;
// sub_571B80 (__thiscall quest manager +0x1D98, quest ID): GObjPC_QuestManager.cpp.
int QuestMgr_Sub571B80(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);

// ---------------------------------------------------------------------------------------------
// Part 43: GObjPC_Requests.cpp / GObjPC_Messenger.cpp (GObjPC_OnClientConfigRequest is in
// GObjPC_Calls.h, the auto invest request in GObjPC_Exp.h)

// sub_518CD0 (__thiscall player): two BYTEs of the request go to the shard manager as 0x711B
// {JID, GameID, BYTE, BYTE}; no answer.
void GObjPC_RelayRequest711B(CGObjPC* pPC, CMsg* pMsg);
// sub_518DB0 (__thiscall player): the whisper block list (kind 1 add, 2 remove, a name; 0xB30D
// {kind, result}; no answer when the block list posted the job).
void GObjPC_OnWhisperBlockReq(CGObjPC* pPC, CMsg* pMsg);
// sub_51A7E0 (__thiscall player): a BYTE to the battle arena manager (sub_669350 with the JID
// and the request); no answer here.
void GObjPC_OnBattleArenaReq(CGObjPC* pPC, CMsg* pMsg);
// sub_51A840 (__thiscall player): {kind, BYTE}: the service entry of the kind of the player's
// timed job manager gets the BYTE (sub_653560); nothing without one.
void GObjPC_OnServiceEntryReq(CGObjPC* pPC, CMsg* pMsg);
// sub_51A8C0 (__thiscall player): {NPC ID}: AQ_ItemQuotation selects the quotation of the NPC
// for the player (posted with 0; a failure is logged).
void GObjPC_OnItemQuotationReq(CGObjPC* pPC, CMsg* pMsg);

// GObjPC_Trijob.cpp (part 43; GObjPC_SendTrijobState is declared in GObjNPCNPC.h)

// sub_51AD80 (__thiscall player): the association reputation at an association NPC (0xB4DF).
void GObjPC_OnAssociationInfoReq(CGObjPC* pPC, CMsg* pMsg);
// sub_51B240 (__thiscall player): the two values of both association reputations (0xB4E0).
void GObjPC_OnAssociationReputationReq(CGObjPC* pPC, CMsg* pMsg);

// GObjPC_Quest.cpp (part 43)

// sub_51B370 (__thiscall player): the reward items chosen at the talk NPC (0xB515).
void GObjPC_OnRewardSelectReq(CGObjPC* pPC, CMsg* pMsg);
