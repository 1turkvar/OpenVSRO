#include "GameServer/TradeMgr.h"

#include <math.h>

#include <new>
#include <string>

#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "GameServer/AQStorageUpdater.h"
#include "GameServer/AQTimedJob.h"
#include "GameServer/BuyBackList.h"
#include "GameServer/CharData.h"
#include "GameServer/ClientConfig.h"
#include "GameServer/FleaMarket.h"
#include "GameServer/GItem.h"
#include "GameServer/GameMath.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/LogBuilder.h"
#include "GameServer/MainProcess.h"
#include "GameServer/MsgStream.h"
#include "GameServer/ObjRelation.h"
#include "GameServer/Transaction.h"

// The static objects of TradeMgr.cpp.
CTradeMgr* g_pTradeMgr = NULL;              // 0xD6A95C
namespace
{
CTradeMgr s_TradeMgr;                       // 0xCCEE3C
}

namespace
{

const char s_szSourceFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\TradeMgr.cpp";

// A failed check of a player to InteractionAbuser.log.
void LogAbuser(const char* pszFunction, int nLine, CGObjPC* pPC)
{
    File_LogPrintf("InteractionAbuser.log", "%s, %s, %d, %s", pszFunction, s_szSourceFile, nLine,
                   GObjPC_GetName(pPC));
}

// The stream 0xCD3A80 is the game server's 0x18-byte CMsgStream (+14 the source, 0xCD3A94).
CMsgStream& GetPCDataMsgStream()
{
    return static_cast<CMsgStream&>(g_PCDataStream);
}

// The distance limit of an established trade (0xB460DC).
const float TRADE_MAX_DISTANCE = 320.0f;

} // namespace

// ---------------------------------------------------------------------------------------------
// TRADE_SIDE / TRADE_INFO (trade_p2p)

void TRADE_SIDE::WriteItems(CMsg* pMsg, BOOL bWithSlot) const
{
    BYTE byCount = (BYTE)listItem.size();
    pMsg->WriteBytes(&dwID, 4);
    pMsg->WriteBytes(&byCount, 1);

    // The shared stream is emptied and attached to the packet (sub_42C8F0).
    CMsgStream& stream = GetPCDataMsgStream();
    stream.m_pSource = NULL;
    stream.m_nWritePos = 0;
    stream.m_nReadPos = 0;
    stream.m_dw08 = 0;
    stream.m_nCapacity = 0;
    stream.m_pBuffer = NULL;
    new (&stream) CMsgStream(pMsg);

    BYTE byIndex = 0;
    for (ItemList::const_iterator it = listItem.begin(); it != listItem.end(); ++it, ++byIndex)
    {
        const trade_item* pEntry = *it;
        CGObjPC* pPC = (CGObjPC*)Game_FindObjectByID(dwID);
        if (!pPC)
            BSAssertFail();
        CPCInventory* pInventory = GObjPC_GetInventory(pPC);
        if (!pInventory)
            BSAssertFail();
        CGItem* pItem = Storage_FindItemByDBID(pInventory, pEntry->m_n10);
        if (!pItem)
            BSAssertFail();
        BYTE bySlot = Storage_FindItemSlot(pInventory, pItem);
        if (bWithSlot)
            stream.Write<BYTE>(bySlot);
        stream.Write<BYTE>(byIndex);
        GItem_WriteToStream(pItem, &stream, 1);
    }
    stream.Detach(pMsg);
}

TRADE_SIDE* TRADE_INFO::FindSide(DWORD dwID)
{
    for (int i = 0; i < 2; ++i)
    {
        if (aSide[i].dwID == dwID)
            return &aSide[i];
    }
    return NULL;
}

DWORD TRADE_INFO::GetItemCount(DWORD dwID) const
{
    for (int i = 0; i < 2; ++i)
    {
        if (aSide[i].dwID == dwID)
            return (DWORD)aSide[i].listItem.size();
    }
    return 0;
}

