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
// CGItem (vftable 0xAE9384, 325 slots; CBase vftable 0xAE989C, 0x190 bytes): the base of the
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

// ---------------------------------------------------------------------------------------------
// The magic parameters (MagParamNum / MagParam of the record) and the binding options

// sub_4903F0 (index in ecx, pwID in eax, pdwValue in ebx; item, pwHigh pushed; CEnchant::vf11,
// sub_4F2640): the parameter nIndex (ID, high WORD of its low DWORD, high DWORD) and its option
// descriptor; NULL (outs untouched) for an index out of range.
mfunc_desc* GItem_GetMagParamAt(CGItem* pItem, int nIndex, WORD* pwID, WORD* pwHigh,
                                DWORD* pdwValue);
// sub_4904B0 (index in eax, item in ecx; CAlchemyMagicOptionOP::vf03, sub_496A70): the same
// without the ID; the MLevel of the option goes to *pdwMLevel.
mfunc_desc* GItem_GetMagParamDesc(CGItem* pItem, int nIndex, WORD* pwHigh, DWORD* pdwValue,
                                  DWORD* pdwMLevel);
// sub_490680 (__stdcall; sub_506B60): the level 3 entry of the magic option with the code name.
RefMagicOptLevel* GItem_FindMagicOptLevel3(const std::string& strName);
// sub_490720 (__stdcall; the bless / enchant operations): appends a parameter to an equipment
// that has room (GItem_GetMagParamCapacity).
BOOL __stdcall GItem_AddMagParam(CGItem* pItem, DWORD dwLow, DWORD dwHigh);
// sub_4907D0 (index in eax, item in ecx): replaces the parameter nIndex of an equipment.
BOOL GItem_SetMagParam(int nIndex, CGItem* pItem, DWORD dwLow, DWORD dwHigh);
// sub_490830 (index in eax, item pushed): removes the parameter nIndex, the later ones move up.
BOOL GItem_RemoveMagParam(int nIndex, CGItem* pItem);
// sub_490930 (player in eax, item in ecx; sub_4C8D10, sub_525DC0, sub_617F70): the creator of
// the item is the player (its nick name for a specialty).
BOOL GItem_IsCreatedBy(CGObjChar* pPC, CGItem* pItem);
// sub_491780 (__stdcall): the number of parameters an equipment may have (MaxMagicOptCount, plus
// one per 'dura' / 'nrep' parameter, at most 12); 0 for no equipment.
BYTE __stdcall GItem_GetMagParamCapacity(CGItem* pItem);
// sub_491890 (__thiscall; CGItemExpendable::vf309, sub_4C7AF0): one use of the repair count
// ('rep' above 1) of the item, saved at once and sent to the owner.
void GItem_UseRepairCount(CGItem* pItem);
// sub_4919E0 (__stdcall; CGItemEquip::vf317, CGObjCOS_Pet::vf400, ...): the character meets the
// ReqLevel entries of the item (1: level, 0x201 .. 0x206: mastery level, 0x301: +0x1C58 of a
// player, 2 .. 4 / 16 not checked). *pwError: 2, 0x18F7 or 0x186C.
BOOL __stdcall GItem_CheckReqLevel(CGItem* pItem, CGObjChar* pChar, WORD* pwError);
// sub_490390 (item in esi; sub_4E9C40): an equipment for which slot 277 or 284 is 1, or whose
// sub_496C20 value is 0 .. 8.
BOOL GItem_490390(CGItem* pItem);

