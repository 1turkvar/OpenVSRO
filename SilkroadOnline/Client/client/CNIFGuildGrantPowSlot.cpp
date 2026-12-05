#include "CNIFGuildGrantPowSlot.h"
#include "CNIFCheckBox.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE86B0 (registered at 0xD67960): "CNIFGuildGrantPowSlot", sizeof 0x510, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFGuildGrantPowSlotRuntimeClass("CNIFGuildGrantPowSlot",
                                                      CNIFGuildGrantPowSlot::CreateObject,
                                                      CNIFGuildGrantPowSlot::DestroyObject,
                                                      &g_CNIFBarWndRuntimeClass,
                                                      sizeof(CNIFGuildGrantPowSlot), 0);

// 0xD91A1C: the CNIFGuildGrantPowSlot message map, walked by the unported dispatcher.
extern BYTE g_CNIFGuildGrantPowSlotMessageMap_D91A1C;

// --- foreign (unported): CNIFGuildGrantPow, the row's parent ---
class CNIFGuildGrantPow;
// Take pSlot as one of the window's rows.
extern void (__thiscall* CNIFGuildGrantPow_RegisterSlot)(CNIFGuildGrantPow* pWnd,
                                                         CNIFGuildGrantPowSlot* pSlot);          // 0x5AD140
// The number of rows whose third right is checked.
extern BYTE (__thiscall* CNIFGuildGrantPow_CountCheckedEntries)(CNIFGuildGrantPow* pWnd);        // 0x5ABF90
// Show the counter text of the third right.
extern void (__thiscall* CNIFGuildGrantPow_ShowPageCounterText)(CNIFGuildGrantPow* pWnd, BYTE byCount); // 0x5AB0F0
// Store the rights word dwRights of member dwMemberId.
extern void (__thiscall* CNIFGuildGrantPow_SetStoredFlagsForId)(CNIFGuildGrantPow* pWnd, DWORD dwMemberId,
                                                                DWORD dwRights);                 // 0x5AC0E0

namespace
{
    // The parent window (CNIFGuildGrantPow is unported, so the pointer is only passed on).
    CNIFGuildGrantPow* GrantPowWnd(CGWnd* pParent)
    {
        return reinterpret_cast<CNIFGuildGrantPow*>(pParent);
    }
}

// 0x5A9B60
CNIFGuildGrantPowSlot::CNIFGuildGrantPowSlot()   // : CNIFBarWnd() (0x472480)
    : m_bEditable(0),
      m_dwMemberId(0),
      m_pdwRights(&m_dwRights),
      m_pControl68(NULL)
{
    for ( int i = 0; i < 5; ++i )
        m_apRight[i] = NULL;
}

// 0x5A9BD0: nothing of its own; then ~CNIFBarWnd (0x472540).
CNIFGuildGrantPowSlot::~CNIFGuildGrantPowSlot()
{
}

// 0x5AA230
CNIFGuildGrantPowSlot* CNIFGuildGrantPowSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGuildGrantPowSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGuildGrantPowSlot();
}

// 0x5A9A80
void CNIFGuildGrantPowSlot::DestroyObject(CNIFGuildGrantPowSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGuildGrantPowSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5A9BC0)
void* CNIFGuildGrantPowSlot::GetClassMetadataAddress()
{
    return &g_CNIFGuildGrantPowSlotRuntimeClass;
}

// slot 1 (0x5AA220): the dword at record+0x0C (0xEE86BC).
int CNIFGuildGrantPowSlot::GetClassMetadataValue()
{
    return (int)g_CNIFGuildGrantPowSlotRuntimeClass.pParent;
}

// slot 3 (0x5A9B50)
void* CNIFGuildGrantPowSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFGuildGrantPowSlotMessageMap_D91A1C;
}

// 0x5AD290
int CNIFGuildGrantPowSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pName      = static_cast<CNIFWnd*>(FindChildById(CONTROL_NAME));
    m_pControl68 = static_cast<CNIFWnd*>(FindChildById(CONTROL_68));
    for ( int i = 0; i < 5; ++i )
        m_apRight[i] = static_cast<CNIFCheckBox*>(FindChildById(CONTROL_RIGHT1 + i));
    CNIFGuildGrantPow_RegisterSlot(GrantPowWnd(GetParent()), this);
    return 0;
}

void CNIFGuildGrantPowSlot::UpdateRightBit(const CNIFCheckBox* pBox, DWORD dwBit)
{
    if ( pBox->IsChecked() )
        *m_pdwRights |= dwBit;
    else
        *m_pdwRights &= ~dwBit;
}

// 0x5AC490: the third right is refused (the box unchecked again, nothing stored) when more than 12
// rows already hold it; otherwise the counter text is refreshed with the count taken before the
// change.
void CNIFGuildGrantPowSlot::OnCheckBoxClicked()
{
    const int nControlId = CGWnd::GetMessageSenderControlId();
    if ( !m_bEditable )
    {
        CNIFCheckBox* pBox = static_cast<CNIFCheckBox*>(FindChildById(nControlId));
        pBox->SetChecked(pBox->IsChecked() ? 0 : 1);
        return;
    }

    switch ( nControlId )
    {
    case CONTROL_RIGHT1: UpdateRightBit(m_apRight[0], 0x01); break;
    case CONTROL_RIGHT2: UpdateRightBit(m_apRight[1], 0x02); break;
    case CONTROL_RIGHT3:
    {
        const BYTE byCount = CNIFGuildGrantPow_CountCheckedEntries(GrantPowWnd(GetParent()));
        if ( byCount > MAX_RIGHT3_HOLDERS && m_apRight[2]->IsChecked() )
        {
            m_apRight[2]->SetChecked(0);
            return;
        }
        UpdateRightBit(m_apRight[2], 0x04);
        CNIFGuildGrantPow_ShowPageCounterText(GrantPowWnd(GetParent()), byCount);
        break;
    }
    case CONTROL_RIGHT4: UpdateRightBit(m_apRight[3], 0x08); break;
    case CONTROL_RIGHT5: UpdateRightBit(m_apRight[4], 0x10); break;
    default:             break;
    }
    CNIFGuildGrantPow_SetStoredFlagsForId(GrantPowWnd(GetParent()), m_dwMemberId, *m_pdwRights);
}
