#include "SR_GameServer/InstanceItem.h"

#include "BSNet/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/AsyncQuery_Storage.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/Transaction.h"

#include "SR_GameServer/GObjRelationMgr.h"

// The binding options of an item are records of table slot 51 (_BindingOptionWithItem).
static const int BUYBACK_BINDING_OPTION_TABLE = 0x33;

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

CMsgStream::CMsgStream(CMsg* pMsg)
{
    m_pSource = pMsg;
    m_nWritePos = pMsg->m_wWritePos;
    m_nReadPos = pMsg->m_wReadPos;
    m_dw08 = 0;
    m_nCapacity = pMsg->m_nCapacity;
    if (pMsg->m_nCapacity <= 0)
        BSAssertFail();
    m_pBuffer = pMsg->m_pData;
}

void CMsgStream::Detach(CMsg* pMsg)
{
    if (m_nReadPos != pMsg->m_wReadPos)
    {
        WORD wReadPos = (WORD)m_nReadPos;
        if (wReadPos >= 6 && (int)wReadPos <= pMsg->m_nCapacity)
            pMsg->m_wReadPos = wReadPos;
    }
    if (m_nWritePos != pMsg->m_wWritePos)
    {
        WORD wWritePos = (WORD)m_nWritePos;
        if (wWritePos >= 6 && (int)wWritePos <= pMsg->m_nCapacity)
            pMsg->m_wWritePos = wWritePos;
        // The header size follows the stream even when the position was out of range.
        WORD wSize = (WORD)((WORD)m_nWritePos - 6);
        if (wSize > 0x7FFF)
            BSAssertFail();
        *pMsg->m_pSize = (WORD)((*pMsg->m_pSize & 0x8000) | wSize);
    }
    m_pSource = NULL;
    m_nWritePos = 0;
    m_nReadPos = 0;
    m_dw08 = 0;
    m_nCapacity = 0;
    m_pBuffer = NULL;
}

CDBRecord* DBRecord_Clone(CDBRecord* pRecord)
{
    if (!pRecord->GetTableInfo()->m_pTable)
        return NULL;
    CDBRecord* pCopy = pRecord->GetTableInfo()->m_pTable->CreateRecord();
    pRecord->CopyTo(pCopy);
    return pCopy;
}

void STORAGE_UPDATE_LIST::Reset()
{
    for (int i = 0; i < 16; ++i)
        anValue[i] = 0;
    nCount = 0;
}

STORAGE_UPDATE::STORAGE_UPDATE()
{
    Reset();
}

STORAGE_UPDATE::~STORAGE_UPDATE()
{
    m_vecSub.clear();
}

void STORAGE_UPDATE::Reset()
{
    m_byOperation = 0xFF;
    m_byMoveType = 6;
    m_by02 = 0xFF;
    m_bySlot = 0xFF;
    m_bySrcSlot = 0xFF;
    m_wCount = 0;
    m_List.Reset();
    m_dw114 = 0;
    m_dw118 = 0;
    m_by08 = 0xFF;
    m_dw0C = 0;
    m_w12 = 0;
    m_by14 = 0;
    m_dwGuildID = 0;
    m_pPC = NULL;
    m_pPC2 = NULL;
    m_vecSub.clear();
    for (int i = 0; i < 6; ++i)
        m_adwParam[i] = 0;
    m_nValue = 0;
    m_nItemSerial = 0;
    m_dw30 = 0;
    m_dwOwnerID = 0;
    m_byIndex = 0xFF;
}
