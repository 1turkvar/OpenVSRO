#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

class CDateTime;
class CGItem;
class CGObjChar;
class CGObjPC;
class CGameReferenceData;
class CGameWorld;
class CGameWorldMgr;
class CMsg;
class sDataStream;
struct RefSkill;
struct sGameWorldCreateParam;
namespace Quest { class CQuestManager; }

// GItemExpendableUse.cpp: the use of expendable items (CGItemExpendable slots 306 .. 309 and
// CUsedItemLimit::vf07, GS23): the checks and effects by item type. The results are the
// error codes of the item use answer (1: success, 2: failed, 0x18xx: the reason).

// CGItemExpendable::vf325 (0x4A0740; the body of the slot, GS23 owns the class): the item's
// record Data equals the MaxStack of its reference item (both asserted).
BOOL GItemExpendable_IsFullStack(CGItem* pItem);

// sub_49FF20 (amount in ebx, player in esi; CGItemExpendable::vf309, CUsedItemLimit::vf07): the
// resurrection scroll: a dead player is brought back (sub_4DF290), gets dwExpRate percent of
// the lost experience (+0x1CE0, halved in a free battle state) and dwAmount HP / MP or
// dwRecoverRate percent of the maximum. 6279 when the player is not dead.
WORD GItemExpendable_UseResurrection(DWORD dwAmount, CGObjChar* pPC, DWORD dwExpRate,
                                     DWORD dwRecoverRate);
// sub_49F590 (__thiscall on the player, NULL for the owner of the item; CGItemExpendable::vf309):
// the data stream tags of the item (RefObjItemLinkTables::mapAll): each registers a timed job
// of the player (UIU1 3-3-13 TypeID4 4 kind 3, 3-3-3-10 kind 10; USU1 / PSU1 kind 0; the
// others kind 5) and tells the timed job manager. 1 after the last tag, 2 / 5 / 6292 on failure.
WORD GItemExpendable_UseDataStreams(CGObjPC* pPC, CGItem* pItem, int* pnMinutes);
// sub_4A00C0 (packet in eax, player in ebx, Params[0] / [1] pushed; CGItemExpendable::vf307
// TypeID4 3, CUsedItemLimit::vf07): the return scroll. The packet holds the kind: 2 / 3 the
// return points A / B, 7 an optional teleport (its DWORD ID follows).
WORD GItemExpendable_UseReturnScroll(CMsg* pMsg, CGObjPC* pPC, int nParam0, int nParam1);
// sub_4A0380 (player in ebx; Params[0] / [1] and the descriptions of Params[2] / [3] pushed;
// vf307 TypeID4 1, CUsedItemLimit::vf07): the resurrection ("RESURRECT") or thief den
// ("THIEFDEN", the teleport of the object named by Params[3]) scroll.
WORD GItemExpendable_UseResurrectScroll(CGObjPC* pPC, int nParam0, int nParam1,
                                        const std::string* pDesc2, const std::string* pDesc3);
// sub_4A05B0 (player in esi; CUsedItemLimit::vf07): the check of the Hwan item: 2 without a
// player, 6281 dead, 6350 body mode 1, 6206 with RemainHwanCount 5, else 1.
WORD GItemExpendable_CheckHwanItem(CGObjChar* pPC);
// sub_4A0600 (player in edi; CUsedItemLimit::vf07): the check, then slot 300 and sub_4E4D00.
WORD GItemExpendable_UseHwanItem(CGObjChar* pPC, BYTE byValue);
// sub_4A0650 (item in edi; CGItemExpendable::vf307 TypeID4 10): a timed job of the item
// (Params[0] seconds, Params[1], Params[2]); 6292 when the owner has it already.
void GItemExpendable_UseTimedJobItem(CGItem* pItem, WORD* pwResult);
// sub_4A0780 (player in ecx, item in ebx; CGItemExpendable::vf306): registers the item in the
// player's collection book (6168 when it is there, 2 on failure) and logs operation 243.
void GItemExpendable_RegisterCollectionBook(CGObjChar* pPC, CGItem* pItem, WORD* pwResult);
// sub_4A08E0 (__stdcall; CGItemExpendable::vf306): the instance world entry item: the world of
// Params[1].Desc for the levels Params[2] .. Params[3]; Params[5] 7 needs the party master.
void __stdcall GItemExpendable_EnterInstanceWorld(CGItem* pItem, CGObjChar* pPC,
                                                  WORD* pwResult);

// ---------------------------------------------------------------------------------------------
// Provided by GS23 (CGItemExpendable) / GS21 (CGItem) / GS34 .. GS41 (CGObjPC) / GS77

