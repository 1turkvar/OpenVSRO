#include "SR_GameServer/FleaMarket.h"

#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <new>

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AQAvatarSpecial.h"
#include "SR_GameServer/AgentMsg.h"
#include "SR_GameServer/AQStorageUpdater.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/InstanceCOS.h"
#include "SR_GameServer/PCClientConfig.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjExtern.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/MsgStream.h"
#include "SR_GameServer/TradeMgr.h"
#include "SR_GameServer/Transaction.h"

extern IBSNet* g_pBSNet;

// The static objects of FleaMarket.cpp, in the order of the binary.
namespace
{
// 0xCC4CB0: the agent message of BroadcastToParticipants.
CAgentMsg s_AgentMsg;
}

std::vector<std::string> g_vecFMarketTitleSuffix;      // 0xCCECB4
CFMarketManager* g_pFMarketManager = NULL;              // 0xD6A954
namespace
{
CFMarketManager s_FMarketManager;                       // 0xCCECC8
}

namespace
{

const char s_szSourceFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\FleaMarket.cpp";

// The highest price of a stall item (9,999,999,999).
const __int64 FMARKET_MAX_PRICE = 0x2540BE3FFLL;

// The InteractionAbuser.log line of a check of SellFMarketItem.
void LogAbuser(int nLine, CGObjPC* pPC)
{
    LogFile_AppendTimestampedLine("InteractionAbuser.log", "%s, %s, %d, %s",
                                  "CFleaMarket::SellFMarketItem", s_szSourceFile, nLine,
                                  GObjPC_GetName(pPC));
}

void WriteBYTE(CMsg* pMsg, BYTE byValue)
{
    pMsg->WriteBytes(&byValue, 1);
}

void WriteWORD(CMsg* pMsg, WORD wValue)
{
    pMsg->WriteBytes(&wValue, 2);
}

void WriteDWORD(CMsg* pMsg, DWORD dwValue)
{
    pMsg->WriteBytes(&dwValue, 4);
}

// The 0x30B7 notice of a visitor who entered (2) or left (1) to one participant.
void SendParticipantNotice(CGObjPC* pTo, BYTE byKind, CGObjPC* pPC)
{
    CMsg* pMsg = GObjPC_AllocClientMsg(pTo, 0x30B7);
    DWORD dwID = GObjChar_GetObjectID((CGObjChar*)pPC);
    WriteBYTE(pMsg, byKind);
    WriteDWORD(pMsg, dwID);
    GObjPC_SendClientMsg(pTo, pMsg);
}

// The block of the item (slot 303, +4) has the flag 2 (+0x38).
BOOL IsSlot303Flag2(CGItem* pItem)
{
    void* pObject = GItem_GetCharData(pItem);
    if (!pObject)
        return FALSE;
    BYTE* pBlock = *(BYTE**)((BYTE*)pObject + 4);
    return pBlock && (pBlock[0x38] & 2);
}

// The stream 0xCD3A80 is the game server's 0x18-byte CMsgStream (+14 the source, 0xCD3A94).
CMsgStream& GetPCDataMsgStream()
{
    return static_cast<CMsgStream&>(g_PCDataStream);
}

} // namespace

// ---------------------------------------------------------------------------------------------
// FMARKET_SLOT

WORD FMARKET_SLOT::Set(CGObjPC* pOwner, BYTE byInvSlot, const FMARKET_INFO* pInfo, CMsg* pMsg)
{
    WORD wResult;
    CGItem* pGItem = GObjChar_GetEquippedItem((CGObjChar*)pOwner, byInvSlot);
    if (!pGItem)
    {
        wResult = 0x3C06;
    }
    else if (pInfo->IsSlotListed(byInvSlot) == 1)
    {
        wResult = 0x3C13;
    }
    else if (GItem_IsContainerSummonerItem(pGItem) == 1 && IsSlot303Flag2(pGItem))
    {
        wResult = 0x3C3A;
    }
    else if (GItem_IsDevilSpirit(pGItem) == 1 && GItem_IsAvatarPeriodValid(pGItem))
    {
        return 0x3C55;
    }
    else if (!GItem_CanTrade(pGItem) || GItem_IsSpecialty(pGItem) == 1)
    {
        wResult = 0x3C2D;
    }
    else
    {
        __int64 nItemSerial = GItem_GetID64(pGItem);
        pItem = pGItem;
        bySlot = byInvSlot;
        nSerial = nItemSerial;
        pMsg->Read(wCount);
        if (wCount != GItem_GetStockCount(pItem) || wCount > GItem_GetMaxStack(pItem)
            || wCount > GItem_GetStockCount(pItem))
        {
            wResult = 0x3C07;
        }
        else
        {
            pMsg->Read(nPrice);
            if (nPrice < 0 || nPrice > FMARKET_MAX_PRICE)
            {
                wResult = 0x3C08;
            }
            else
            {
                pMsg->Read(dw1C);
                if (dw1C)
                    return 1;
                wResult = 0x3C3C;
            }
        }
    }
    Reset();
    return wResult;
}

