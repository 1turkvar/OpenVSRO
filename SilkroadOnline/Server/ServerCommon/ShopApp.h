#pragma once

#include <windows.h>

class CPackageItem;

// ShopApp.h: the shop application of an NPC shop (ServerCommon\ShopApp.cpp of the original,
// 0x866940 .. of SR_GameServer, with CShopDataModel). Only the members of the ported chunks are
// declared; the slots 1 .. 5 and the destructor come with chunks 77 / 119.

// ---------------------------------------------------------------------------------------------
// CShopApp (vftable 0xB12C50, 6 slots, 0x10 bytes: CGShop adds no data, operator new(0x10) in
// CGShopAppGroup sub_616BE0). Constructor sub_866F80 (object in eax).

class CShopApp
{
public:
    // sub_866F80: the vftable, +08 and +04 cleared; +0C stays uninitialised.
    CShopApp();
    // Slot 0 is pure (__purecall): the package item of the shop (CGShop: a CGPackageItem).
    virtual CPackageItem* CreatePackageItem() = 0;                          // 0
    // CShopApp::dtor 0x866FB0 (the vftable, then the tail of slot 4; scalar deleting slot 1
    // 0x866F90). Provided by chunk 77.
    virtual ~CShopApp();                                                    // 1
    // CShopApp::vf02 (0x866FC0): +04 and +08 (each asserted when already set); 1. Provided by
    // chunk 77.
    virtual int Initialize(void* p04, void* p08);                           // 2
    // CShopApp::vf03 (0x867450): asserts without +08, then sub_867420; 1. Provided by chunk 77.
    virtual int Clear();                                                    // 3
    // CShopApp::vf04 (0x867470): +0C through sub_867CE0; 1. Provided by chunk 77.
    virtual int Slot04();                                                   // 4
    // CShopApp::vf05 (0x867480, three arguments; the price check of the goods). Provided by
    // chunk 119.
    virtual WORD Slot05(void* pArg1, WORD* pwArg2, int nArg3);              // 5

public:
    void*   m_p04;      // +04 (set by Initialize)
    void*   m_p08;      // +08 (set by Initialize)
    void*   m_p0C;      // +0C (released by slot 4 through sub_867CE0; type of chunk 77)
};

C_ASSERT(sizeof(CShopApp) == 0x10);
