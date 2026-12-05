// CNetProcessThird.cpp: the third handler set of the game server's messages (see CNetProcessThird.h).
#include "CNetProcessThird.h"
#include "MsgStreamBuffer.h"
#include "CGFXMainFrame.h"              // g_pMainFrame: the current process
#include "CProcess.h"                   // RegisterHandler / UnregisterHandler
#include "CGInterface.h"                // g_pCGInterface
#include "CGlobalDataManager.h"         // g_GlobalDataManager: the item mall stock
#include "Data/CShopItemStockQuantity.h"

namespace
{
    const BYTE  STOCK_RESULT_OK         = 1;        // OnStockQuantityUpdate results
    const BYTE  STOCK_RESULT_ERROR      = 2;

    // RegisterPacketHandlers: the table of the original, in its insert order (a NULL handler is one of
    // the original's handlers not ported yet; its address follows).
    struct SPacketHandlerEntry
    {
        WORD wOpcode;
        CNetProcessThird::PFN_PACKET_HANDLER pfnHandler;
    };
    const SPacketHandlerEntry kPacketHandlers[] =
    {
        { 0x3209, NULL },  // 0x898F80
        { 0x320A, NULL },  // 0x898FF0
        { 0x320B, NULL },  // 0x899060
        { 0xB11A, NULL },  // 0x8990C0
        { 0x3159, NULL },  // 0x8992B0
        { 0x315A, NULL },  // 0x899350
        { 0x315B, NULL },  // 0x8993B0
        { 0x315C, NULL },  // 0x899480
        { 0x315D, NULL },  // 0x8994E0
        { 0x315E, NULL },  // 0x899530
        { 0x3161, NULL },  // 0x899420
        { 0xB15F, NULL },  // 0x89B660
        { 0xB160, NULL },  // 0x899580
        { 0x325C, NULL },  // 0x899CF0
        { 0x325D, NULL },  // 0x899E60
        { 0x325E, NULL },  // 0x89F710
        { 0xB121, &CNetProcessThird::OnStockQuantityUpdate },
        { 0xB30D, NULL },  // 0x89C3A0
        { 0xB168, NULL },  // 0x8995E0
        { 0xB470, NULL },  // 0x899630
        { 0x3C81, NULL },  // 0x8986C0
        { 0xB471, NULL },  // 0x899730
        { 0xB472, NULL },  // 0x8997A0
        { 0xB473, NULL },  // 0x899800
        { 0xB474, NULL },  // 0x899850
        { 0xB475, NULL },  // 0x8998A0
        { 0xB476, NULL },  // 0x8998F0
        { 0xB477, NULL },  // 0x899940
        { 0xB478, NULL },  // 0x89C620
        { 0x3C80, NULL },  // 0x8A2110
        { 0x3C82, NULL },  // 0x89BCC0
        { 0x3C86, NULL },  // 0x89BF00
        { 0xB483, NULL },  // 0x89B7B0
        { 0x3C87, NULL },  // 0x89BAE0
        { 0x3122, NULL },  // 0x8999B0
        { 0x34AA, NULL },  // 0x899F40
        { 0x325F, NULL },  // 0x89A0D0
        { 0x3261, NULL },  // 0x89A1A0
        { 0x34BE, NULL },  // 0x89A250
        { 0x34D2, NULL },  // 0x89F860
        { 0xB4DF, NULL },  // 0x89A310
        { 0xB4E0, NULL },  // 0x89A4C0
        { 0x34E1, NULL },  // 0x89A540
        { 0x34F2, NULL },  // 0x89DBF0
        { 0xB519, NULL },  // 0x89A590
        { 0x751A, NULL },  // 0x89F010
        { 0xB51A, NULL },  // 0x89A6C0
        { 0xB51C, NULL },  // 0x89A710
        { 0xB51D, NULL },  // 0x89A760
        { 0x351E, NULL },  // 0x89A7B0
        { 0xB50C, NULL },  // 0x89A820
        { 0xB50E, NULL },  // 0x8A38A0
        { 0xB507, NULL },  // 0x89A9A0
        { 0xB508, NULL },  // 0x8A31D0
        { 0xB509, NULL },  // 0x89AA00
        { 0x350D, NULL },  // 0x8A3470
        { 0xB506, NULL },  // 0x89AB50
        { 0xB50A, NULL },  // 0x89AC00
        { 0xB50B, NULL },  // 0x89AD90
        { 0x3530, NULL },  // 0x89AE80
        { 0x3531, NULL },  // 0x89AFA0
        { 0x3532, NULL },  // 0x89B000
    };
    C_ASSERT(sizeof(kPacketHandlers) / sizeof(kPacketHandlers[0]) == 62);

