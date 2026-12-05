#include "CIFFortressMakeItemWndSlot.h"
#include "CIFButton.h"                          // SetEnabled
#include "CSOItem.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetItemData
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CItemData.h"                     // SItemRecord
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- the icon slot (CIFSlotWithHelp, unported) ---
// 0x6871D0: show the slot object pItem.
extern void (__thiscall* CIFSlotWithHelp_SetSlotObject)(CIFWnd* pSlot, CSOItem* pItem);              // 0x6871D0
// 0x6666F0 (inline setter of +0x36C, read back by GetSlotWindowKind 0x666700): the slot window kind.
extern void (__thiscall* CIFSlotWithHelp_SetSlotWindowKind)(CIFWnd* pSlot, DWORD dwKind);            // 0x6666F0

// --- runtime-class record ---
// 0x00EEBD78 (registered at 0xD70850): "CIFFortressMakeItemWndSlot", sizeof 0x478, base CIFSlot.
SGWndRuntimeClass g_CIFFortressMakeItemWndSlotRuntimeClass("CIFFortressMakeItemWndSlot",
                                                           CIFFortressMakeItemWndSlot::CreateObject,
                                                           CIFFortressMakeItemWndSlot::DestroyObject,
                                                           &g_CIFSlotRuntimeClass,
                                                           sizeof(CIFFortressMakeItemWndSlot), 0);

// 0xDB66E0: the CIFFortressMakeItemWndSlot message map (filled by a dynamic initializer, walked by
// CObjChild::DispatchMessageToHandlers 0xB92790; its entries were not read for this port).
extern BYTE g_CIFFortressMakeItemWndSlotMessageMap_DB66E0;

namespace
{
    const char* const s_szLayout     = "resinfo\\iffortressmakeitemwndslot.txt";
    const DWORD       SLOT_KIND_ITEM = 0x130;   // the icon slot's window kind
}

// 0x75BD10
CIFFortressMakeItemWndSlot::CIFFortressMakeItemWndSlot()   // : CIFSlot() (0x64D490), m_request (0x565EC0)
{
    m_dwRefItemId = 0;
    m_pName       = NULL;
    m_pIconSlot   = NULL;
    m_pExtraA     = NULL;
    m_pExtraB     = NULL;
    m_pMakeButton = NULL;
    m_dw384       = 0;
    void* pMemory = MemCacheAlloc(sizeof(CSOItem));
    m_pItem = pMemory ? new (pMemory) CSOItem : NULL;
}

// 0x75BC40 (scalar deleting 0x75BCF0, CTextBoard thunk 0x75BCD0)
CIFFortressMakeItemWndSlot::~CIFFortressMakeItemWndSlot()
{
    if ( m_pItem )
    {
        // The deleting destructor (slot 2, flags 1): ~CSOItem, then MemCacheFree.
        m_pItem->~CSOItem();
        MemCacheFree(m_pItem);
    }
    // m_request (0x565C70), then ~CIFSlot (0x64D4C0) - implicit.
}

// 0x75BDF0
CIFFortressMakeItemWndSlot* CIFFortressMakeItemWndSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFFortressMakeItemWndSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFFortressMakeItemWndSlot();
}

// 0x75B880
void CIFFortressMakeItemWndSlot::DestroyObject(CIFFortressMakeItemWndSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFFortressMakeItemWndSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x75BCC0)
void* CIFFortressMakeItemWndSlot::GetClassMetadataAddress()
{
    return &g_CIFFortressMakeItemWndSlotRuntimeClass;
}

// slot 1 (0x75BCE0): the dword at record+0x0C (0xEEBD84).
int CIFFortressMakeItemWndSlot::GetClassMetadataValue()
{
    return (int)g_CIFFortressMakeItemWndSlotRuntimeClass.pParent;
}

// slot 3 (0x75B8B0)
void* CIFFortressMakeItemWndSlot::GetSharedDispatchMetadata()
{
    return &g_CIFFortressMakeItemWndSlotMessageMap_DB66E0;
}

// slot 10 (0x75BB60)
char CIFFortressMakeItemWndSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pIconSlot   = m_resource.FindValueByKey(CONTROL_ICON, true);
    m_pName       = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pMakeButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_MAKE, true));
    m_pExtraA     = m_resource.FindValueByKey(CONTROL_EXTRA_A, true);
    m_pExtraB     = m_resource.FindValueByKey(CONTROL_EXTRA_B, true);
    if ( m_pMakeButton )
        m_pMakeButton->SetVisible(0);
    if ( m_pExtraA )
        m_pExtraA->SetVisible(0);
    if ( m_pExtraB )
        m_pExtraB->SetVisible(0);
    return 1;
}

// 0x75B900
void CIFFortressMakeItemWndSlot::SetMakeButtonEnabled(bool bEnabled)
{
    m_pMakeButton->SetEnabled(bEnabled);
}

// 0x75BA30
char CIFFortressMakeItemWndSlot::SetItem(DWORD dwRefItemId)
{
    m_dwRefItemId = dwRefItemId;
    if ( !m_pName )
        return 1;

    SItemRecord* pRecord = g_GlobalDataManager.GetItemData(dwRefItemId);
    m_pName->SetText(g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());

    m_pItem->SetRefItemId(pRecord->dwID);
    m_pItem->AddObjectFlags(CSObject::OBJECT_FLAG_ITEM);
    m_pItem->ApplyAllStatRolls(pRecord->wTypeBits);
    m_pItem->SetDurability(m_pItem->GetStats()->nDurability);
    CIFSlotWithHelp_SetSlotObject(m_pIconSlot, m_pItem);

    m_pIconSlot->SetPrimaryTextureName(pRecord->strAssocFileIcon, 0, 0);
    CIFSlotWithHelp_SetSlotWindowKind(m_pIconSlot, SLOT_KIND_ITEM);
    m_pIconSlot->SetFlag64(0);
    if ( m_pMakeButton )
        m_pMakeButton->SetVisible(1);
    return 1;
}
