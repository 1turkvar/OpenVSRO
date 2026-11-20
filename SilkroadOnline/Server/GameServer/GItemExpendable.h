#pragma once

#include <winsock2.h>
#include <windows.h>

#include "GameServer/GObj.h"
#include "GameServer/GItem.h"

class CGObjPC;

// GItemExpendable.cpp: the expendable item (CGItemExpendable, TypeID 3-3: potions, scrolls,
// ammunition, summon and guild items ...) and its pool getter GObjPool_New3_3 (GObjFactory.h).

// ---------------------------------------------------------------------------------------------
// Provided by GS21: CGItem (vftable 0xAE9384, 325 slots), the base of every item. Only what
// CGItemExpendable overrides or calls is declared; slot names stay neutral (vfNNN) until the
// owner names them. Slot 316 of CGItem is ReturnConst_1_4, 318 ReturnConst_0_4, 303 / 323
// ReturnConst_0_6, 304 nullsub_4, 305 nullsub_1; 300 .. 302, 314 and 315 are pure.

class CGItem : public CGObj
{
public:
    CGItem();                                                   // CGItem::ctor
    virtual ~CGItem();                                          // CGItem::dtor

    virtual void Reset();                                       // 0 (sub_48F8A0)
    virtual void Release();                                     // 214 (CGItem::vf214)

    virtual int vf300() = 0;                                    // 300
    virtual int vf301(WORD* pwError) = 0;                       // 301
    virtual int vf302(WORD* pwError) = 0;                       // 302
    virtual int vf303() { return 0; }                           // 303
    virtual void vf304();                                       // 304
    virtual void vf305() {}                                     // 305
    // 306 .. 309: the use of the item (the packet, the result code, ...).
    virtual WORD vf306(int* pnCount, CMsg* pMsg, DWORD dwArg3); // 306
    virtual void vf307(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 307
    virtual void vf308(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 308
    virtual void vf309(CMsg* pMsg, WORD* pwResult, DWORD* pdwArg3, DWORD dwArg4); // 309
    virtual int vf310();                                        // 310
    virtual int vf311();                                        // 311
    // 312: splits nCount off the stack into a new item.
    virtual CGItem* vf312(int nCount);                          // 312
    // 313: takes nCount off the stack, returns what is left.
    virtual int vf313(int nCount);                              // 313
    virtual int vf314() = 0;                                    // 314 the stack count
    virtual int vf315(int nCount) = 0;                          // 315 sets the stack count
    virtual int vf316(int nDelta) { return 1; }                 // 316 adds to the stack count
    virtual WORD vf317(DWORD dwArg1, DWORD dwArg2);             // 317
    virtual int vf318(DWORD dwArg1) { return 0; }               // 318
    virtual __int64 vf319();                                    // 319 the item's database ID
    virtual int vf320();                                        // 320
    virtual void vf321(CGObjPC* pOwner);                        // 321
    virtual int vf322();                                        // 322
    virtual int vf323() { return 0; }                           // 323
    virtual int vf324();                                        // 324

public:
    // +000 .. +14B CGObj
    CGObjPC*            m_pOwner;           // +14C the player that owns the item
};

C_ASSERT(FIELD_OFFSET(CGItem, m_pOwner) == 0x14C);

// ---------------------------------------------------------------------------------------------
// CGItemExpendable (vftable 0xAEB2B4, 331 slots; CBase vftable_4 0xAEB7E4; source
// GItemExpendable.cpp). Deleting destructor CGItemExpendable::vf01 (0x4A1C30) is compiler made.

class CGItemExpendable : public CGItem
{
public:
    // 0x49A8E0
    CGItemExpendable();
    // 0x49A940
    virtual ~CGItemExpendable();

    // 0x49A990 (shared with CGItemContainer slot 0): CGItem::Reset.
    virtual void Reset();                                       // 0
    // 0x49A880: back into the pool; logs a second delete. *ppObj becomes NULL.
    virtual void vf213(CGObj** ppObj);                          // 213
    // 0x49A9A0 (shared with CGItemContainer slot 214): CGItem::Release.
    virtual void Release();                                     // 214

    virtual int vf300() { return 0; }                           // 300 ReturnConst_0_6
    // 0x49A140 (both slots; shared with CGItemContainer / CGItemCOSSummoner ...): error 3.
    virtual int vf301(WORD* pwError);                           // 301
    virtual int vf302(WORD* pwError);                           // 302

    // Pending (GS23b): the use of the expendables.
    virtual WORD vf306(int* pnCount, CMsg* pMsg, DWORD dwArg3); // 306 0x49ACA0
    virtual void vf307(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 307 0x49B9F0
    virtual void vf308(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 308 0x49B710
    virtual void vf309(CMsg* pMsg, WORD* pwResult, DWORD* pdwArg3, DWORD dwArg4); // 309 0x49C2B0

    // 0x49EDB0: NULL for a 3-3-13-15 item with bit 1 of its Params[5]; otherwise nCount
    // must be below the stack count (asserted), the stack keeps the rest and the clone
    // (slot 216) gets nCount.
    virtual CGItem* vf312(int nCount);                          // 312
    // 0x49EE80: the stack loses nCount (asserted below the count), returns the rest.
    virtual int vf313(int nCount);                              // 313
    // 0x49A150: the stack count (record Data).
    virtual int vf314();                                        // 314
    // 0x49A160: sets the stack count; a negative count is asserted and becomes 0.
    virtual int vf315(int nCount);                              // 315
    // 0x49A9B0: adds nDelta to the stack count, clamped to 0 .. MaxStack; returns the count.
    virtual int vf316(int nDelta);                              // 316
    // 0x49EEE0: 1 for a bullet (slot 25) and dwArg2 7, otherwise 0x180E.
    virtual WORD vf317(DWORD dwArg1, DWORD dwArg2);             // 317

    // New slots 325 .. 330.
    virtual int vf325();                                        // 325 0x4A0740 (GS24)
    virtual void vf326() {}                                     // 326 nullsub_7
    // Pending (GS23b).
    virtual void vf327(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 327 0x49D240
    virtual void vf328(CMsg* pMsg, WORD* pwResult, int* pnArg3, DWORD dwArg4); // 328 0x49D8F0
    virtual void vf329(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 329 0x49CF90
    virtual void vf330(CMsg* pMsg, WORD* pwResult, DWORD dwArg3); // 330 0x49CC80
};

// sub_49A840 (GObjFactory.h): an expendable from the pool (grown when empty), counted in
// g_nGItemExpendableNew, Reset (slot 0) and marked alive (+0x140).
extern int g_nGItemExpendableNew;                               // 0xCCF02C

// sub_49A090 (item in eax, count in esi; CGObjNPC::vf398): the setter of slot 315 without the
// negative check; returns the count.
int GItem_SetCount(CGItem* pItem, int nCount);

// ---------------------------------------------------------------------------------------------
// Provided by GS24: the pool of the expendables (CQue_CGItemExpendable, vftable 0xAEB7F0).

// sub_4A0DA0: the next free expendable, NULL when the pool is empty.
CGItemExpendable* GItemExpendablePool_Pop();
// sub_4A1240: the pool gets a new block of expendables.
void GItemExpendablePool_Grow();
// sub_4A0CE0 (item in eax): the expendable goes back to the pool.
void GItemExpendablePool_Push(CGObj* pItem);
