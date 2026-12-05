#include "CNIFVideoOptionSlot.h"
#include "CNIFComboBox.h"
#include "SVideoOptionEntry.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EEB158: "CNIFVideoOptionSlot", sizeof 0x358, base CNIFSlot (registered at 0xD6E4A0).
SGWndRuntimeClass g_CNIFVideoOptionSlotRuntimeClass("CNIFVideoOptionSlot", CNIFVideoOptionSlot::CreateObject,
                                                    CNIFVideoOptionSlot::DestroyObject, &g_CNIFSlotRuntimeClass,
                                                    sizeof(CNIFVideoOptionSlot), 0);

// 0xDAC5D4: the CNIFVideoOptionSlot message map, walked by the unported dispatcher.
extern BYTE g_CNIFVideoOptionSlotMessageMap_DAC5D4;

// --- unported callees: CNIFOption (the option window, the row's grandparent) ---
class CNIFOption;
// Take pSlot as one of the graphics page's rows.
extern void (__thiscall* CNIFOption_AddGraphicsOptionSlot)(CNIFOption* pOption, CNIFVideoOptionSlot* pSlot);   // 0x5FEB50
// Apply the graphics preset nPreset to every setting.
extern void (__thiscall* CNIFOption_SelectGraphicsPreset)(CNIFOption* pOption, int nPreset);                    // 0x5FB620
// A single setting changed: the preset turns custom.
extern void (__thiscall* CNIFOption_UpdateCustomGraphicsPreset)(CNIFOption* pOption);                           // 0x5FB820

namespace
{
    // The background of the combo box's drop-down list.
    const DWORD kComboDropDownColor = 0xB4000000;

    CNIFOption* GetOptionWnd(CGWnd* pSlot)
    {
        return reinterpret_cast<CNIFOption*>(pSlot->GetParent()->GetParent());
    }
}

// 0x6F6BE0
CNIFVideoOptionSlot::CNIFVideoOptionSlot()   // : CNIFSlot() (0x47F770)
    : m_pEntry(NULL)
{
    // m_pCombo is set by OnBindControls.
}

// 0x6F6C20: ~CNIFSlot (0x47F7C0).
CNIFVideoOptionSlot::~CNIFVideoOptionSlot()
{
}

// 0x6F6E70
CNIFVideoOptionSlot* CNIFVideoOptionSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFVideoOptionSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFVideoOptionSlot();
}

// 0x6F6B90
void CNIFVideoOptionSlot::DestroyObject(CNIFVideoOptionSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFVideoOptionSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6F6C10)
void* CNIFVideoOptionSlot::GetClassMetadataAddress()
{
    return &g_CNIFVideoOptionSlotRuntimeClass;
}

// slot 1 (0x6F6E60): the dword at record+0x0C (0xEEB164).
int CNIFVideoOptionSlot::GetClassMetadataValue()
{
    return (int)g_CNIFVideoOptionSlotRuntimeClass.pParent;
}

// slot 3 (0x6F6BD0)
void* CNIFVideoOptionSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFVideoOptionSlotMessageMap_DAC5D4;
}

// slot 10 (0x6F6C40)
char CNIFVideoOptionSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// 0x6F6C50
int CNIFVideoOptionSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    SetVisible(0);
    SetStyle(CNIFWnd::STYLE_TOOLTIP);
    RequestTailReorder();
    m_pCombo = static_cast<CNIFComboBox*>(FindChildById(CONTROL_COMBO));
    m_pCombo->SetMaxVisibleItems(COMBO_VISIBLE_ROWS);
    m_pCombo->SetLayoutValue1(1);
    CNIFOption_AddGraphicsOptionSlot(GetOptionWnd(this), this);
    return 0;
}

// 0x6F6CC0
void CNIFVideoOptionSlot::OnSelectionChanged(int /*nArg1*/, int /*nArg2*/)
{
    const int nSelection = m_pCombo->GetSelection();   // 0x487470 (inline)
    if ( nSelection == -1 )
    {
        m_pCombo->SetCurrentSelection(0);
        return;
    }
    m_pEntry->bySelection = (BYTE)nSelection;
    CNIFOption* pOption = GetOptionWnd(this);
    if ( m_pEntry->dwKind == KIND_SETTING )
        CNIFOption_UpdateCustomGraphicsPreset(pOption);
    else if ( m_pEntry->dwKind == KIND_PRESET )
        CNIFOption_SelectGraphicsPreset(pOption, nSelection);
}

// 0x6F6D30
void CNIFVideoOptionSlot::RefreshSelection()
{
    if ( m_pEntry )
        static_cast<CNIFComboBox*>(FindChildById(CONTROL_COMBO))->SetSelection(m_pEntry->bySelection);
}

// 0x6F7040
void CNIFVideoOptionSlot::SetOptionData(SVideoOptionEntry* pEntry)
{
    m_pEntry = pEntry;
    if ( !pEntry )
    {
        SetVisible(0);
        return;
    }
    static_cast<CNIFWnd*>(FindChildById(CONTROL_LABEL))->SetText(pEntry->strName.c_str());
    SetVisible(1);
    SetTooltipText(&pEntry->strTooltip);
    CNIFComboBox* pCombo = static_cast<CNIFComboBox*>(FindChildById(CONTROL_COMBO));
    pCombo->ClearItems();
    for ( size_t i = 0; i < pEntry->vecChoices.size(); ++i )
    {
        const LWString strChoice(pEntry->vecChoices.at(i));
        pCombo->AppendItem(strChoice.c_str());
    }
    pCombo->SetMaxVisibleItems((int)pEntry->vecChoices.size());
    pCombo->SetDropDownColor(kComboDropDownColor);
    pCombo->SetSelection(pEntry->bySelection);
}
