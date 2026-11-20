#include "GameServer/AQItemXChanger.h"

AQ_JOB_POOL(AQ_ItemXChanger);

// ---------------------------------------------------------------------------------------------
// TRADE_SIDE / TRADE_INFO

TRADE_SIDE::TRADE_SIDE()
{
    Clear();
}

TRADE_SIDE::~TRADE_SIDE()
{
    Clear();
}

void TRADE_SIDE::Clear()
{
    dwID = 0;
    nGold = 0;
    dw20 = 0;
    dw24 = 0;
    for (ItemList::iterator it = listItem.begin(); it != listItem.end(); ++it)
    {
        if (*it)
            delete *it;
    }
    listItem.clear();
    strName.clear();
}

bool TRADE_SIDE::CopyTo(TRADE_SIDE* pDest) const
{
    pDest->dwID = dwID;
    pDest->strName.assign(strName, 0, std::string::npos);
    pDest->dw24 = dw24;
    pDest->nGold = nGold;
    pDest->dw20 = dw20;
    for (ItemList::const_iterator it = listItem.begin(); it != listItem.end(); ++it)
        pDest->listItem.push_back(new trade_item(**it));
    return false;
}

TRADE_INFO::TRADE_INFO()
{
    Reset();
}

void TRADE_INFO::Reset()
{
    dw00 = 0;
    dw04 = 0;
    for (int i = 0; i < 2; ++i)
        aSide[i].Clear();
    dw8C = 0;
    n88 = -1;
}

BOOL TRADE_INFO::HasContent() const
{
    BOOL bGold = aSide[0].nGold != 0;
    if (aSide[1].nGold)
        bGold = TRUE;
    return bGold || aSide[1].listItem.size() + aSide[0].listItem.size();
}

bool TRADE_INFO::CopyTo(TRADE_INFO* pDest) const
{
    pDest->dw00 = dw00;
    pDest->dw04 = dw04;
    pDest->n88 = n88;
    pDest->dw8C = dw8C;
    bool bResult = false;
    for (int i = 0; i < 2; ++i)
        bResult = aSide[i].CopyTo(&pDest->aSide[i]);
    return bResult;
}

// ---------------------------------------------------------------------------------------------
// AQ_ItemXChanger

AQ_ItemXChanger::AQ_ItemXChanger()
{
    m_nType = AQ_TYPE_ITEM_XCHANGER;
}

AQ_ItemXChanger::~AQ_ItemXChanger()
{
    AQ_ItemXChanger::ReleaseId();
}

void AQ_ItemXChanger::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_Trade.Reset();
    m_dwB8 = 0;
    m_dwBC = 0;
    m_anC0[0] = -1;
    m_anC0[1] = -1;
    m_anC0[2] = -1;
    m_anC0[3] = -1;
}