// ---------------------------------------------------------------------------------------------
// FMARKET_INFO

FMARKET_INFO::FMARKET_INFO()
{
    Reset();
}

void FMARKET_INFO::Reset()
{
    m_byOpen = 0;
    m_by39 = 0;
    m_strTitle.clear();
    m_strMessage.clear();
    m_vecParticipant.clear();
    m_by3A = 0;
    for (int i = 0; i < SLOT_COUNT; ++i)
        m_aSlot[i].Reset();
}

WORD FMARKET_INFO::Open(CMsg* pMsg, CGObjPC* pOwner)
{
    *pMsg >> m_strTitle;
    if (!m_strTitle.size() || m_strTitle.size() > 0x40)
        return 0x3C09;
    if (GObjPC_4F0A00(pOwner, 0) == 1)
    {
        m_strTitle = GObjPC_GetName(pOwner);
        size_t nCount = g_vecFMarketTitleSuffix.size();
        const std::string& strSuffix = g_vecFMarketTitleSuffix[rand() % nCount];
        m_strTitle.append(strSuffix.c_str());
    }
    if (m_vecParticipant.size())
        BSAssertFail();
    m_vecParticipant.push_back(pOwner);
    return 1;
}

BOOL FMARKET_INFO::IsSlotListed(BYTE byInvSlot) const
{
    for (int i = 0; i < SLOT_COUNT; ++i)
    {
        if (m_aSlot[i].pItem && m_aSlot[i].bySlot == byInvSlot)
            return TRUE;
    }
    return FALSE;
}

void FMARKET_INFO::Write(CMsg* pMsg, CGObjPC* pExclude)
{
    *pMsg << m_strMessage.c_str();
    pMsg->WriteBytes(&m_byOpen, 1);
    pMsg->WriteBytes(&m_by39, 1);
    WriteSlots(pMsg);
    BYTE byCount = (BYTE)m_vecParticipant.size();
    if (byCount < 2)
        BSAssertFail();
    WriteBYTE(pMsg, (BYTE)(byCount - 2));
    for (int i = 1; i < byCount; ++i)
    {
        CGObjPC* pPC = m_vecParticipant[i];
        if (pPC != pExclude)
            WriteDWORD(pMsg, GObjChar_GetObjectID((CGObjChar*)pPC));
    }
}

void FMARKET_INFO::WriteSlots(CMsg* pMsg)
{
    // The shared stream is emptied and attached to the packet (sub_42C8F0).
    CMsgStream& stream = GetPCDataMsgStream();
    stream.m_pSource = NULL;
    stream.m_nWritePos = 0;
    stream.m_nReadPos = 0;
    stream.m_dw08 = 0;
    stream.m_nCapacity = 0;
    stream.m_pBuffer = NULL;
    new (&stream) CMsgStream(pMsg);
    for (int i = 0; i < SLOT_COUNT; ++i)
    {
        FMARKET_SLOT& slot = m_aSlot[i];
        if (!slot.pItem)
            continue;
        stream.Write<BYTE>((BYTE)i);
        if (!slot.pItem)
            BSAssertFail();
        GItem_WriteToStream(slot.pItem, &stream, 1);
        stream.Write<BYTE>(slot.bySlot);
        stream.Write<WORD>(slot.wCount);
        stream.Write<__int64>(slot.nPrice);
    }
    stream.Detach(pMsg);
    WriteBYTE(pMsg, 0xFF);
}

void FMARKET_INFO::RelinkItems(CGObjPC* pOwner)
{
    for (int i = 0; i < SLOT_COUNT; ++i)
    {
        FMARKET_SLOT& slot = m_aSlot[i];
        CGItem* pItem = GObjChar_GetEquippedItem((CGObjChar*)pOwner, slot.bySlot);
        if (pItem && GItem_GetID64(pItem) == slot.nSerial)
            slot.pItem = pItem;
        else
            slot.pItem = NULL;
    }
}

