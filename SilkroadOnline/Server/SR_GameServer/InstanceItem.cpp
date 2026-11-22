#include "SR_GameServer/InstanceItem.h"

#include "BSNet/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/GameItem.h"
#include "SR_GameServer/MsgStream.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/AQStorageUpdater.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/LogBuilder.h"

// The binding options of an item are records of table slot 51 (_BindingOptionWithItem).
static const int BUYBACK_BINDING_OPTION_TABLE = 0x33;

// ---------------------------------------------------------------------------------------------
// CBuyBackItem

// sub_42A3F0: the record's constructor leaves the vtable of CInstanceItem, so the call is
// CInstanceItem::InitData either way.
CBuyBackItem::CBuyBackItem()
{
    InitData();
    m_nPrice = 0;
}

// sub_42A5C0
BOOL BuyBackItem_Init(CBuyBackItem* pBuyBack, CInstanceItem* pItem, short nCount,
                      __int64 nPrice, __int64 nValue)
{
    if (!pItem)
    {
        BSAssertFail();
        return FALSE;
    }
    if (!pItem->m_pRefObj)
        BSAssertFail();
    if (InstanceItem_IsTypeID(pItem->m_pRefObj->GetTypeID(), 3) && nCount <= 0)
    {
        BSAssertFail();
        return FALSE;
    }
    if (!pItem->RefItemID || nPrice < 0)
    {
        BSAssertFail();
        return FALSE;
    }
    pBuyBack->m_nPrice = nPrice;
    pBuyBack->m_nValue = nValue;
    pItem->CopyTo(pBuyBack);
    if (!pItem->m_pRefObj)
        BSAssertFail();
    if (InstanceItem_IsTypeID(pItem->m_pRefObj->GetTypeID(), 3))
        pBuyBack->SetColumn(&InstanceItemData::Data, (int)nCount);
    return TRUE;
}

// sub_42A680
void BuyBackItem_Write(CMsg* pMsg, CBuyBackItem* pItem)
{
    pMsg->WriteBytes(&pItem->m_nPrice, 8);
    pMsg->WriteBytes(&pItem->m_nValue, 8);
    CMsgStream stream(pMsg);
    pItem->Write(&stream, 3);
    InstanceItem_WriteExtra(pItem, &stream, 3);
    stream.Detach(pMsg);
}

// sub_42A730: per binding option type (1, 2) a type byte that is skipped and the count.
void BuyBackItem_Read(CBuyBackItem* pItem, CMsg* pMsg)
{
    pMsg->Read(pItem->m_nPrice);
    pMsg->Read(pItem->m_nValue);
    CMsgStream stream(pMsg);
    pItem->Read(&stream, 3);
    for (BYTE byType = 1; byType < 3; ++byType)
    {
        stream.Skip(1);
        BYTE byCount;
        stream.Read(byCount);
        for (BYTE i = 0; i < byCount; ++i)
        {
            CDBRecord* pRecord = DBTable_CreateBoundHelper(
                ShardDB_GetConnAt(GetSingleton_CShardDB(), BUYBACK_BINDING_OPTION_TABLE));
            CInstanceBindingOptionWithItem* pOption =
                static_cast<CInstanceBindingOptionWithItem*>(pRecord);
            pOption->InitData();
            pOption->Read(&stream, 3);
            pOption->m_qwDirty = 0;
            pItem->AddBindingOption(pOption->bOptType, pOption);
        }
    }
    stream.Detach(pMsg);
}

// ---------------------------------------------------------------------------------------------
// CBuyBackList

// sub_42A900
CBuyBackList::CBuyBackList()
{
    Clear();
}

// sub_42A960
CBuyBackList::~CBuyBackList()
{
    Clear();
}

