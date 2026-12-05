#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "CCObjCharacter.h"

class CIFWnd;

// SEquipmentWndView: the field of the unported CIFEquipment (the main popup's second panel,
// CIFMainPopup 0x6A1D50) the equip handlers of CNetProcessIn use: the preview model of the local
// character shown in the window. Replace with the real CIFEquipment header once it is ported.
// Never constructed (a view of a live window).
struct SEquipmentWndView
{
    BYTE            reserved_000[0x36C];   // +0x000 CIFWnd and the window's own fields
    CCObjCharacter  previewModel;          // +0x36C the local character's preview model

    static SEquipmentWndView* From(CIFWnd* pEquipment) { return reinterpret_cast<SEquipmentWndView*>(pEquipment); }

private:
    SEquipmentWndView();   // a view only
};
C_ASSERT(offsetof(SEquipmentWndView, previewModel) == 0x36C);