// ---------------------------------------------------------------------------------------------
// CFleaMarket

CFleaMarket::CFleaMarket()
{
    m_pOwner = NULL;
    m_dw230 = 0;
}

CFleaMarket::~CFleaMarket()
{
}

WORD CFleaMarket::Open(CGObjPC* pOwner, CMsg* pMsg)
{
    Clear();
    if (m_pOwner || !pOwner)
        BSAssertFail();
    m_pOwner = pOwner;
    WORD wResult = m_Info.Open(pMsg, pOwner);
    if (wResult != 1)
        return wResult;

    m_dwOwnerID = GObjChar_GetObjectID((CGObjChar*)pOwner);
    CMsg* pNotice = GameMsg_Alloc(0x30B8);
    DWORD dwValue = GObjPC_4F0F00(m_pOwner);
    WriteDWORD(pNotice, GObjChar_GetObjectID((CGObjChar*)m_pOwner));
    *pNotice << m_Info.m_strTitle.c_str();
    WriteDWORD(pNotice, dwValue);
    GObj_SendToRegion((CGObjChar*)m_pOwner, pNotice);
    return 1;
}

void CFleaMarket::RemoveParticipant(CGObjPC* pPC)
{
    FMARKET_INFO::ParticipantVector& vec = m_Info.m_vecParticipant;
    FMARKET_INFO::ParticipantVector::iterator it = std::find(vec.begin(), vec.end(), pPC);
    if (it == vec.end())
        return;
    vec.erase(it);
    for (size_t i = 0; i < vec.size(); ++i)
        SendParticipantNotice(vec[i], 1, pPC);
}

WORD CFleaMarket::AddParticipant(CGObjPC* pPC)
{
    FMARKET_INFO::ParticipantVector& vec = m_Info.m_vecParticipant;
    if (std::find(vec.begin(), vec.end(), pPC) != vec.end())
        return 5;
    for (size_t i = 0; i < vec.size(); ++i)
        SendParticipantNotice(vec[i], 2, pPC);
    vec.push_back(pPC);
    return 1;
}

