#pragma once

#include "BSLib/ChunkAllocator.h"
#include "GameServer/CharData.h"
#include "GameServer/GItem.h"

// GItemContainer.cpp: the container items (CGItemContainer: COS summoners, monster capsules,
// storages) and the parts of the COS summoner (CGItemCOSSummoner) in GS21's range.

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
    virtual int vf300() { return 0; }                                       // 300 0x559C70
    // 0x49A140 (folded, GS23's range): *pwError = 3, 0.
    virtual int vf301(WORD* pwError);                                       // 301
    virtual int vf302(WORD* pwError);                                       // 302
    virtual WORD vf306(DWORD* pdwArg1, DWORD dwArg2, DWORD dwArg3) = 0;     // 306
    virtual int vf307(DWORD dwArg1, WORD* pwArg2, DWORD dwArg3) = 0;        // 307
    virtual int vf314() { return 1; }                                       // 314 0x5ECFD0
    virtual int vf315(int nArg1) { return 1; }                              // 315 0x677A00
    // CGItemContainer::vf321 (0x492B00, a jump to CGItem::vf321)
    virtual void SetOwner(CGObj* pOwner);                                   // 321
};

C_ASSERT(sizeof(CGItemContainer) == 0x190);

// ---------------------------------------------------------------------------------------------
// CGItemCOSSummoner (vftable 0xAE9E5C, 329 slots; CBase 0xAEA384; 0x1FC bytes): the item that
// summons a COS; its CharData (+0x190) holds the COS. The class layout and slots 294, 304 .. 307,
// 325 .. 327 are GS22's; the ctor, the dtor, slots 213, 214, 303, 328 and the pool getter are
// GS21's.

class CGItemCOSSummoner : public CGItemContainer
{
public:
    // CGItemCOSSummoner::ctor (0x492C10)
    CGItemCOSSummoner();
    // sub_492C80
    virtual ~CGItemCOSSummoner();

    // 0x4A2EF0 (GS24)
    virtual void Reset();                                                   // 0
    // CGItemCOSSummoner::vf213 (0x492BB0): back to g_COSSummonerPool.
    virtual void vf213(CGObj** ppObj);                                      // 213
    // CGItemCOSSummoner::vf214 (0x492CF0)
    virtual void Release();                                                 // 214
    // GS22: 0x492D40
    virtual void WriteToStream(CByteStream* pStream, int nMode);            // 294
    // CGItemCOSSummoner::vf303 (0x4929F0)
    virtual void* vf303() { return &m_CharData; }                           // 303
    // GS22: 0x493790, 0x4939F0, 0x493070, 0x493100
    virtual void vf304(int* pnArg1);                                        // 304
    virtual int vf305();                                                    // 305
    virtual WORD vf306(DWORD* pdwArg1, DWORD dwArg2, DWORD dwArg3);         // 306
    virtual int vf307(DWORD dwArg1, WORD* pwArg2, DWORD dwArg3);            // 307
    // GS22: 0x493960, 0x493440, 0x493590
    virtual int vf325(DWORD dwArg1);                                        // 325
    virtual int vf326(CDBRecord* pCOS);                                     // 326
    virtual int vf327(CDBRecord* pCOS);                                     // 327
    // CGItemCOSSummoner::vf328 (0x492D20): 4 without bit 0, 2 with bits 0 and 1, otherwise 3.
    virtual BYTE vf328(BYTE byFlags);                                       // 328

public:
    CharData            m_CharData;             // +190
};

C_ASSERT(FIELD_OFFSET(CGItemCOSSummoner, m_CharData) == 0x190);
C_ASSERT(sizeof(CGItemCOSSummoner) == 0x1FC);

// The pool of the COS summoners (0xCCEED4; GS22: dynamic initializer sub_493DC0, Free
// sub_493F50, PopFree sub_494260, AllocItemBlock sub_494580).
extern CChunkAllocatorST<CGItemCOSSummoner> g_COSSummonerPool;
