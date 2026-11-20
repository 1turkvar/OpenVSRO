#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

#include "ServerCommon/InstanceRecords.h"
#include "GameServer/GObj.h"

class CByteStream;
class CGItem;
class CGObjChar;
class mfunc_desc;
struct RefMagicOptGroupByName;
struct RefMagicOptLevel;

// ---------------------------------------------------------------------------------------------
// CGItem (vftable 0xAE9384, 325 slots; CBase vftable 0xAE9874, 0x190 bytes): the base of the
// game items (CGItemEquip, CGItemExpendable, CGItemContainer). Runtime class 0xADEB90 ("CGItem",
// size 0x190, no factory, base CGObj). The record (+0x34) is a CInstanceItem.

class CGItem : public CGObj
{
    BS_DECLARE_RUNTIME_CLASS(CGItem)                    // CBase slot 0 (0x48F740)

public:
    // CGItem::ctor (0x48F750)
    CGItem();
    // CGItem::dtor (0x48F800; deleting 0x492720 through the CBase thunk)
    virtual ~CGItem();

    // sub_48F8A0
    virtual void Reset();                                                   // 0
    // CGItem::vf172 (0x48FA30): the place is fitted by the map first (sub_530A00).
    virtual BOOL EnterWorld(DWORD dwWorldRegion, GOBJ_PLACE place, GOBJ_PLACE place2, float f,
                            DWORD dwFlag);                                  // 172
    // CGItem::vf211 (0x48F9B0): an item on the ground.
    virtual void Update(float fElapsed);                                    // 211
    // CGItem::vf212 (0x48F930): dwArg5 is a list of binding options, NULL without one.
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);                    // 212
    // CGItem::vf214 (0x48F8F0)
    virtual void Release();                                                 // 214
    // CGItem::vf217 (0x48FB30)
    virtual void LeaveWorld();                                              // 217
    // CGItem::vf223 (0x48F670)
    virtual void SetID64(__int64 nID64);                                    // 223
    // CGItem::vf224 (0x48F6C0)
    virtual __int64 GetID64();                                              // 224
    // 0x490210 (the code of CGObj::vf219): slot 124 with (2, 0xFF, 0).
    virtual BYTE vf226();                                                   // 226
    // CGItem::vf293 (0x48FC10)
    virtual void vf293(CByteStream* pStream, int nMode);                    // 293
    // CGItem::vf294 (0x48FB60)
    virtual void WriteToStream(CByteStream* pStream, int nMode);            // 294

    virtual int vf300() = 0;                                                // 300
    virtual int vf301(WORD* pwError) = 0;                                   // 301
    virtual int vf302(WORD* pwError) = 0;                                   // 302
    // 0x559C70; CGItemCOSSummoner returns its CharData (+0x190).
    virtual void* vf303() { return NULL; }                                  // 303
    virtual void vf304(int* pnArg1) {}                                      // 304 0x9BF500
    virtual int vf305() { return 0; }                                       // 305 0x66B100
    // CGItem::vf306 (0x491750): asserts, 2.
    virtual WORD vf306(DWORD* pdwArg1, DWORD dwArg2, DWORD dwArg3);         // 306
    // CGItem::vf307 (0x491760, also slot 308): asserts.
    virtual int vf307(DWORD dwArg1, WORD* pwArg2, DWORD dwArg3);            // 307
    virtual int vf308(DWORD dwArg1, WORD* pwArg2, DWORD dwArg3);            // 308
    // CGItem::vf309 (0x491770): asserts.
    virtual BOOL vf309(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4); // 309
    // CGItem::vf310 (0x48FC70): pPicker picks the item up into the slot.
    virtual int vf310(BYTE bySlot, CGObjChar* pPicker);                     // 310
    // CGItem::vf311 (0x48FDF0): the item is dropped around the position.
    virtual int vf311(DWORD dwWorldRegion, DWORD dwPlace00, DWORD dwPlace04, WORD wRegionID,
                      float x, float y, float z, DWORD dwFlag);             // 311
    // CGItem::vf312 / vf313 (0x48F650 / 0x48F660): assert, 0 / 1.
    virtual int vf312(DWORD dwArg1);                                        // 312
    virtual int vf313(DWORD dwArg1);                                        // 313
    // The stack count of an expendable (CGItemExpendable).
    virtual int vf314() = 0;                                                // 314
    virtual int vf315(int nArg1) = 0;                                       // 315
    virtual int vf316(int nCount) { return 1; }                             // 316 0x677A00
    // CGItem::vf317 (0x4903E0): the error 0x180E.
    virtual WORD vf317(DWORD dwArg1, DWORD dwArg2) { return 0x180E; }       // 317
    virtual BOOL vf318(int nArg1) { return 0; }                             // 318 0x537ED0
    // CGItem::vf319 / vf320 (0x48F6D0 / 0x48F6E0): Serial64 of the record.
    virtual __int64 GetSerial();                                            // 319
    virtual void SetSerial(__int64 nSerial);                                // 320
    // CGItem::vf321 (0x48F990): the owner (a character or a storage owner).
    virtual void SetOwner(CGObj* pOwner);                                   // 321
    // 0x495950 (GS22): the value +0x15C.
    virtual void vf322(int nValue);                                         // 322
    virtual int vf323() { return 0; }                                       // 323 0x559C70
    // CGItem::vf324 (0x4926A0): the record has rent info with a rent type.
    virtual BOOL IsRentItem();                                              // 324

    // sub_4901C0 (item in eax; slot 211, sub_4E9480): the pick-up right of m_dwPickOwnerID ends
    // (0x304D to the region).
    void ReleasePickOwner();
    // sub_4909C0 (slot 293): the Rarity of the reference object, bit 0 set by slot 300.
    BYTE GetRarityFlags();

    CInstanceItem* GetRecord() { return (CInstanceItem*)m_pRecord; }

