#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFStretchWnd.h"

struct SGWndRuntimeClass;

// CNIFPopup (RTTI .?AVCNIFPopup@@, sriflib): a framed pop-up window that keeps the mouse capture
// while it is open (OnCreate takes it, every update takes it back unless the popup or one of its
// children holds it) and remembers the window that opened it. A CNIFStretchWnd (frame) with two own
// fields; sizeof 0x7A8 (the factory CreateObject 0x49BCC0 allocates 1960 bytes). Base of
// CNIFPopupListCtrl (the drop-down list of CNIFComboBox). Runtime-class record 0x115E2E0 (registered
// at 0xD64F50).
//
// Primary vtable 0xE197EC (51 slots, CNIFWnd's layout); overrides:
//   0 0x49BCA0 GetClassMetadataAddress   1 0x49BCB0 GetClassMetadataValue   2 0x49BDB0 ~CNIFPopup
//   3 0x49BD70 GetSharedDispatchMetadata 10 0x49BDD0 OnCreate   12 0x49BE10 UpdateChildrenAndOrder
//  17 0x49BDE0 DispatchInputTree
// Secondary (CNIFTextBoard, 0xE198BC): only slot 0 0x49BE50 (dtor thunk).
class CNIFPopup : public CNIFStretchWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x49BCA0): the CNIFPopup runtime-class record (0x115E2E0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x49BCB0): the record's +0x0C dword (0x115E2EC, its base-class link).
    virtual int GetClassMetadataValue();
    // slot 2: the destructor is CNIFStretchWnd's (scalar deleting 0x49BDB0 frees through MemCacheFree).
    virtual ~CNIFPopup();
    // slot 3 (0x49BD70): the CNIFPopup message map (0xE15EC0).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x49BDD0): take the mouse capture. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x49BE10): take the mouse capture back unless this window or a descendant holds it.
    virtual void UpdateChildrenAndOrder();
    // slot 17 (0x49BDE0): CGWndBase's input routing, not re-entered while it runs. AL=1.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // (inlined into 0x49BCC0): CNIFStretchWnd(), not dispatching.
    CNIFPopup();

    // 0x49BCC0: factory create entry of the runtime-class record: MemCacheAlloc(0x7A8) + ctor; NULL
    // when the allocation fails.
    static CNIFPopup* CreateObject();
    // 0x49BD50: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFPopup* pObject);

    // 0x49BE40 (dead in the original): the window id of the opener.
    void SetOwnerWindowId(DWORD dwWindowId) { m_dwOwnerWindowId = dwWindowId; }
    DWORD GetOwnerWindowId() const { return m_dwOwnerWindowId; }

public:
    DWORD   m_dwOwnerWindowId;   // +0x7A0 window id (CGWnd::GetWindowId) of the window that opened it
                                 //        (not initialised by the constructor)
    BOOL    m_bDispatching;      // +0x7A4 DispatchInputTree is running
};
C_ASSERT(sizeof(CNIFPopup) == 0x7A8);
C_ASSERT(offsetof(CNIFPopup, m_dwOwnerWindowId) == 0x7A0);
C_ASSERT(offsetof(CNIFPopup, m_bDispatching)    == 0x7A4);

extern SGWndRuntimeClass g_CNIFPopupRuntimeClass;   // 0x0115E2E0