// sub_42AF00
BYTE CBuyBackList::Add(CInstanceItem* pItem, __int64 nPrice, short nCount, __int64 nValue)
{
    // BUG(GS-100): the oldest item of a full list is dropped before the new one is checked.
    if (!m_vecItems.empty() && (int)m_vecItems.size() == MAX_ITEMS)
        m_vecItems.erase(m_vecItems.begin());
    CBuyBackItem item;
    if (!BuyBackItem_Init(&item, pItem, nCount, nPrice, nValue))
        return 0xFF;
    m_vecItems.push_back(item);
    return (BYTE)m_vecItems.size();
}

// sub_42AAE0
WORD CBuyBackList::BuyBack(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byIndex = pMsg->ReadForwardOnly<BYTE>();
    if (byIndex >= m_vecItems.size())
        return 0x18D3;
    CBuyBackItem* pItem = &m_vecItems[byIndex];
    if (!pItem || pItem->m_nPrice < 0)
        return 2;
    if (GObjPC_GetRecord(pPC)->RemainGold < pItem->m_nPrice)
        return 0x180F;
    CPCInventory* pInventory = GObjPC_GetInventory(pPC);
    BYTE bySlot = GStorage_FindFirstEmptySlot((CGStorage*)pInventory, 13);
    if (bySlot == 0xFF)
        return 0x1807;
    CDBRecord* pSource = DBRecord_Clone(pItem);
    if (!pSource)
        return 2;
    GOBJ_POSITION pos;
    DWORD dwPosition = *(const DWORD*)GObjPC_GetPosition(pPC, &pos);
    CGItem* pGItem = GObjFactory_CreateItem(pSource, GetSingleton_CGObjFactory(), dwPosition, 0, 0,
                                            1);
    if (!pGItem)
        return 0x1842;

    STORAGE_UPDATE updater;
    updater.m_bySlot = bySlot;
    updater.m_pPC = pPC;
    updater.m_byOperation = 0x22;
    updater.m_pPC2 = pPC;
    updater.m_byIndex = byIndex;
    updater.m_nValue = pItem->m_nValue;
    if (GItem_IsExpendables(pGItem))
        updater.m_wCount = GItem_GetStockCount(pGItem);
    else
        updater.m_wCount = 1;
    updater.m_nItemSerial = GItem_GetSerial(pGItem);
    Inventory_PutItem(pInventory, bySlot, pGItem);
    GObjPC_ChangeGold(pPC, -pItem->m_nPrice, 0x23, 1, 1);
    m_vecItems.erase(m_vecItems.begin() + byIndex);

    AQ_StorageUpdater* pJob = AQ_StorageUpdater::Alloc();
    if (pJob->Init(&updater) && GameDBJob_Post(pJob, 1))
    {
        GetSingleton_CLogBuilder()->LogStorageUpdate(&updater);
        return 1;
    }
    updater.m_byOperation = 0xFF;
    GStorage_RemoveItemByUpdate((CGStorage*)pInventory, &updater, 1);
    pJob->ReturnToPool();
    return 0x1811;
}

// sub_42A9F0
void CBuyBackList::Write(CMsg* pMsg)
{
    BYTE byCount = (BYTE)m_vecItems.size();
    if (byCount > MAX_ITEMS)
        BSAssertFail();
    pMsg->WriteBytes(&byCount, 1);
    for (ItemVector::iterator it = m_vecItems.begin(); it != m_vecItems.end(); ++it)
        BuyBackItem_Write(pMsg, &*it);
}

// sub_42AA80
void CBuyBackList::Read(CMsg* pMsg)
{
    if (!m_vecItems.empty())
        BSAssertFail();
    int nCount = pMsg->ReadForwardOnly<BYTE>();
    for (; nCount > 0; --nCount)
        ReadItem(pMsg);
}

// sub_42ADE0
void CBuyBackList::ReadItem(CMsg* pMsg)
{
    if (m_vecItems.size() > MAX_ITEMS)
        BSAssertFail();
    CBuyBackItem item;
    BuyBackItem_Read(&item, pMsg);
    m_vecItems.push_back(item);
}
