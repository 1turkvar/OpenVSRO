#include "CNIFPopup.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115E2E0 (registered at 0xD64F50): "CNIFPopup", sizeof 0x7A8, base CNIFStretchWnd.
SGWndRuntimeClass g_CNIFPopupRuntimeClass("CNIFPopup", CNIFPopup::CreateObject, CNIFPopup::DestroyObject,
                                          &g_CNIFStretchWndRuntimeClass, sizeof(CNIFPopup), 0);

// 0xE15EC0: the CNIFPopup message map {base map 0xE15F38 (CNIFWnd's), entries 0x115E300 (filled by a
// dynamic initializer)}; the dispatcher is CObjChild::DispatchMessageToHandlers (0xB92790).
extern BYTE g_CNIFPopupMessageMap_E15EC0;

// (inlined into 0x49BCC0)
CNIFPopup::CNIFPopup()   // : CNIFStretchWnd() (0x498E20)
{
    m_bDispatching = FALSE;
}

// (the scalar deleting destructor 0x49BDB0 runs ~CNIFStretchWnd 0x498FD0 directly)
CNIFPopup::~CNIFPopup()
{
}

// 0x49BCC0
CNIFPopup* CNIFPopup::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFPopup));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFPopup();
}

// 0x49BD50
void CNIFPopup::DestroyObject(CNIFPopup* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFPopup();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x49BCA0)
void* CNIFPopup::GetClassMetadataAddress()
{
    return &g_CNIFPopupRuntimeClass;
}

// slot 1 (0x49BCB0): the dword at record+0x0C (0x115E2EC).
int CNIFPopup::GetClassMetadataValue()
{
    return (int)g_CNIFPopupRuntimeClass.pParent;
}

// slot 3 (0x49BD70)
void* CNIFPopup::GetSharedDispatchMetadata()
{
    return &g_CNIFPopupMessageMap_E15EC0;
}

// slot 10 (0x49BDD0)
char CNIFPopup::OnCreate(int /*nParam*/)
{
    SetCapture();
    return 1;
}

// slot 12 (0x49BE10)
void CNIFPopup::UpdateChildrenAndOrder()
{
    if ( IsCapture() || HasCaptureInChildren() )
        return;
    SetCapture();
}

// slot 17 (0x49BDE0)
char CNIFPopup::DispatchInputTree(MSG* pMsg)
{
    if ( !m_bDispatching )
    {
        m_bDispatching = TRUE;
        CGWndBase::DispatchInputTree(pMsg);
        m_bDispatching = FALSE;
    }
    return 1;
}
