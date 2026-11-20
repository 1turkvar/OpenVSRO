#pragma once

#include <winsock2.h>
#include <windows.h>

class CGItem;
class CGObjChar;
class CGObjPC;
class CGameWorldMgr;
struct sGameWorldCreateParam;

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
