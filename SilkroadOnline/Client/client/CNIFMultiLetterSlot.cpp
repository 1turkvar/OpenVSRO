#include "CNIFMultiLetterSlot.h"
#include "CNIFCheckBox.h"
#include "CNIFStatic.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (0xEEDF08)
#include "Data/CCharacterData.h"                // CCharacterData::GetRecord (country)
#include "SAllianceGuildView.h"
#include "SCharDependentDataView.h"             // g_charDependentDataView (0xEEEBD8)
#include "SGuildMemberView.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE88D0 (registered at 0xD68760): "CNIFMultiLetterSlot", sizeof 0x4F4, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFMultiLetterSlotRuntimeClass("CNIFMultiLetterSlot", CNIFMultiLetterSlot::CreateObject,
                                                    CNIFMultiLetterSlot::DestroyObject,
                                                    &g_CNIFBarWndRuntimeClass, sizeof(CNIFMultiLetterSlot), 0);

// 0xD9424C: the CNIFMultiLetterSlot message map (base CNIFWnd's 0xE15F38, entries 0xEB3300): two
// handlers, OnBindControls (0x5CC020) and OnCheckToggled (0x5CB680), stored by the dynamic initializer
// 0xD68770; the dispatcher is CObjChild::DispatchMessageToHandlers (0xB92790).
extern BYTE g_CNIFMultiLetterSlotMessageMap_D9424C;

// --- foreign (unported) ---
// CCharacterDependentData::FindAllianceGuild: the alliance guild record of an id.
extern SAllianceGuildView* (__thiscall* CCharacterDependentData_FindAllianceGuild)(SCharDependentDataView* pData,
                                                                                   DWORD dwGuildId); // 0x996E70
// CCharacterDependentData::FindGuildMember: the guild member record of an id.
extern SGuildMemberView* (__thiscall* CCharacterDependentData_FindGuildMember)(SCharDependentDataView* pData,
                                                                               DWORD dwMemberId);    // 0x996040
// CNIFMultiLetter (the row's parent): the recipient dwRecipientId is (de)selected.
extern void (__thiscall* CNIFMultiLetter_SetRecipientSelected)(CGWnd* pWnd, DWORD dwRecipientId,
                                                               int bSelected);                        // 0x5CB540
// CNIFMultiLetter: take pSlot as one of the recipient rows (index name BuildEntryIdVector).
extern void (__thiscall* CNIFMultiLetter_RegisterSlot)(CGWnd* pWnd, CNIFMultiLetterSlot* pSlot);      // 0x5CBF10
// The kindred (country) icon of a character: "interface\..." picture name (bSmall: the small icon).
extern LString GetKindredIconPath(BYTE byCountry, int bSmall);                                      // 0x98CAA0

namespace
{
    enum
    {
        CONTROL_CHECK        = 75,
        CONTROL_KINDRED_ICON = 76,
        CONTROL_NAME         = 341,
    };
}

// 0x5C9100
CNIFMultiLetterSlot::CNIFMultiLetterSlot()   // : CNIFBarWnd() (0x472480)
    : m_dwRecipientId(0)
{
    // m_pCheck / m_pKindredIcon / m_pName are set by OnBindControls.
}

// 0x5C9140 (scalar deleting 0x5C9610, CNIFTextBoard thunk 0x5C9580)
CNIFMultiLetterSlot::~CNIFMultiLetterSlot()
{
    // ~CNIFBarWnd (0x472540) - implicit.
}

// 0x5C95A0
CNIFMultiLetterSlot* CNIFMultiLetterSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFMultiLetterSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFMultiLetterSlot();
}

// 0x5C9050
void CNIFMultiLetterSlot::DestroyObject(CNIFMultiLetterSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFMultiLetterSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5C9130)
void* CNIFMultiLetterSlot::GetClassMetadataAddress()
{
    return &g_CNIFMultiLetterSlotRuntimeClass;
}

// slot 1 (0x5C9590): the dword at record+0x0C.
int CNIFMultiLetterSlot::GetClassMetadataValue()
{
    return (int)g_CNIFMultiLetterSlotRuntimeClass.pParent;
}

// slot 3 (0x5C90F0)
void* CNIFMultiLetterSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFMultiLetterSlotMessageMap_D9424C;
}

// 0x5CC020
int CNIFMultiLetterSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pCheck       = static_cast<CNIFCheckBox*>(FindChildById(CONTROL_CHECK));
    m_pKindredIcon = static_cast<CNIFStatic*>(FindChildById(CONTROL_KINDRED_ICON));
    m_pName        = static_cast<CNIFStatic*>(FindChildById(CONTROL_NAME));
    m_pCheck->SetVisible(0);
    m_pKindredIcon->SetVisible(0);
    m_pName->SetVisible(0);
    CNIFMultiLetter_RegisterSlot(GetParent(), this);
    return 0;
}

// 0x5CB680
void CNIFMultiLetterSlot::OnCheckToggled()
{
    CNIFMultiLetter_SetRecipientSelected(GetParent(), m_dwRecipientId, m_pCheck->IsChecked() ? 1 : 0);
}

// 0x5C9890
void CNIFMultiLetterSlot::SetAllianceGuild(DWORD dwGuildId, unsigned char bChecked)
{
    m_dwRecipientId = dwGuildId;
    m_pKindredIcon->SetVisible(0);
    if ( !dwGuildId )
    {
        m_pCheck->SetVisible(0);
        m_pName->SetVisible(0);
        return;
    }

    const SAllianceGuildView* pGuild =
        CCharacterDependentData_FindAllianceGuild(&g_charDependentDataView, dwGuildId);
    m_pName->SetText(pGuild->strName.c_str());
    m_pCheck->SetChecked(bChecked);
    m_pCheck->SetVisible(1);
    m_pName->SetVisible(1);
}

// 0x5CA320
void CNIFMultiLetterSlot::SetGuildMember(DWORD dwMemberId, unsigned char bChecked)
{
    m_dwRecipientId = dwMemberId;
    if ( !dwMemberId )
    {
        m_pCheck->SetVisible(0);
        m_pKindredIcon->SetVisible(0);
        m_pName->SetVisible(0);
        return;
    }

    const SGuildMemberView* pMember = CCharacterDependentData_FindGuildMember(&g_charDependentDataView, dwMemberId);
    LString strKindredIcon;
    CCharacterData* pCharacter = g_GlobalDataManager.FindCharacterDataOnDemand(pMember->dwRefObjId);
    if ( pCharacter )
        strKindredIcon = GetKindredIconPath(pCharacter->GetRecord()->byCountry, 1);

    m_pName->SetText(pMember->strName.c_str());
    m_pCheck->SetChecked(bChecked);
    m_pKindredIcon->SetPrimaryTextureName(strKindredIcon, 0, 0);
    m_pCheck->SetVisible(1);
    m_pKindredIcon->SetVisible(1);
    m_pName->SetVisible(1);
}
