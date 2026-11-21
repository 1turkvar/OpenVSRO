#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <vector>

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

// GS36: sub_4F0940 (the amounts in eax / edx / ecx, player in esi, flag pushed): the three silk
// amounts, 0x3153 to the player with the flag 1 (GObjPC_Shard.cpp there).
void GObjPC_SetSilk(int nSilk0, int nSilk1, int nSilk2, CGObjPC* pPC, int nSend);
// GS36: sub_4EDF80 (capsule in eax, player in edi, request pushed): the gacha notice of a
// mutated capsule (GObjPC_Gacha.cpp there).
void GObjPC_SendGachaNotice(CGItem* pItem, CGObjPC* pPC, const BYTE* pRequest);
// GS37: sub_4F1DA0 (player in ecx): the tokens of the player go (GObjPC_Token.cpp there).
void GObjPC_ReleaseTokens(CGObjPC* pPC);
// GS38 (members of CGObjPC_COSManager there): sub_4FAF60 (__stdcall) OnCOSJob, the answer of
// an AQ_COSManipulator (1 when it is handled).
WORD COSManager_OnCOSJob(CGObjPC_COSManager* pMgr, AQ_COSManipulator* pJob);
// GS3 / GS38: sub_418100 (game ID in eax, CGame asserted): the player becomes a trader of the
// game.
void Game_OnTraderCart(DWORD dwGameID);
// GS59: sub_5804B0 (manager in eax, quest ID in ecx, player in edi, kind in ebx; player, 5, 0
// pushed): the answer of an AQ_QuestDataManager (kinds 0 .. 2).
void QuestManager_OnQuestDataJob(Quest::CQuestManager* pMgr, DWORD dwQuestID, CGObjPC* pPC,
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