public:
    CGObj*              m_pOwner;               // +14C slot 321
    DWORD               m_dwPickOwnerID;        // +150 only this game ID may pick the item up
    DWORD               m_dwOwnerID;            // +154 the game ID of m_pOwner
    float               m_fPickOwnerTime;       // +158 the pick-up right ends after 30 seconds
    DWORD               m_dw15C;                // +15C slot 322
    __int64             m_nID64;                // +160 the ID64 before slots 212 / 223
    __int64             m_nSerial;              // +168 the Serial64 before slot 320
    std::string         m_strDropper;           // +170 the name of who dropped it (slot 311)
    BYTE                m_byLifeState;          // +18C (CGObj +0x30 points here)
    BYTE                m_by18D;                // +18D
    BYTE                m_pad18E[2];            // +18E
};

C_ASSERT(FIELD_OFFSET(CGItem, m_pOwner) == 0x14C);
C_ASSERT(FIELD_OFFSET(CGItem, m_fPickOwnerTime) == 0x158);
C_ASSERT(FIELD_OFFSET(CGItem, m_nID64) == 0x160);
C_ASSERT(FIELD_OFFSET(CGItem, m_strDropper) == 0x170);
C_ASSERT(FIELD_OFFSET(CGItem, m_byLifeState) == 0x18C);
C_ASSERT(sizeof(CGItem) == 0x190);

// sub_4901B0 (item in eax, game ID in ecx; CGObjChar::vf149, CGObjNPC::vf398 and the drops): only
// the game ID may pick the item up for the next 30 seconds.
inline void GItem_SetPickOwner(CGItem* pItem, DWORD dwGameID)
{
    pItem->m_dwPickOwnerID = dwGameID;
    pItem->m_fPickOwnerTime = 0.0f;
}

// Out-of-line helpers of the game item (CGItem) around its record (CInstanceItem at +0x34).
// The callers are the enchant / socket code, the COS pets and the storage jobs.

// The record of the item.
inline CInstanceItem* GItem_GetRecord(CGItem* pItem)
{
    return *(CInstanceItem**)((BYTE*)pItem + 0x34);
}

// sub_459C50 (item in eax): the name of the creator.
const char* GItem_GetCreaterName(CGItem* pItem);
// sub_459C70 (item in esi, __stdcall): the OptLevel; with bTotal the binding option sum
// (type 2), byExtra and the value of the magic parameter 'nier' are added (BYTE arithmetic).
BYTE GItem_GetOptLevel(CGItem* pItem, BOOL bTotal, BYTE byExtra);
// sub_459CF0 (item in ecx): the BYTE sum of nOptValue of the binding options of type 2.
BYTE GItem_SumBindingOptionValues2(CGItem* pItem);
// sub_459D30 (item in eax): MagParamNum; above 12 it is logged and asserted (and returned).
BYTE GItem_GetMagParamNum(CGItem* pItem);
// sub_459D60 (item in eax): the item has a database ID (ID64 != 0).
BOOL GItem_HasID64(CGItem* pItem);
// sub_459D80 (item in eax): MaxStack of the reference item (asserts that it is resolved).
int GItem_GetMaxStack(CGItem* pItem);
// sub_471880 (item in eax; CGItemEquip::vf302): ReqLevel i (asserted below 4) of the reference
// item, 0 when its ReqLevelType is negative.
BYTE GItem_GetReqLevel(CGItem* pItem, BYTE byIndex);
// sub_4775A0 (item in ecx; the enchant / bless operations, CGItemExpendable::vf309, the open
// market): the degree of the reference item. ItemClass 0 is 0; an equipment (slot 33) has
// three classes per degree ((ItemClass - 1) / 3 + 1), any other item returns ItemClass.
int GItem_GetDegree(CGItem* pItem);