WORD CFleaMarket::SellFMarketItem(BYTE byIndex, CGObjPC* pBuyer)
{
    if (!m_pOwner || !pBuyer)
        return 2;
    if (m_pOwner == pBuyer)
        return 5;
    if (!GObjPC_IsFMarketOwner(m_pOwner) || GObjPC_StateBlock(pBuyer)[6] != 2)
    {
        LogAbuser(408, m_pOwner);
        GObjPC_Disconnect(m_pOwner, 4);
        LogAbuser(415, pBuyer);
        GObjPC_Disconnect(pBuyer, 4);
        return 2;
    }
    if (!m_Info.m_byOpen)
        return 0x3C2E;
    if (GObjPC_StateBlock(m_pOwner)[4] == 1 || m_Trade.dwStep == 5)
        return 2;

    FMARKET_INFO::ParticipantVector& vec = m_Info.m_vecParticipant;
    if (std::find(vec.begin(), vec.end(), pBuyer) == vec.end())
        return 0x3C0F;
    if (byIndex >= FMARKET_INFO::SLOT_COUNT)
        return 0x3C10;
    FMARKET_SLOT* pSlot = &m_Info.m_aSlot[byIndex];
    if (!pSlot->pItem || pSlot->bySlot == 0xFF)
        return 0x3C10;
    WORD wCount = GItem_GetStockCount(pSlot->pItem);
    if (GObjPC_GetRecord(pBuyer)->RemainGold < pSlot->nPrice)
        return 0x3C11;
    CPCInventory* pInventory = GObjPC_GetInventory(pBuyer);
    if (!GStorage_CountEmptySlot((CGStorage*)pInventory, 13, -1))
        return 0x3C12;
    if (m_Trade.dwStep == 5 || m_Trade.dwContextID)
        return 0x3C2E;

    GObjPC_BackupData(m_pOwner, 0x80, 0);
    GObjPC_BackupData(pBuyer, 0x80, 0);
    GObjPC_Slot426(m_pOwner);
    GObjPC_Slot426(pBuyer);
    m_Trade.Reset();
    m_Trade.dwContextID = m_dwOwnerID;
    m_Trade.dwSlotIndex = byIndex;
    m_Trade.dwStep = 5;
    m_Trade.nContext = TRADE_CONTEXT_FMARKET_SELL;
    TRADE_SIDE& buyer = m_Trade.aSide[0];
    TRADE_SIDE& seller = m_Trade.aSide[1];
    buyer.dwID = GObjChar_GetObjectID((CGObjChar*)pBuyer);
    buyer.strName = GObjPC_GetName(pBuyer);
    buyer.dwCharID = GObjPC_GetCharID(pBuyer);
    seller.dwID = GObjChar_GetObjectID((CGObjChar*)m_pOwner);
    seller.strName = GObjPC_GetName(m_pOwner);
    seller.dwCharID = GObjPC_GetCharID(m_pOwner);
    if (GObjPC_GetRecord(pBuyer)->RemainGold < pSlot->nPrice)
        BSAssertFail();
    seller.nGold = pSlot->nPrice;
    buyer.nGold = -pSlot->nPrice;

    trade_item* pEntry = new trade_item;
    if (pEntry)
    {
        pEntry->m_bySlot = pSlot->bySlot;
        pEntry->m_nDBID = pSlot->nSerial;
    }
    pEntry->m_byDestSlot = GStorage_FindFirstEmptySlot((CGStorage*)pInventory, 13);
    BYTE byItemIndex;
    m_Trade.AddItem(GObjChar_GetObjectID((CGObjChar*)m_pOwner), pEntry, &byItemIndex);
    if (m_Trade.dwSlotIndex >= FMARKET_INFO::SLOT_COUNT)
        BSAssertFail();

    if (!CTradeMgr::DealIt(&m_Trade))
    {
        LogAbuser(549, m_pOwner);
        GObjPC_Disconnect(m_pOwner, 4);
        LogAbuser(556, pBuyer);
        GObjPC_Disconnect(pBuyer, 4);
        return 2;
    }

    CLogBuilder* pBuilder = GetSingleton_CLogBuilder();
    pBuilder->LogItem((CGObjChar*)m_pOwner, (CGObjChar*)pBuyer, 0x4B, pEntry->m_bySlot, byIndex,
                      wCount, pSlot->nPrice, pSlot->pItem, NULL, 0);
    pBuilder = GetSingleton_CLogBuilder();
    pBuilder->LogItem((CGObjChar*)pBuyer, (CGObjChar*)m_pOwner, 0x4D, byIndex, pEntry->m_byDestSlot,
                      wCount, pSlot->nPrice, pSlot->pItem, NULL, 0);
    pSlot->Reset();

    AQ_ItemXChanger* pJob = AQ_ItemXChanger::Alloc();
    if (pJob->Init(NULL, &m_Trade))
    {
        CTask* pTask = GetSingleton_CMainProcess()->m_apOverlapTask[1];
        if (GetSingleton_CMainProcess()->PostJobToTask(pJob, pTask))
            return 1;
        // BUG(GS-314): the job that could not be posted is never given back to its pool.
    }
    else
    {
        // BUG(GS-315): the failed initialisation is logged as a failed post as well.
        LogPrintf(0x2000000,
                  "SellFMarketItem(): Failed To Initialize AQ_ItemXChanger. This stall session "
                  "will be terminated abnormaly! [CharDBIDs: %d, %d]",
                  m_Trade.aSide[0].dwCharID, m_Trade.aSide[1].dwCharID);
        pJob->ReturnToPool();
    }
    LogPrintf(0x2000000,
              "SellFMarketItem(): failed to post AQ_ItemXChanger. both of participants will be "
              "logout! [CharDBIDs: %d, %d]",
              m_Trade.aSide[0].dwCharID, m_Trade.aSide[1].dwCharID);
    GObjPC_Disconnect(m_pOwner, 4);
    GObjPC_Disconnect(pBuyer, 4);
    GetSingleton_CFMarketManager()->Close(m_Trade.dwContextID, 0x3C2F);
    return 0x3C2F;
}

