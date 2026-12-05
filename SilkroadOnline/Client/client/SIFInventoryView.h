#pragma once

#include <windows.h>    // BYTE, C_ASSERT
#include <stddef.h>     // offsetof

class CSOPackageItem;

// SIFInventoryView: the one CIFInventory field (CIFInventory, sizeof 0x3F0, base CIFWnd, is unported)
// the package slots write: the package a Ctrl + click buys (CIFSlotWithHelpForPackage::StubReturnZero29
// 0x68A6C0; also written by CIFInventory 0x6B2570). Retire when CIFInventory is ported.
struct SIFInventoryView
{
    BYTE            reserved_000[0x3D4];   // +0x000 .. +0x3D3 the window (CIFWnd base and own members)
    CSOPackageItem* pPurchasePackage;      // +0x3D4 (ctor 0)
};

C_ASSERT(offsetof(SIFInventoryView, pPurchasePackage) == 0x3D4);