// sub_492560 (item in esi, index in bl; the socket stone operations): the binding option of type
// 1 in the slot; NULL is logged ("CGItem::GetBindOption").
CInstanceBindingOptionWithItem* GItem_GetBindOption(CGItem* pItem, BYTE bySlot);
// sub_4925C0 (item in edx, type in cl, option in eax): CInstanceItem::AddBindingOption.
void GItem_AddBindingOption(CGItem* pItem, BYTE byType, CInstanceBindingOptionWithItem* pOption);
// sub_4925F0 (item in eax, slot pushed): 0 without a socket in the slot, 1 for an empty one, 2
// for one with an option.
BYTE GItem_GetSocketState(CGItem* pItem, BYTE bySlot);
// sub_492680 (item in eax): sub_845BA0 on the record.
int GItem_492680(CGItem* pItem);
// sub_4926D0 (item in eax, rent info in ecx; sub_4B7A50): the rent info becomes the record's when
// it has none and the IDs match.
BYTE GItem_AttachRentInfo(CGItem* pItem, CInstanceRentItemInfo* pRentInfo);

// sub_48F610 (out in esi, TypeID1 in al, TypeID4 in dx, TypeID3 in cl; bionic, TypeID2 pushed;
// sub_524CD0, sub_525950, sub_525AC0): the packed TypeID.
WORD* TypeID_Make(WORD* pwOut, BYTE byTypeID1, WORD wTypeID4, BYTE byTypeID3, BYTE byBionic,
                  BYTE byTypeID2);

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
// sub_8461A0 (record in eax, type pushed): the binding options of the type, NULL without them;
// sub_8460F0 (record in eax): the type 1 option of the slot, NULL without one; sub_845BA0;
// sub_8459E0 (record in eax, rent info in ecx).
CInstanceItem::BindingOptionList* InstanceItem_FindBindingOptions(CInstanceItem* pRecord,
                                                                  BYTE byType);
CInstanceBindingOptionWithItem* InstanceItem_FindBindingOption(CInstanceItem* pRecord,
                                                               BYTE bySlot);
int InstanceItem_845BA0(CInstanceItem* pRecord);
BYTE InstanceItem_AttachRentInfo(CInstanceItem* pRecord, CInstanceRentItemInfo* pRentInfo);
// GS22: sub_496C20 (item in eax), sub_495CA0 (al 0, item in ecx).
int GItemEquip_496C20(CGItem* pItem);
void GItem_495CA0(CGItem* pItem, BYTE byZero);
// GS203: sub_9742D0 (record in ecx; -1, string pushed): the UPDATE statement of the dirty groups.
void DBRecord_BuildUpdateQuery(CDBRecord* pRecord, int nGroups, std::string* pstrQuery);
// GS28: sub_4B84F0 (inventory in esi; item, 0 pushed): the slot of the item (logged, 0xFF when
// it is not there).
class CPCInventory;
BYTE Storage_FindItemSlotLogged(CPCInventory* pInventory, CGItem* pItem, int nZero);
// GS35: sub_4EFA00 (inventory in esi): the changed item of the slot to the player.
void GObjPC_SendItemChange(CPCInventory* pInventory, CGObj* pOwner, BYTE bySlot, int nFlags,
                           BYTE byZero1, BYTE byZero2);
// GS63: sub_59E750 (mastery in eax, skill block pushed): the level of the mastery.
BYTE SkillBlock_GetMasteryLevel(DWORD dwMastery, BYTE* pBlock);
// GS34: CGObjPC::GetField_0x1C58 (player in eax).
BYTE GObjPC_GetField1C58(CGObjChar* pPC);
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

// ---------------------------------------------------------------------------------------------
// Provided by GS21: CGItem (vftable 0xAE9384, 325 slots, 0x190 bytes) and CGItemContainer
// (vftable 0xAE9934). Provisional declaration of what the derived items of GS22 use; the layout
// follows CGItem::ctor 0x48F750 / dtor 0x48F800 and slots 319 .. 322. GS21's classes replace
// this block (argument types of the new slots 300 .. 324 are neutral where GS22 does not call
// them).

#include "GameServer/GObj.h"

class CGObjPC;
class CharData;

class CGItem : public CGObj
{
public:
    CGItem();                                               // 0x48F750
    virtual ~CGItem();                                      // 0x48F800

    virtual void Reset();                                   // 0 (sub_48F8A0)
    virtual void Update(float fElapsed);                    // 211
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212
    virtual void Release();                                 // 214
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294

