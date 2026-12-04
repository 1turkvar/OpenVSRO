#include "client/Data/CRefShopGoodsData.h"

#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc
#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW
#include "client/Data/RefShopLookups.h"         // g_GlobalDataManager (the shop finders)
#include "client/Data/CRefShopTabData.h"        // CSOPackageItem, SRefShopTabData
#include "client/Data/CRefPackageItemData.h"

// --- CSOPackageItem (unported class): the entry points the goods row needs --------------------------
extern CSOPackageItem* (__thiscall* SOPackageItem_Construct)(void* pBlock);                 // 0x8BF150
extern void            (__thiscall* SOPackageItem_SelectPackageData)(CSOPackageItem*, int nPackageID); // 0x8BF0A0
extern void            (__thiscall* SOPackageItem_BuildItemsFromPackage)(CSOPackageItem*);  // 0x8BF3A0

namespace
{
    // CSOPackageItem's deleting destructor: vtable slot 2, called with flag 1.
    typedef void (__thiscall* SOPackageItemDeleteFn)(CSOPackageItem*, int nFlags);

    // The (int, text) column pairs after the slot (read and dropped).
    const int REFSHOPGOODS_DROPPED_PAIRS = 4;
}

// 0x983A70. The record is left to ParseRecord.
CRefShopGoodsData::CRefShopGoodsData()
{
    void* pBlock = MemCacheAlloc(sizeof(CSOPackageItem));
    m_pPackageItem = pBlock ? SOPackageItem_Construct(pBlock) : NULL;
}

// 0x983AE0
CRefShopGoodsData::~CRefShopGoodsData()
{
    if (m_pPackageItem)
    {
        SOPackageItemDeleteFn pDelete = reinterpret_cast<SOPackageItemDeleteFn>(m_pPackageItem->vftable[2]);
        pDelete(m_pPackageItem, 1);
        m_pPackageItem = NULL;
    }
}

// 0x983B70. BUG(CL-1603): an unknown tab or package code name is dereferenced.
int CRefShopGoodsData::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nService = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.nTabID = g_GlobalDataManager.FindShopTabByName(strToken)->nID;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Data.nPackageID = g_GlobalDataManager.FindPackageByName(strToken)->GetData()->nID;
    m_Data.bySlotIndex = (BYTE)pLine->ReadInt(NULL, true);
    for (int i = 0; i < REFSHOPGOODS_DROPPED_PAIRS; ++i)
    {
        pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
    }
    return m_Data.nPackageID;
}

// 0x983B20
void CRefShopGoodsData::InitializeItem()
{
    if (m_pPackageItem)
    {
        SOPackageItem_SelectPackageData(m_pPackageItem, m_Data.nPackageID);
        SOPackageItem_BuildItemsFromPackage(m_pPackageItem);
    }
}