BOOL TRADE_INFO::RemoveItem(DWORD dwID, BYTE byIndex, __int64* pnDBID)
{
    if (byIndex == 0xFF || byIndex >= 12)
        BSAssertFail();
    TRADE_SIDE& side = aSide[dwID == aSide[1].dwID];
    if (byIndex >= side.listItem.size())
        return FALSE;
    unsigned int nIndex = 0;
    for (TRADE_SIDE::ItemList::iterator it = side.listItem.begin(); it != side.listItem.end();
         ++it, ++nIndex)
    {
        if (nIndex == byIndex)
        {
            trade_item* pItem = *it;
            *pnDBID = pItem->m_n10;
            side.listItem.erase(it);
            delete pItem;
            return TRUE;
        }
    }
    return FALSE;
}

void TRADE_INFO::SetGold(DWORD dwID, __int64 nGold)
{
    if (nGold >= 0)
        aSide[dwID == aSide[1].dwID].nGold = nGold;
}

BOOL TRADE_INFO::HasItem(DWORD dwID, __int64 nDBID) const
{
    const TRADE_SIDE& side = aSide[dwID == aSide[1].dwID];
    for (TRADE_SIDE::ItemList::const_iterator it = side.listItem.begin();
         it != side.listItem.end(); ++it)
    {
        if ((*it)->m_n10 == nDBID)
            return TRUE;
    }
    return FALSE;
}

BOOL TRADE_INFO::BothPresent() const
{
    return aSide[0].dwID && aSide[1].dwID && Game_FindObjectByID(aSide[0].dwID)
        && Game_FindObjectByID(aSide[1].dwID);
}

BOOL TRADE_INFO::VerifyLoadedItemValidity() const
{
    if (!BothPresent())
        return FALSE;
    for (int i = 0; i < 2; ++i)
    {
        const TRADE_SIDE& side = aSide[i];
        for (TRADE_SIDE::ItemList::const_iterator it = side.listItem.begin();
             it != side.listItem.end(); ++it)
        {
            const trade_item* pEntry = *it;
            if (!pEntry)
                return FALSE;
            CGObjPC* pPC = (CGObjPC*)Game_FindObjectByID(side.dwID);
            if (!pPC)
                BSAssertFail();
            CPCInventory* pInventory = GObjPC_GetInventory(pPC);
            if (!pInventory)
                BSAssertFail();
            CGItem* pItem = Storage_FindItemByDBID(pInventory, pEntry->m_n10);
            if (!pItem)
                return FALSE;
            if (GItem_Slot224(pItem) != pEntry->m_n10)
                return FALSE;

            // A pet summon item (TypeID 3/2/1/1 or 3/2/1/2, not bionic) whose pet is out.
            WORD wBuffer;
            WORD wTypeID = *GObj_GetTID(pItem, &wBuffer);
            if (!(wTypeID & 2) && (wTypeID & 0x1C) == 0x0C && (wTypeID & 0x60) == 0x40
                && (wTypeID & 0x780) == 0x80)
            {
                WORD wTypeID4 = (WORD)(wTypeID >> 11);
                if ((wTypeID4 == 2 || wTypeID4 == 1)
                    && GObjPC_FindCOS(pPC, (DWORD)GItem_GetRecord(pItem)->Data))
                {
                    File_LogPrintf("InteractionAbuser.log", "%s, %s, %d, CharID:%d",
                                   "trade_p2p::VerifyLoadedItemValidity", s_szSourceFile, 142,
                                   GObjPC_GetCharID64(pPC));
                    return FALSE;
                }
            }
        }
    }
    return TRUE;
}