void CFleaMarket::Close(WORD wReason)
{
    FMARKET_INFO::ParticipantVector& vec = m_Info.m_vecParticipant;
    for (size_t i = 0; i < vec.size(); ++i)
    {
        CGObjPC* pPC = vec[i];
        if (pPC)
            GObjPC_SetFMarket(pPC, NULL, GObjPC_StateBlock(pPC)[6] == 4);
    }
    GObjPC_SetField21D4(m_pOwner, 0);

    CMsg* pNotice = GameMsg_Alloc(0x30B9);
    WriteDWORD(pNotice, GObjChar_GetObjectID((CGObjChar*)m_pOwner));
    pNotice->WriteBytes(&wReason, 2);
    GObj_SendToRegion((CGObjChar*)m_pOwner, pNotice);

    if (m_Trade.dwStep == 5 || wReason == 0x3C2F || wReason == 0x3C48)
    {
        for (int i = 0; i < 2; ++i)
        {
            CGObjPC* pPC = (CGObjPC*)Game_FindObjectByID(m_Trade.aSide[i].dwID);
            if (pPC)
                GObjPC_Disconnect(pPC, 4);
        }
        LogPrintf(0x1000000,
                  "FMarket: Close FMarket is requested.. Logout all associated users [reason: %d]",
                  wReason);
    }
    Clear();
}

WORD CFleaMarket::OnChangeRequest(CMsg* pReq, CMsg* pAns)
{
    BYTE byOp = pReq->ReadForwardOnly<BYTE>();
    if (byOp != 5 && byOp != 4 && byOp != 6 && m_Info.m_byOpen)
        return 0x3C2B;
    if (GObjPC_StateBlock(m_pOwner)[4] == 1 || m_Trade.dwStep == 5)
        return 5;

    switch (byOp)
    {
    case 1:     // the price of a slot
        {
            BYTE byIndex = pReq->ReadForwardOnly<BYTE>();
            if (byIndex >= FMARKET_INFO::SLOT_COUNT)
                return 0x3C10;
            FMARKET_SLOT& slot = m_Info.m_aSlot[byIndex];
            if (!slot.pItem)
                return 0x3C10;
            WORD wCount = pReq->ReadForwardOnly<WORD>();
            if ((int)wCount != (int)GItem_GetStockCount(slot.pItem))
                return 0x3C07;
            __int64 nPrice = pReq->ReadForwardOnly<__int64>();
            if ((unsigned __int64)nPrice > (unsigned __int64)FMARKET_MAX_PRICE)
                return 0x3C08;
            if ((int)wCount > GItem_GetMaxStack(slot.pItem)
                || (int)wCount > (int)GItem_GetStockCount(slot.pItem))
                return 0x3C07;
            __int64 nOldPrice = slot.nPrice;
            slot.nPrice = nPrice;
            pReq->ReadForwardOnly<WORD>();
            WriteBYTE(pAns, 1);
            WriteBYTE(pAns, byOp);
            WriteBYTE(pAns, byIndex);
            WriteWORD(pAns, wCount);
            pAns->WriteBytes(&nPrice, 8);
            WriteWORD(pAns, 0);
            GetSingleton_CLogBuilder()->LogItem((CGObjChar*)m_pOwner, NULL, 0x4A, 0xFF, byIndex,
                                                0, nPrice, NULL, NULL, nOldPrice);
            return 1;
        }

    case 2:     // an item into a slot (the first free one when the slot is used)
        {
            BYTE byIndex = pReq->ReadForwardOnly<BYTE>();
            if (byIndex >= FMARKET_INFO::SLOT_COUNT)
                return 0x3C10;
            if (m_Info.m_aSlot[byIndex].pItem)
            {
                byIndex = m_Info.FindFreeSlot();
                if (byIndex == 0xFF)
                    return 0x3C30;
            }
            FMARKET_SLOT* pSlot = &m_Info.m_aSlot[byIndex];
            if (pSlot->pItem)
            {
                BSAssertFail();
                return 0x3C10;
            }
            BYTE byInvSlot;
            pReq->Read(byInvSlot);
            if (byInvSlot < 13)
                return 0x3C06;
            WORD wResult = pSlot->Set(m_pOwner, byInvSlot, &m_Info, pReq);
            if (wResult != 1)
                return wResult;
            pReq->ReadForwardOnly<WORD>();
            WriteBYTE(pAns, 1);
            WriteBYTE(pAns, byOp);
            WriteWORD(pAns, 0);
            m_Info.WriteSlots(pAns);
            GetSingleton_CLogBuilder()->LogItem((CGObjChar*)m_pOwner, NULL, 0x48, byInvSlot,
                                                byIndex, pSlot->wCount, pSlot->nPrice, NULL,
                                                NULL, 0);
            return 1;
        }

    case 3:     // the item of a slot out
        {
            BYTE byIndex = pReq->ReadForwardOnly<BYTE>();
            if (byIndex >= FMARKET_INFO::SLOT_COUNT)
                return 0x3C10;
            FMARKET_SLOT* pSlot = &m_Info.m_aSlot[byIndex];
            if (!pSlot->pItem)
                return 0x3C10;
            DWORD dwRefID = GItem_GetRefObjID(pSlot->pItem);
            GetSingleton_CLogBuilder()->LogItem((CGObjChar*)m_pOwner, NULL, 0x49, byIndex,
                                                pSlot->bySlot, 0, (__int64)dwRefID, NULL, NULL,
                                                0);
            pReq->ReadForwardOnly<WORD>();
            WriteBYTE(pAns, 1);
            WriteBYTE(pAns, byOp);
            WriteWORD(pAns, 0);
            pSlot->Reset();
            m_Info.WriteSlots(pAns);
            return 1;
        }

    case 4:
        {
            BYTE byValue = pReq->ReadForwardOnly<BYTE>();
            if (byValue >= 3)
                return 0x3C2B;
            m_Info.m_by39 = byValue;
            WriteBYTE(pAns, 1);
            WriteBYTE(pAns, byOp);
            WriteBYTE(pAns, byValue);
            return 1;
        }

    case 5:     // open / close the sale
        {
            BYTE byOpen = pReq->ReadForwardOnly<BYTE>();
            if (byOpen >= 2)
                return 0x3C31;
            pReq->ReadForwardOnly<WORD>();
            WriteBYTE(pAns, 1);
            WriteBYTE(pAns, byOp);
            WriteBYTE(pAns, byOpen);
            WriteWORD(pAns, 0);
            m_Info.m_byOpen = byOpen;
            return 1;
        }

    case 6:     // the message (up to 64 characters, may be empty)
        {
            std::string strMessage;
            *pReq >> strMessage;
            if (strMessage.size() > 0x40)
                return 0x3C0A;
            m_Info.m_strMessage.assign(strMessage, 0, std::string::npos);
            WriteBYTE(pAns, 1);
            WriteBYTE(pAns, byOp);
            *pAns << strMessage;
            return 1;
        }

    case 7:     // the title (1 .. 64 characters), 0x30BB around the owner
        {
            std::string strTitle;
            *pReq >> strTitle;
            if (!strTitle.size() || strTitle.size() > 0x40)
                return 0x3C09;
            m_Info.m_strTitle.assign(strTitle, 0, std::string::npos);
            CMsg* pNotice = GameMsg_Alloc(0x30BB);
            WriteDWORD(pNotice, GObjChar_GetObjectID((CGObjChar*)m_pOwner));
            *pNotice << strTitle.c_str();
            GObj_SendToRegion((CGObjChar*)m_pOwner, pNotice);
            WriteBYTE(pAns, 1);
            WriteBYTE(pAns, byOp);
            return 1;
        }

    default:
        return 5;
    }
}