// sub_49A260 (manager in eax, ID in ebx): the timed job manager has a job of kind 10 with the
// ID.
BOOL TimedJobMgr_HasItemJob(void* pMgr, int nID);
// sub_49A390 (player in esi): registers a timed job with the manager of the player (slot 374);
// 1 on success.
int GObjPC_RegisterTimedJob(CGObjChar* pPC, int nKind, DWORD dwRefID, DWORD dwEndTime,
                            int nArg5, int nArg6, int nArg7, int nArg8, int nArg9,
                            __int64 nItemID, int nArg12);
// CGObjPC slot 374 (+0x5D8): the timed job manager, NULL without one.
void* GObjPC_GetTimedJobMgr(CGObjChar* pPC);
// CGItem slot 319 (+0x4FC, CGItem::vf319 0x48F6D0): the 64-bit ID of the item.
__int64 GItem_Slot319(CGItem* pItem);
// sub_4F2A80 (player in ecx, code name in eax): registers the item in the collection book.
BOOL GObjPC_RegisterCollectionBookItem(CGObjChar* pPC, const char* pszCodeName);
// sub_4E4D00 (player in eax, value in esi, 0 pushed).
void GObjPC_4E4D00(CGObjChar* pPC, BYTE byValue, int nZero);
// sub_5F7440 (player in ecx, manager in edx): creates the instance world of the parameters and
// moves the player in; 1 on success, 7 when the world is full.
WORD GameWorldMgr_CreateInstanceWorld(CGObjChar* pPC, CGameWorldMgr* pMgr, const DWORD* pdwKey,
                                      sGameWorldCreateParam* pParam);

// ---------------------------------------------------------------------------------------------
// For sub_49F590, sub_4A00C0 and sub_4A0380

// Provided by GS23: sub_49F090 (item and player pushed, callee cleans; the player may be NULL):
// the checks of the data stream tags; 1 when the item may be used.
WORD __stdcall GItemExpendable_CheckDataStreams(CGItem* pItem, CGObjPC* pPC);
// Provided by GS23: sub_49EF00 (player in eax, item in edi; the two pointers pushed): the
// minutes left of the item into *pnMinutes, added to *pdtEnd.
void GItemExpendable_AddRemainMinutes(CGObjPC* pPC, CGItem* pItem, int* pnMinutes,
                                      CDateTime* pdtEnd);
// Provided by GS161: sub_864AA0 (stream in eax): the status kind of a BCS1 tag by its name
// ("INC_INVENTORY_SIZE"), 0 (asserted) for any other.
BYTE BufCharacterStatus_GetKind(const sDataStream* pStream);
// Provided by GS59: sub_580900 (name in ecx, manager pushed): the quest of the code name (DWORD
// +4 its ID), NULL without one.
const BYTE* QuestManager_FindQuestByName(const char* pszName, Quest::CQuestManager* pMgr);
// Provided by GS22 (GItemMonsterCapsule.h): sub_495690 (reference data in eax, name in edi):
// the skill (DWORD +4 its ID, +0x280 the pointer to its duration in ms), NULL without one.
const RefSkill* GameReferenceData_FindSkillByCodeName(CGameReferenceData* pRef,
                                                      const std::string& strCodeName);
// Provided by GS22 (GItemCOSSummoner.h): sub_4B84F0 (inventory +0x1C10 in esi, __stdcall).
BYTE Inventory_FindItemSlot(void* pInventory, CGItem* pItem, BYTE byFirstSlot);
// Provided by GS91: slot 5 (+0x14) of the timed job manager of a player (8 arguments pushed):
// the notice of an item timed job (0x79 / 0x6E).
void TimedJobMgr_NotifyItemJob(void* pMgr, DWORD dwOp, BYTE bySlot, BYTE byValue,
                               DWORD dwRefObjID, DWORD dwTag, DWORD dwZero, DWORD dwID,
                               DWORD dwZero2);
// Provided by GS76: sub_5F6C90 (manager in ecx, position DWORD pushed): slot 30 (+0x78) of the
// game world of the position's world ID (asserted FALSE without one); a world the item may not
// be used in.
BOOL GameWorldMgr_Sub5F6C90(CGameWorldMgr* pMgr, DWORD dwWorldRegion);
// Provided by GS76: slot 21 (+0x54) of a game world (CGameWorld: 1; CDataDrivenGameWorld
// 0x60A230): FALSE with the error code in *pdwResult when the player may not go there.
BOOL GameWorld_Slot21(CGameWorld* pWorld, CGObjPC* pPC, DWORD* pdwResult);
// Util_StrCmpNoCase (0x41C0B0, ShardManager\ShardData.h; the second string in esi): 0 when
// equal.
int Util_StrCmpNoCase(const char* psz1, const char* psz2);
