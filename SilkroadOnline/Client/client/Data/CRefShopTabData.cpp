#include "client/Data/CRefShopTabData.h"

#include "gfx/gfxmainframe/StringProcessW.h"
#include "client/RefDataString.h"
#include "client/Data/RefShopLookups.h"
#include "EngineCommon/MemPoolManager.h"    // MemCacheAlloc

// --- Foreign CSOPackageItem entry points (owner not yet ported; typed __thiscall externs) ---
// 0x8BF150 constructor (on a MemCacheAlloc(60) block), 0x8BF0A0 SelectPackageData(nPackageID),
// 0x8BF3A0 BuildItemsFromPackage. Unresolved in the FAST client_lib until CSOPackageItem lands.
extern CSOPackageItem* (__thiscall* SOPackageItem_Construct)(void* pBlock);                 // 0x8BF150
extern void            (__thiscall* SOPackageItem_SelectPackageData)(CSOPackageItem*, int nPackageID); // 0x8BF0A0
extern void            (__thiscall* SOPackageItem_BuildItemsFromPackage)(CSOPackageItem*);  // 0x8BF3A0

// CSOPackageItem deleting destructor: vtable slot 2, called with flag 1 (run ~ and free).
typedef void (__thiscall* SOPackageItemDeleteFn)(CSOPackageItem*, int flags);

// 0x985960: vftable; both code-name strings default-construct empty; the goods vector is sized to
// 240 NULL slots (the original follows resize with a redundant explicit zero-fill, dropped here).
CRefShopTabData::CRefShopTabData()
{
    m_Data.vecGoods.resize(240, NULL);
}

// 0x9857F0: delete every goods item still present, then release the vector buffer; the two strings
// destruct inline afterwards.
CRefShopTabData::~CRefShopTabData()
{
    for (size_t i = 0; i < m_Data.vecGoods.size(); ++i)
    {
        CSOPackageItem* pItem = m_Data.vecGoods[i];
        if (pItem)
        {
            // dispatch the deleting destructor (vtable slot 2) with flag 1, as the original does.
            SOPackageItemDeleteFn pDelete =
                reinterpret_cast<SOPackageItemDeleteFn>(pItem->vftable[2]);
            pDelete(pItem, 1);
        }
    }
    m_Data.vecGoods.clear();
}

// 0x985A30
SRefShopTabData* CRefShopTabData::GetData()
{
    return &m_Data;
}

// 0x985060
int CRefShopTabData::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nService = pLine->ReadInt(NULL, true);
    m_Data.nID = pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strCodeName, strToken.c_str(), REFDATA_FOLDER_NONE);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // BUG(CL-SHOP-NULLDEREF): reference-tab lookup result dereferenced without a null check.
    m_Data.nRefTabID = g_GlobalDataManager.FindShopTabGroupByName(strToken)->GetData()->nID;

    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strNameStrID, strToken.c_str(), REFDATA_FOLDER_NONE);

    return m_Data.nID;
}

// 0x985590
void CRefShopTabData::SetGoodsSlot(CRefPackageItemData* pPackage, BYTE bySlot)
{
    void* pBlock = MemCacheAlloc(60);
    CSOPackageItem* pItem = pBlock ? SOPackageItem_Construct(pBlock) : NULL;

    // BUG(CL-SHOP-NULLDEREF): no null check -- if the allocation failed these call on a NULL item.
    SOPackageItem_SelectPackageData(pItem, pPackage->GetData()->nID);
    SOPackageItem_BuildItemsFromPackage(pItem);

    // quirk: an item already in this slot is overwritten without being freed (leak).
    m_Data.vecGoods[bySlot] = pItem;
}