WORD CFleaMarket::CanEnter(CGObjPC* pPC)
{
    FMARKET_INFO::ParticipantVector& vec = m_Info.m_vecParticipant;
    if (vec.size() == 8)
        return 0x3C18;
    return std::find(vec.begin(), vec.end(), pPC) != vec.end() ? 0x3C19 : 1;
}

void CFleaMarket::WriteInfo(CMsg* pMsg, CGObjPC* pExclude)
{
    WriteDWORD(pMsg, GObjChar_GetObjectID((CGObjChar*)m_pOwner));
    m_Info.Write(pMsg, pExclude);
}

void CFleaMarket::OnSold()
{
    if (m_Trade.dwStep != 5)
        BSAssertFail();
    CGObjPC* pBuyer = (CGObjPC*)Game_FindObjectByID(m_Trade.aSide[0].dwID);
    if (pBuyer)
    {
        CMsg* pAnswer = GObjPC_AllocClientMsg(pBuyer, 0xB0B4);
        BYTE byIndex = (BYTE)m_Trade.dwSlotIndex;
        WriteBYTE(pAnswer, 1);
        WriteBYTE(pAnswer, byIndex);
        GObjPC_SendClientMsg(pBuyer, pAnswer);

        // The sold items are in the inventory of the buyer now.
        CGObjChar* pSeller = Game_FindObjectByID(m_Trade.aSide[1].dwID);
        TRADE_SIDE::ItemList& list = m_Trade.aSide[1].listItem;
        for (TRADE_SIDE::ItemList::iterator it = list.begin(); it != list.end(); ++it)
        {
            trade_item* pEntry = *it;
            CPCInventory* pInventory = GObjPC_GetInventory(pBuyer);
            if (!pInventory)
                BSAssertFail();
            CGItem* pItem = Storage_FindItemByDBID(pInventory, pEntry->m_nDBID);
            if (!pItem)
            {
                BSAssertFail();
                continue;
            }
            if (GItem_IsQuest_n_EventItem(pItem))
            {
                GObjChar_RaiseEvent2((CGObjChar*)pBuyer, 0x21, 0, pItem);
                if (pSeller)
                    GObjChar_RaiseEvent2(pSeller, 0x21, 0, pItem);
            }
        }
    }

    if (!m_Trade.aSide[0].strName.size())
        BSAssertFail();
    CMsg* pMsg = GameMsg_Alloc(0x30B7);
    BYTE byIndex = (BYTE)m_Trade.dwSlotIndex;
    WriteBYTE(pMsg, 3);
    WriteBYTE(pMsg, byIndex);
    if (pBuyer)
    {
        if (GObjChar_GetJobState((CGObjChar*)pBuyer) == 4
            || !GObjChar_GetJobState((CGObjChar*)pBuyer))
            *pMsg << GObjPC_GetName(pBuyer);
        else
            *pMsg << GObjPC_GetName2(pBuyer);
    }
    else
    {
        std::string strName("unknown");
        *pMsg << strName.c_str();
    }
    m_Info.RelinkItems(m_pOwner);
    m_Info.WriteSlots(pMsg);
    BroadcastToParticipants(pMsg);
    m_Trade.Reset();
}