    virtual BOOL vf300() = 0;                               // 300
    virtual void vf301(WORD* pwResult) = 0;                 // 301
    virtual void vf302(WORD* pwResult) = 0;                 // 302
    virtual CharData* vf303() { return NULL; }              // 303
    virtual void vf304(std::vector<CharData>* pvecData) {}  // 304
    virtual void vf305() {}                                 // 305
    virtual WORD vf306(DWORD* pdwResult, int nArg2, int nArg3); // 306
    virtual void vf307(int nArg1, WORD* pwResult, int nArg3); // 307
    virtual void vf308(int nArg1, WORD* pwResult, int nArg3); // 308
    virtual BOOL vf309(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4); // 309
    virtual int vf310(BYTE byArg1, int nArg2);              // 310
    virtual int vf311(DWORD dwArg1, DWORD dwArg2);          // 311
    virtual int vf312(DWORD dwArg1);                        // 312
    virtual int vf313(DWORD dwArg1);                        // 313
    virtual BOOL vf314() = 0;                               // 314
    virtual BOOL vf315() = 0;                               // 315
    virtual BOOL vf316() { return TRUE; }                   // 316
    virtual WORD vf317(CGObjPC* pPC, BYTE bySlot);          // 317
    virtual BOOL vf318(CGItem* pOther) { return FALSE; }    // 318
    virtual __int64 vf319();                                // 319 the serial (record +0xC0)
    virtual void vf320(__int64 nSerial);                    // 320
    virtual void vf321(CGObjPC* pOwner);                    // 321
    virtual void vf322(DWORD dwValue);                      // 322
    virtual BOOL vf323() { return FALSE; }                  // 323
    virtual BOOL vf324();                                   // 324

    CInstanceItem* GetItemRecord() { return (CInstanceItem*)m_pRecord; }

public:
    CGObjPC*        m_pOwner;           // +14C slot 321
    DWORD           m_dw150;            // +150
    DWORD           m_dwOwnerGameID;    // +154 slot 321 (owner +8)
    DWORD           m_dw158;            // +158
    DWORD           m_dw15C;            // +15C slot 322
    DWORD           m_dw160;            // +160
    DWORD           m_dw164;            // +164
    __int64         m_nPrevSerial;      // +168 slot 320
    std::string     m_str170;           // +170
    BYTE            m_by18C;            // +18C m_pLifeState points here
    BYTE            m_by18D;            // +18D
    BYTE            m_pad18E[2];        // +18E
};

C_ASSERT(FIELD_OFFSET(CGItem, m_pOwner) == 0x14C);
C_ASSERT(FIELD_OFFSET(CGItem, m_nPrevSerial) == 0x168);
C_ASSERT(FIELD_OFFSET(CGItem, m_str170) == 0x170);
C_ASSERT(sizeof(CGItem) == 0x190);

class CGItemContainer : public CGItem
{
public:
    CGItemContainer();                                      // 0x492A00
    virtual ~CGItemContainer();                             // sub_492A80 (deleting 0x495680)

    virtual void Reset();                                   // 0 (sub_49A990)
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212
    virtual void Release();                                 // 214
    virtual CGObj* CloneItem(const DWORD* pdwPlace);        // 216
    virtual void WriteToStream(CByteStream* pStream, int nMode) = 0; // 294
    virtual BOOL vf300() { return FALSE; }                  // 300
    virtual void vf301(WORD* pwResult);                     // 301 (sub_49A140)
    virtual void vf302(WORD* pwResult);                     // 302 (sub_49A140)
    virtual WORD vf306(DWORD* pdwResult, int nArg2, int nArg3) = 0; // 306
    virtual void vf307(int nArg1, WORD* pwResult, int nArg3) = 0; // 307
    virtual BOOL vf314() { return TRUE; }                   // 314
    virtual BOOL vf315() { return TRUE; }                   // 315
    virtual void vf321(CGObjPC* pOwner);                    // 321
};

C_ASSERT(sizeof(CGItemContainer) == 0x190);
