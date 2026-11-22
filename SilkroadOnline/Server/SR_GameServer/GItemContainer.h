#pragma once

#include "SR_GameServer/GItem.h"

// GItemContainer.cpp: the container items (CGItemContainer: COS summoners, monster capsules,
// storages) and the parts of the COS summoner (CGItemCOSSummoner, GItemCOSSummoner.h) in GS21's
// range.

// ---------------------------------------------------------------------------------------------
// CGItemContainer (vftable 0xAE9934, 325 slots; CBase 0xAE9E4C; 0x190 bytes; ctor 0x492A00,
// dtor sub_492A80)

class CGItemContainer : public CGItem
{
public:
    // CGItemContainer::ctor (0x492A00)
    CGItemContainer();
    // sub_492A80
    virtual ~CGItemContainer();

    // 0x49A990 (folded with CGItemExpendable, GS23's range): CGItem::Reset.
    virtual void Reset();                                                   // 0
    // CGItemContainer::vf212 (0x492AD0): CGItem::Initialize as 0 / 1.
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);                    // 212
    // 0x49A9A0 (folded with CGItemExpendable, GS23's range): CGItem::Release.
    virtual void Release();                                                 // 214
    // CGItemContainer::vf216 (0x492B10): the clone has Data 0 and no dirty groups.
    virtual CGObj* CloneItem(const DWORD* pdwPlace);                        // 216
    virtual void WriteToStream(CByteStream* pStream, int nMode) = 0;        // 294
    virtual int HasMagParam() { return 0; }                                 // 300 0x559C70
    // 0x49A140 (folded, GS23's range): *pwError = 3, 0.
    virtual int CheckUnequip(WORD* pwError);                                // 301
    virtual int CheckEquip(WORD* pwError);                                  // 302
    virtual WORD DoJob(int* pnCount, CMsg* pMsg, DWORD dwArg3) = 0;         // 306
    virtual void UseSummonOrScroll(CMsg* pMsg, WORD* pwResult, DWORD dwArg3) = 0; // 307
    virtual int GetStockCount() { return 1; }                               // 314 0x5ECFD0
    virtual int SetStockCount(int nArg1) { return 1; }                      // 315 0x677A00
    // CGItemContainer::vf321 (0x492B00, a jump to CGItem::vf321)
    virtual void SetOwner(CGObj* pOwner);                                   // 321
};

C_ASSERT(sizeof(CGItemContainer) == 0x190);