void CFleaMarket::OnBought()
{
    if (m_Trade.dwStep != 5)
        BSAssertFail();
    CGObjPC* pBuyer = (CGObjPC*)Game_FindObjectByID(m_Trade.aSide[0].dwID);
    if (pBuyer)
    {
        CMsg* pAnswer = GObjPC_AllocClientMsg(pBuyer, 0xB463);
        WriteBYTE(pAnswer, 1);
        GObjPC_SendClientMsg(pBuyer, pAnswer);

        // The items of side 1 are in the inventory of side 0 now.
        CGObjChar* pSeller = Game_FindObjectByID(m_Trade.aSide[1].dwID);
        TRADE_SIDE::ItemList& list = m_Trade.aSide[1].listItem;
        for (TRADE_SIDE::ItemList::iterator it = list.begin(); it != list.end(); ++it)
        {
            trade_item* pEntry = *it;
            CPCInventory* pInventory = GObjPC_GetInventory(pBuyer);
            if (!pInventory)
                BSAssertFail();
            CGItem* pItem = Storage_FindItemByDBID(pInventory, pEntry->m_nDBID);
            if (!pItem)
            {
                BSAssertFail();
                continue;
            }
            if (GItem_IsQuest_n_EventItem(pItem))
            {
                GObjChar_RaiseEvent2((CGObjChar*)pBuyer, 0x21, 0, pItem);
                if (pSeller)
                    GObjChar_RaiseEvent2(pSeller, 0x21, 0, pItem);
            }
        }
    }

    if (m_Trade.aSide[0].nGold <= -100000)
    {
        CGObjPC* pSeller = (CGObjPC*)Game_FindObjectByID(m_Trade.aSide[1].dwID);
        if (pSeller)
        {
            DWORD dwResult = 0;
            if (rand() % 1000 == 1 && pBuyer)
            {
                GObjPC_CreateItemByCodeName(pBuyer, 0, "ITEM_ETC_WARENETWORK_EVENT", 1, &dwResult,
                                            5, 0, 0, 0, 0, 1, 0, 0);
            }
            if (rand() % 1000 == 1)
            {
                GObjPC_CreateItemByCodeName(pSeller, 0, "ITEM_ETC_WARENETWORK_EVENT", 1,
                                            &dwResult, 5, 0, 0, 0, 0, 1, 0, 0);
            }
        }
    }

    if (!m_Trade.aSide[0].strName.size())
        BSAssertFail();
    CMsg* pMsg = GameMsg_Alloc(0x30B7);
    BYTE byIndex = (BYTE)m_Trade.dwSlotIndex;
    WriteBYTE(pMsg, 4);
    WriteBYTE(pMsg, byIndex);
    if (pBuyer)
    {
        if (GObjChar_GetJobState((CGObjChar*)pBuyer) == 4
            || !GObjChar_GetJobState((CGObjChar*)pBuyer))
            *pMsg << GObjPC_GetName(pBuyer);
        else
            *pMsg << GObjPC_GetName2(pBuyer);
    }
    else
    {
        std::string strName("unknown");
        *pMsg << strName.c_str();
    }
    m_Info.RelinkItems(m_pOwner);
    m_Info.WriteSlots(pMsg);
    BroadcastToParticipants(pMsg);
    m_Trade.Reset();
}

