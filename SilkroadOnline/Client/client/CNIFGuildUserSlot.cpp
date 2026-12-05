#include "CNIFGuildUserSlot.h"
#include "CNIFStatic.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8770 (registered at 0xD67F60): "CNIFGuildUserSlot", sizeof 0x504, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFGuildUserSlotRuntimeClass("CNIFGuildUserSlot", CNIFGuildUserSlot::CreateObject,
                                                  CNIFGuildUserSlot::DestroyObject, &g_CNIFBarWndRuntimeClass,
                                                  sizeof(CNIFGuildUserSlot), 0);

// 0xD92358: the CNIFGuildUserSlot message map (base CNIFWnd's 0xE15F38, entries 0xEB2968): one handler,
// OnBindControls (0x5B9870), stored by the dynamic initializer 0xD67F70; the dispatcher is
// CObjChild::DispatchMessageToHandlers (0xB92790).
extern BYTE g_CNIFGuildUserSlotMessageMap_D92358;

// --- foreign (unported): CNIFGuildWnd, the row's grandparent ---
// Select the member dwMemberId (each user slot is told the new selection).
extern void (__thiscall* CNIFGuildWnd_SelectGuildUser)(CGWnd* pGuildWnd, DWORD dwMemberId);          // 0x5B86C0
// Take pSlot as one of the member list's rows.
extern void (__thiscall* CNIFGuildWnd_RegisterUserSlot)(CGWnd* pGuildWnd, CNIFGuildUserSlot* pSlot);  // 0x5B9760

namespace
{
    // The controls of the six columns, in m_apColumn order; column 1 (control 231) stays visible.
    const int kColumnControl[CNIFGuildUserSlot::COLUMN_COUNT] = { 64, 231, 68, 69, 70, 71 };
    const int kAlwaysVisibleColumn = 1;
}

// 0x5B3D70
CNIFGuildUserSlot::CNIFGuildUserSlot()   // : CNIFBarWnd() (0x472480)
    : m_dwMemberId(0)
    , m_dwValue4E8(0)
{
    // m_apColumn is set by OnBindControls.
}

// (0x5B3DB0; scalar deleting 0x5B4660, CNIFTextBoard thunk 0x5B4480)
CNIFGuildUserSlot::~CNIFGuildUserSlot()
{
    // ~CNIFBarWnd (0x472540) - implicit.
}

// 0x5B44B0
CNIFGuildUserSlot* CNIFGuildUserSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGuildUserSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGuildUserSlot();
}

// 0x5B3AC0
void CNIFGuildUserSlot::DestroyObject(CNIFGuildUserSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGuildUserSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5B3DA0)
void* CNIFGuildUserSlot::GetClassMetadataAddress()
{
    return &g_CNIFGuildUserSlotRuntimeClass;
}

// slot 1 (0x5B44A0): the dword at record+0x0C.
int CNIFGuildUserSlot::GetClassMetadataValue()
{
    return (int)g_CNIFGuildUserSlotRuntimeClass.pParent;
}

// slot 3 (0x5B3D60)
void* CNIFGuildUserSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFGuildUserSlotMessageMap_D92358;
}

// slot 17 (0x5B8790)
char CNIFGuildUserSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN && m_dwMemberId )
        CNIFGuildWnd_SelectGuildUser(GetParent()->GetParent(), m_dwMemberId);
    return 1;
}

// 0x5B9870
int CNIFGuildUserSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    for ( int nColumn = 0; nColumn < COLUMN_COUNT; ++nColumn )
        m_apColumn[nColumn] = static_cast<CNIFStatic*>(FindChildById(kColumnControl[nColumn]));
    for ( int nColumn = 0; nColumn < COLUMN_COUNT; ++nColumn )
    {
        if ( nColumn != kAlwaysVisibleColumn )
            m_apColumn[nColumn]->SetVisible(0);
    }
    CNIFGuildWnd_RegisterUserSlot(GetParent()->GetParent(), this);
    return 0;
}