BOOL TRADE_INFO::AssignReceiverSlots()
{
    CGObjPC* apPC[2];
    apPC[0] = (CGObjPC*)Game_FindObjectByID(aSide[0].dwID);
    apPC[1] = (CGObjPC*)Game_FindObjectByID(aSide[1].dwID);
    for (int i = 0; i < 2; ++i)
    {
        CPCInventory* pInventory = GObjPC_GetInventory(apPC[i == 0]);
        TRADE_SIDE& side = aSide[i != 0];
        if (side.listItem.size()
            > (unsigned int)GStorage_CountEmptySlot((CGStorage*)pInventory, 13, -1))
            return FALSE;
        int nFirstSlot = 13;
        for (TRADE_SIDE::ItemList::iterator it = side.listItem.begin();
             it != side.listItem.end(); ++it)
        {
            trade_item* pEntry = *it;
            BYTE bySlot = Inventory_FindFreeSlot(pInventory, nFirstSlot);
            if (bySlot == 0xFF)
                return FALSE;
            pEntry->m_by09 = bySlot;
            nFirstSlot = bySlot + 1;
        }
    }
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// CTradeMgr

CTradeMgr::CTradeMgr()
{
    m_dwLastTradeID = 0;
}

CTradeMgr::~CTradeMgr()
{
    DeleteAll();
}

void CTradeMgr::DeleteAll()
{
    for (TradeMap::iterator it = m_mapTrade.begin(); it != m_mapTrade.end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_mapTrade.clear();
}

WORD CTradeMgr::FindTrade(CGObjPC* pPC, TRADE_INFO** ppTrade)
{
    DWORD dwTradeID = GObjPC_GetTradeID(pPC);
    if (!dwTradeID)
        return 0x181B;
    TradeMap::iterator it = m_mapTrade.find(dwTradeID);
    if (it == m_mapTrade.end())
        return 0x181B;
    TRADE_INFO* pTrade = it->second;
    *ppTrade = pTrade;
    DWORD dwID = GObjChar_GetObjectID((CGObjChar*)pPC);
    if (pTrade->aSide[0].dwID == dwID || pTrade->aSide[1].dwID == dwID)
        return 1;
    return 0x1825;
}

BOOL CTradeMgr::IsParticipant(DWORD dwTradeID, DWORD dwObjectID)
{
    TradeMap::iterator it = m_mapTrade.find(dwTradeID);
    if (it == m_mapTrade.end())
        return FALSE;
    TRADE_INFO* pTrade = it->second;
    return pTrade->aSide[0].dwID == dwObjectID || pTrade->aSide[1].dwID == dwObjectID;
}

WORD CTradeMgr::OpenTradeSession(CGObjPC* pRequester, DWORD dwTargetID, DWORD* pdwTradeID)
{
    if (GObjPC_CanStartTrade(pRequester) != 1)
        BSAssertFail();
    if (!GObjPC_CanStartTrade(pRequester))
    {
        LogAbuser("CTradeMgr::OpenTradeSession", 236, pRequester);
        return 0x1811;
    }
    CGObjChar* pTargetChar = Game_FindObjectByID(dwTargetID);
    if (!pTargetChar || !GObjChar_IsPC(pTargetChar))
        return 3;
    CGObjPC* pTarget = (CGObjPC*)pTargetChar;
    if (!GObjPC_CanStartTrade(pTarget))
        return 0x181E;

    if (++m_dwLastTradeID == 0)
        m_dwLastTradeID = 1;
    *pdwTradeID = m_dwLastTradeID;
    if (m_mapTrade.find(*pdwTradeID) != m_mapTrade.end())
        return 0x1811;
    if (!Trs_PostWaitResponse(1, 0, pTargetChar, GObjChar_GetObjectID((CGObjChar*)pRequester),
                              *pdwTradeID, 0, 0, 0))
        return 2;

    TRADE_INFO* pTrade = new TRADE_INFO;
    pTrade->dw00 = *pdwTradeID;
    pTrade->dw04 = 1;
    pTrade->n88 = TRADE_CONTEXT_EXCHANGE;
    std::string strName;
    for (int i = 0; i < 2; ++i)
    {
        CGObjPC* pPC = i ? pTarget : pRequester;
        DWORD dwID = GObjChar_GetObjectID((CGObjChar*)pPC);
        strName.assign(GObjPC_GetName(pPC));
        DWORD dwCharID = GObjPC_GetCharID(pPC);
        DWORD dwSideStep = i ? 0 : 1;
        TRADE_SIDE& side = pTrade->aSide[i];
        side.dwID = dwID;
        side.strName.assign(strName, 0, std::string::npos);
        side.dw20 = dwCharID;
        side.dw24 = dwSideStep;
    }
    m_mapTrade.insert(TradeMap::value_type(*pdwTradeID, pTrade));

    GObjChar_GetStateBlock((CGObjChar*)pRequester)[6] = 1;
    GObjPC_SetTradeID(pRequester, *pdwTradeID);
    GObjChar_GetStateBlock(pTargetChar)[6] = 1;
    GObjPC_SetTradeID(pTarget, *pdwTradeID);
    GetSingleton_CLogBuilder()->LogItem((CGObjChar*)pRequester, pTargetChar, 50, 0xFF, 0xFF, 0,
                                        0, NULL, NULL, 0);
    GetSingleton_CLogBuilder()->LogItem(pTargetChar, (CGObjChar*)pRequester, 51, 0xFF, 0xFF, 0,
                                        0, NULL, NULL, 0);
    return 1;
}

void CTradeMgr::EstablishTradeSession(DWORD dwTargetID, DWORD dwTradeID)
{
    CGObjPC* apPC[2] = { NULL, NULL };
    WORD wError;
    TradeMap::iterator it = m_mapTrade.find(dwTradeID);
    if (it == m_mapTrade.end())
    {
        wError = 0x181B;
    }
    else
    {
        TRADE_INFO* pTrade = it->second;
        if (pTrade->aSide[0].dwID != dwTargetID && pTrade->aSide[1].dwID != dwTargetID)
        {
            wError = 0x1825;
        }
        else if (pTrade->dw04 != 1)
        {
            wError = 0x181F;
        }
        else if (!pTrade->BothPresent())
        {
            wError = 0x1827;
        }
        else
        {
            wError = 0;
            for (int i = 0; i < 2; ++i)
            {
                apPC[i] = (CGObjPC*)Game_FindObjectByID(pTrade->aSide[i].dwID);
                if (!apPC[i])
                {
                    wError = 0x1827;
                    break;
                }
            }
            if (!wError)
            {
                const float* pPos1 = GObjChar_GetPlacePos((CGObjChar*)apPC[1]);
                const float* pPos0 = GObjChar_GetPlacePos((CGObjChar*)apPC[0]);
                float afTo[3] = { pPos1[0], pPos1[1], pPos1[2] };
                float afFrom[3] = { pPos0[0], pPos0[1], pPos0[2] };
                WORD wRegion1;
                WORD wRegion0;
                const WORD* pRegion1 = GObjChar_GetRegionID((CGObjChar*)apPC[1], &wRegion1);
                const WORD* pRegion0 = GObjChar_GetRegionID((CGObjChar*)apPC[0], &wRegion0);
                float afOffset[3];
                Region_GetOffset(afOffset, afTo, afFrom, pRegion0, pRegion1);
                float fLengthSq = afOffset[1] * afOffset[1] + afOffset[0] * afOffset[0]
                    + afOffset[2] * afOffset[2];
                if (!(sqrt((double)fLengthSq) < TRADE_MAX_DISTANCE))
                {
                    wError = 4;
                }
                else
                {
                    pTrade->dw04 = 2;
                    for (int i = 0; i < 2; ++i)
                    {
                        CGObjPC* pPC = apPC[i];
                        pTrade->aSide[i].dw24 = 2;
                        BYTE* pState = GObjChar_GetStateBlock((CGObjChar*)pPC);
                        if (pState[6] != 1)
                        {
                            LogAbuser("CTradeMgr::EstablishTradeSession", 377, pPC);
                            wError = 0x1811;
                            break;
                        }
                        GObjPC_Slot426(pPC);
                        pState[6] = 2;
                        GObjPC_SetTradeID(pPC, dwTradeID);
                        CMsg* pMsg;
                        if (i == 0)
                        {
                            pMsg = GObjPC_AllocClientMsg(pPC, 0xB081);
                            BYTE byResult = 1;
                            pMsg->WriteBytes(&byResult, 1);
                            pMsg->WriteBytes(&pTrade->aSide[1].dwID, 4);
                        }
                        else
                        {
                            pMsg = GObjPC_AllocClientMsg(pPC, 0x3085);
                            pMsg->WriteBytes(&pTrade->aSide[0].dwID, 4);
                        }
                        GObjPC_SendClientMsg(pPC, pMsg);
                        GetSingleton_CLogBuilder()->LogItem((CGObjChar*)pPC, NULL, 52, 0xFF, 0xFF,
                                                            0, 0, NULL, NULL, 0);
                    }
                    if (!wError)
                        return;
                }
            }
        }
    }
    CloseTradeSession(dwTargetID, dwTradeID, wError);
}

WORD CTradeMgr::SetSideStep(CGObjPC* pPC, DWORD dwStep, DWORD dwSideStep, TRADE_INFO** ppTrade,
                            CGObjPC** ppOther, BOOL* pbBoth)
{
    DWORD dwID = GObjChar_GetObjectID((CGObjChar*)pPC);
    WORD wResult = FindTrade(pPC, ppTrade);
    if (wResult != 1)
        return wResult;
    TRADE_INFO* pTrade = *ppTrade;
    if (pTrade->dw04 != dwStep)
        return 0x181F;

    DWORD dwOtherID = 0;
    for (int i = 0; i < 2; ++i)
    {
        if (pTrade->aSide[i].dwID != dwID)
        {
            dwOtherID = pTrade->aSide[i].dwID;
            break;
        }
    }
    if (!dwOtherID || dwOtherID == dwID)
        BSAssertFail();
    *ppOther = (CGObjPC*)Game_FindObjectByID(dwOtherID);
    if (!*ppOther)
        return 0x1820;

    int nSide = 0;
    while (pTrade->aSide[nSide].dwID != dwID)
    {
        if (++nSide >= 2)
        {
            BSAssertFail();
            return 2;
        }
    }
    pTrade->aSide[nSide].dw24 = dwSideStep;
    int nCount = pTrade->aSide[0].dw24 == dwSideStep;
    if (pTrade->aSide[1].dw24 == dwSideStep)
        ++nCount;
    *pbBoth = nCount == 2;
    return 1;
}

WORD CTradeMgr::ConfirmTrade(CGObjPC* pPC)
{
    TRADE_INFO* pTrade = NULL;
    CGObjPC* pOther = NULL;
    BOOL bBoth = FALSE;
    WORD wResult = SetSideStep(pPC, 2, 3, &pTrade, &pOther, &bBoth);
    if (wResult != 1)
        return wResult;
    if (bBoth == 1)
        pTrade->dw04 = 3;
    if (!pPC)
        return 2;
    DWORD dwID = GObjChar_GetObjectID((CGObjChar*)pPC);
    if (!dwID)
        return 2;
    wResult = SendSideItems(pTrade, dwID, 0);
    if (wResult != 1)
        return wResult;

    CMsg* pMsg = GObjPC_AllocClientMsg(pOther, 0x3089);
    __int64 nGold = pTrade->aSide[pTrade->aSide[1].dwID == dwID].nGold;
    BYTE byKind = 2;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&nGold, 8);
    GObjPC_SendClientMsg(pOther, pMsg);
    GObjPC_SendClientMsg(pOther, GObjPC_AllocClientMsg(pOther, 0x3086));
    return wResult;
}

WORD CTradeMgr::Exchange(CGObjPC* pPC)
{
    TRADE_INFO* pTrade = NULL;
    CGObjPC* pOther = NULL;
    BOOL bBoth = FALSE;
    WORD wResult = SetSideStep(pPC, 3, 4, &pTrade, &pOther, &bBoth);
    if (wResult != 1)
        return wResult;
    if (!pTrade)
        return 0x181C;
    if (!bBoth)
        return 1;
    if (!pTrade->VerifyLoadedItemValidity())
        return 0x1841;
    if (GObjChar_GetStateBlock((CGObjChar*)pPC)[6] != 2)
    {
        LogAbuser("CTradeMgr::Exchange", 538, pPC);
        return 0x1811;
    }
    if (GObjChar_GetStateBlock((CGObjChar*)pOther)[6] != 2)
    {
        LogAbuser("CTradeMgr::Exchange", 544, pOther);
        return 0x1811;
    }
    if (!Game_FindObjectByID(pTrade->aSide[0].dwID) || !Game_FindObjectByID(pTrade->aSide[1].dwID))
        BSAssertFail();
    if (!pTrade->HasContent())
        return 0x1823;

    // Each player needs the empty inventory slots for the items of the other side, and his
    // gold plus what he gains must not become negative.
    CGObjPC* apPC[2] = { NULL, NULL };
    __int64 anGain[2];
    for (int i = 0; i < 2; ++i)
    {
        int nOther = i == 0;
        CGObjPC* pSidePC = (CGObjPC*)Game_FindObjectByID(pTrade->aSide[i].dwID);
        apPC[i] = pSidePC;
        GObjPC_Slot157(pSidePC, 0x80, 0);
        unsigned int nEmpty = (unsigned int)GStorage_CountEmptySlot(
            (CGStorage*)GObjPC_GetInventory(pSidePC), 13, -1);
        if (nEmpty < pTrade->aSide[nOther].listItem.size())
            return 0x1841;
        __int64 nGain = pTrade->aSide[nOther].nGold - pTrade->aSide[i].nGold;
        if (GObjPC_GetRecord(pSidePC)->RemainGold + nGain < 0)
            return 0x1841;
        anGain[i] = nGain;
    }
    pTrade->aSide[0].nGold = anGain[0];
    pTrade->aSide[1].nGold = anGain[1];
    if (!pTrade->AssignReceiverSlots())
    {
        LogPrintf(0x2000000,
                  "Exchange(): exchange bay corrupted! trade session will be terminated!");
        return 0x1841;
    }

    pTrade->dw04 = 5;
    if (!TradeInfo_Verify(pTrade))
    {
        LogAbuser("CTradeMgr::Exchange", 615, pPC);
        LogAbuser("CTradeMgr::Exchange", 616, pOther);
        return 0x1811;
    }

    AQ_ItemXChanger* pJob = AQ_ItemXChanger::Alloc();
    if (pJob->Init(NULL, pTrade))
    {
        CTask* pTask = GetSingleton_CMainProcess()->m_apOverlapTask[1];
        if (GetSingleton_CMainProcess()->PostJobToTask(pJob, pTask))
            return 1;
        // BUG(GS-353): the job that could not be posted is never given back to its pool.
    }
    else
    {
        pJob->ReturnToPool();
        // BUG(GS-354): the failed initialisation is logged as a failed post as well.
        LogPrintf(0x2000000,
                  "Exchange(): Failed To Initialize AQ_ItemXChanger. This trading session will "
                  "be terminated abnormaly! [CharDBIDs: %d, %d]",
                  pTrade->aSide[0].dw20, pTrade->aSide[1].dw20);
    }
    LogPrintf(0x2000000,
              "Exchange(): failed to post AQ_ItemXChanger. both of participants will be logout! "
              "[CharDBIDs: %d, %d]",
              pTrade->aSide[0].dw20, pTrade->aSide[1].dw20);
    for (int i = 0; i < 2; ++i)
        GObjPC_Disconnect(apPC[i], 4);
    CloseTradeSession(0, pTrade->dw00, 0x1811);
    return 0x1811;
}
