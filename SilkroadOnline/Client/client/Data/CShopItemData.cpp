#include "client/Data/CShopItemData.h"

#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc
#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW
#include "client/CSOItem.h"
#include "client/Data/RefShopLookups.h"         // g_GlobalDataManager.GetItemData

// --- CSOItem (unported class): the entry points the shop item needs -------------------------------
extern CSOItem* (__thiscall* CSOItem_Construct)(CSOItem* pItem);                                // 0x8BEF90
extern void (__thiscall* CSOItem_ScalarDeletingDestructor)(CSOItem* pItem, unsigned int nFlags); // 0x5D2CB0 (vtable slot 2)
// 0x8BE220 (index ApplyAllStatRolls): the twelve 5-bit stat rolls of the item for its TypeID word.
extern void (__thiscall* CSOItem_ApplyAllStatRolls)(CSOItem* pItem, int nTypeBits);

namespace
{
    // The plain columns after the ones the record keeps (read and dropped).
    const int SHOPITEM_DROPPED_COLUMNS = 7;
}

// 0x95EE40
CShopItemData::CShopItemData()
{
    void* pMemory = MemCacheAlloc(sizeof(CSOItem));
    m_pItem = pMemory ? CSOItem_Construct(static_cast<CSOItem*>(pMemory)) : NULL;
}

// 0x95EEB0
CShopItemData::~CShopItemData()
{
    if (m_pItem)
    {
        CSOItem_ScalarDeletingDestructor(m_pItem, 1);
        m_pItem = NULL;
    }
}

// 0x95EEE0
DWORD CShopItemData::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* /*pSeparators*/)
{
    m_Data.nTabID      = pLine->ReadInt(NULL, true);
    m_Data.dwRefItemID = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 5; ++i)
        m_Data.anValue08[i] = pLine->ReadInt(NULL, true);
    m_Data.nOptLevel   = pLine->ReadInt(NULL, true);
    for (int i = 0; i < SHOPITEM_DROPPED_COLUMNS; ++i)
        pLine->ReadInt(NULL, true);
    return m_Data.dwRefItemID;
}

// 0x95EF90. The record of an unknown item is dereferenced (GetItemData asserts and returns NULL);
// the second lookup is the item's own (inlined 0x8BA440, NULL for item 0).
void CShopItemData::InitializeItem()
{
    if (!m_pItem)
        return;
    m_pItem->dwRefItemId = m_Data.dwRefItemID;
    m_pItem->byOptLevel  = (BYTE)m_Data.nOptLevel;
    CSOItem_ApplyAllStatRolls(m_pItem, g_GlobalDataManager.GetItemData(m_Data.dwRefItemID)->wTypeBits);
    SItemRecord* pRecord = m_pItem->dwRefItemId ? g_GlobalDataManager.GetItemData(m_pItem->dwRefItemId) : NULL;
    m_pItem->dwMaxStack  = pRecord->dwExt1C0;
    m_pItem->byShopItem  = 1;
}