    // 0xB92970 / 0xB92990 (CObjChild helpers): the current process (when there is one) takes / drops
    // pHandler from its handler set.
    void RegisterWithCurrentProcess(CObjChild* pHandler)
    {
        if ( CProcess* pProcess = g_pMainFrame->m_pProcess )
            pProcess->RegisterHandler(pHandler, 1);
    }
    void UnregisterFromCurrentProcess(CObjChild* pHandler)
    {
        if ( CProcess* pProcess = g_pMainFrame->m_pProcess )
            pProcess->UnregisterHandler(pHandler);
    }
}

// 0x8A4820
CNetProcessThird::CNetProcessThird()
    : m_pChunkStream(NULL)
{
    RegisterPacketHandlers();
    RegisterWithCurrentProcess(this);
    m_pChunkStream = new CMsgStreamBuffer();
}

// 0x89C2C0 (deleting 0x89C380)
CNetProcessThird::~CNetProcessThird()
{
    UnregisterFromCurrentProcess(this);
    delete m_pChunkStream;
}

// 0x8A4010
void CNetProcessThird::RegisterPacketHandlers()
{
    for ( size_t i = 0; i < sizeof(kPacketHandlers) / sizeof(kPacketHandlers[0]); ++i )
    {
        if ( !kPacketHandlers[i].pfnHandler )
            continue;
        m_hashHandlers.insert(LHashMap<WORD, PFN_PACKET_HANDLER>::Type::value_type(kPacketHandlers[i].wOpcode,
                                                                                   kPacketHandlers[i].pfnHandler));
    }
}

// 0x8A1B10
int CNetProcessThird::ReturnZeroForArgument(void* pArg)
{
    CMsgStreamBuffer* pMsg = static_cast<CMsgStreamBuffer*>(pArg);
    LHashMap<WORD, PFN_PACKET_HANDLER>::Type::iterator it = m_hashHandlers.find(pMsg->m_wMsgID);
    if ( it == m_hashHandlers.end() )
        return 0;
    (this->*(it->second))(pMsg);
    return 1;
}

// 0x8A1360 [0xB121]
void CNetProcessThird::OnStockQuantityUpdate(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == STOCK_RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        return;
    }
    if ( byResult != STOCK_RESULT_OK )
        return;
    WORD wGroupId = 0;
    BYTE byCount = 0;
    *pMsg >> wGroupId;
    *pMsg >> byCount;
    for ( int i = 0; i < byCount; ++i )
    {
        DWORD dwPackageId = 0;
        WORD  wQuantity = 0;
        *pMsg >> dwPackageId;
        *pMsg >> wQuantity;
        // Every stock record of the group and package (the whole map is walked; 0x8CB8F0 / 0x986DF0 inline).
        LMap<WORD, CShopItemStockQuantity*>::Type& mapStock = g_GlobalDataManager.m_mapStockQuantity;
        for ( LMap<WORD, CShopItemStockQuantity*>::Type::iterator it = mapStock.begin(); it != mapStock.end(); ++it )
        {
            SShopItemStockQuantity& stock = it->second->m_Data;
            if ( stock.wGroupID == wGroupId && stock.nPackageID == static_cast<int>(dwPackageId) )
                stock.wQuantity = wQuantity;
        }
    }
    g_pCGInterface->ToggleNewItemMallWnd(1);
}
