#pragma once

#include <windows.h>    // BYTE, C_ASSERT
#include <stddef.h>     // offsetof

class CSOPackageItem;

// SIFInventoryView: the CIFInventory fields (CIFInventory, sizeof 0x3F0, base CIFWnd, is unported) the
// ported code reads: the gold, and the field the package slots write: the package a Ctrl + click buys (CIFSlotWithHelpForPackage::StubReturnZero29
// 0x68A6C0; also written by CIFInventory 0x6B2570). Retire when CIFInventory is ported.
struct SIFInventoryView
{
    BYTE            reserved_000[0x378];   // +0x000 .. +0x377 the window (CIFWnd base and own members)
    __int64         n64Gold;               // +0x378 the gold shown (CNIFStallNetwork::UpdateGold reads it)
    BYTE            reserved_380[0x54];    // +0x380 .. +0x3D3
    CSOPackageItem* pPurchasePackage;      // +0x3D4 (ctor 0)
};

C_ASSERT(offsetof(SIFInventoryView, n64Gold) == 0x378);
C_ASSERT(offsetof(SIFInventoryView, pPurchasePackage) == 0x3D4);