void CFleaMarket::SendChat(const std::string& strSender, const std::string& strMessage)
{
    CMsg* pMsg = GameMsg_Alloc(0x3026);
    WriteBYTE(pMsg, 9);
    *pMsg << strSender.c_str();
    *pMsg << strMessage.c_str();
    BroadcastToParticipants(pMsg);
}

void CFleaMarket::BroadcastToParticipants(CMsg* pMsg)
{
    s_AgentMsg.Reset();
    int nCount = 0;
    FMARKET_INFO::ParticipantVector& vec = m_Info.m_vecParticipant;
    for (size_t i = 0; i < vec.size(); ++i)
    {
        if (!GObjPC_GetClientContext(vec.at(i)))
        {
            LogPrintf(0x2000001,
                      "CFleaMarket::BroadcastToParticipants() - Cant get client context from "
                      "PC!!!");
            continue;
        }
        s_AgentMsg.AddTargetClient(GObjPC_GetClientContext(vec[i]));
        ++nCount;
    }
    if (nCount > 0)
        s_AgentMsg.Send(pMsg);
    pMsg->SkipRemaining();
    g_pBSNet->ReleaseMsg(pMsg);
}

// ---------------------------------------------------------------------------------------------
// CFMarketManager

CFMarketManager::CFMarketManager()
{
    static const char* const s_apszSuffix[] =
    {
        " ^_^;", "'s Shop", " :-p", " -_-v", " ~m^o^m~", " -,.-a", " :-D", "...",
        " Best Price, Best Goods !!!", " @_@", " :->",
    };
    for (size_t i = 0; i < sizeof(s_apszSuffix) / sizeof(s_apszSuffix[0]); ++i)
        g_vecFMarketTitleSuffix.push_back(std::string(s_apszSuffix[i]));
}

WORD CFMarketManager::Open(CGObjPC* pOwner, CMsg* pMsg, CFleaMarket** ppMarket)
{
    if (!pOwner)
        BSAssertFail();
    if (m_mapMarket.find(GObjChar_GetObjectID((CGObjChar*)pOwner)) != m_mapMarket.end())
        return 0x3C14;
    if (*ppMarket)
        BSAssertFail();
    *ppMarket = m_Pool.Alloc();
    if (!*ppMarket)
        BSAssertFail();
    WORD wResult = (*ppMarket)->Open(pOwner, pMsg);
    if (wResult != 1)
    {
        (*ppMarket)->Clear();
        m_Pool.Free(*ppMarket);
        return wResult;
    }
    m_mapMarket.insert(MarketMap::value_type(GObjChar_GetObjectID((CGObjChar*)pOwner),
                                             *ppMarket));
    return 1;
}

void CFMarketManager::Close(DWORD dwOwnerID, WORD wReason)
{
    MarketMap::iterator it = m_mapMarket.find(dwOwnerID);
    if (it == m_mapMarket.end())
        return;
    CFleaMarket* pMarket = it->second;
    pMarket->Close(wReason);
    pMarket->Clear();
    // CChunkAllocatorST::Free without its NULL check.
    m_Pool.m_FreeQue.Push(pMarket);
    --m_Pool.m_nInUse;
    m_mapMarket.erase(it);
}

void CFMarketManager::OnSold(DWORD dwOwnerID)
{
    MarketMap::iterator it = m_mapMarket.find(dwOwnerID);
    if (it != m_mapMarket.end())
        it->second->OnSold();
}

void CFMarketManager::OnBought(DWORD dwOwnerID)
{
    MarketMap::iterator it = m_mapMarket.find(dwOwnerID);
    if (it != m_mapMarket.end())
        it->second->OnBought();
}