// sub_4925B0 (type in al, item in ecx): the binding options of the type (sub_8461A0 on the
// record), NULL without one.
CInstanceItem::BindingOptionList* GItem_FindBindingOptions(CGItem* pItem, BYTE byType);
// sub_490550 (pwID in edi; item, code, three out pointers pushed): the index of the first magic
// parameter whose option has the parameter code; its ID, the high WORD of its low DWORD, its
// high DWORD and its descriptor (ppDesc may be NULL) go out. -1 (outs 0) without one.
int GItem_FindMagParam(CGItem* pItem, DWORD dwCode, WORD* pwHigh, DWORD* pdwValue,
                       mfunc_desc** ppDesc, WORD* pwID);

// sub_490230 (pDest in ebx; pSrc, out pushed; CGItem::vf310, CGStorageOP::vf19, sub_4B2890): TRUE
// when pSrc can be merged into the stack pDest (both expendables of the same reference object,
// pDest below MaxStack, the same creator for a specialty, no 3-3-13-15 item with the reference
// bit 0x340 & 2, the same rent); *pnCount is the count that fits (at most pSrc's count).
BOOL GItem_GetMergeCount(CGItem* pDest, CGItem* pSrc, int* pnCount);
// sub_492690 (item in eax): the rent type of the record's rent info, 0 without one.
int GItem_GetRentType(CGItem* pItem);
// sub_4926B0 (item in eax, other pushed): the two items have the same rent (sub_845A60); FALSE
// for a NULL item.
BOOL GItem_IsSameRent(CGItem* pItem, CGItem* pOther);

// sub_492980 / sub_4929C0 (TypeID in eax): 3-3-13-15 and 3-3-13 (not bionic).
inline BOOL TypeID_Is3_3_13_15(const WORD* pwTypeID)
{
    WORD wTypeID = *pwTypeID;
    return !(wTypeID & 2) && (wTypeID & 0x1C) == 0xC && (wTypeID & 0x60) == 0x60 &&
           (wTypeID & 0x780) == 0x680 && (wTypeID & 0xF800) == 0x7800;
}
inline BOOL TypeID_Is3_3_13(const WORD* pwTypeID)
{
    WORD wTypeID = *pwTypeID;
    return !(wTypeID & 2) && (wTypeID & 0x1C) == 0xC && (wTypeID & 0x60) == 0x60 &&
           (wTypeID & 0x780) == 0x680;
}

// ---------------------------------------------------------------------------------------------
// Provided by GS46 (CMap), GS157 (CInstanceItem), GS34 / GS35 (CGObjChar, CGObjPC)

// sub_530A00 (place2 in ebx; world / region, 1 and the place pushed): fits the place the item
// enters at to the map (g_pMap asserted by the caller).
void Map_FitPlace(GOBJ_PLACE* pPlace2, DWORD* pdwWorldRegion, int nOne, GOBJ_PLACE place);
// sub_845E50 (record in eax): the binding options back to their table; sub_8459B0 (record in
// esi): the rent info back to its table (+0xD4 = NULL).
void InstanceItem_ReleaseBindingOptions(CInstanceItem* pRecord);
void InstanceItem_ReleaseRentInfo(CInstanceItem* pRecord);
// sub_845A60 (pRecord in eax, pOther in ecx): the rent info of both match.
BOOL InstanceItem_IsSameRent(CInstanceItem* pRecord, CInstanceItem* pOther);
// sub_4EACA0 (player in eax, amount in edi): the gold of a picked-up gold item.
void GObjPC_AddGold(CGObjChar* pPC, int nAmount);
// slot 350 (+0x578) of a character: the item in the inventory slot, NULL for an empty one.
CGItem* GObjChar_Slot350(CGObjChar* pChar, BYTE bySlot);

// sub_47ED60 (TypeID in eax; sub_510980): an item (TypeID1 3, not bionic) with the cash bit
// (bit 0) set.
inline BOOL TypeID_IsCashItem(const WORD* pwTypeID)
{
    WORD wTypeID = *pwTypeID;
    return !(wTypeID & 2) && (wTypeID & 0x1C) == 0xC && (wTypeID & 1);
}
