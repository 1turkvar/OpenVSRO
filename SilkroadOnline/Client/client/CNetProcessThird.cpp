// CNetProcessThird.cpp: the third handler set of the game server's messages (see CNetProcessThird.h).
#include "CNetProcessThird.h"
#include "MsgStreamBuffer.h"
#include "CGInterface.h"                // g_pCGInterface
#include "CGlobalDataManager.h"         // g_GlobalDataManager: the item mall stock
#include "Data/CShopItemStockQuantity.h"
#include "CTextStringManager.h"         // g_TextStringManager
#include "CIGIDObject.h"
#include "BSLib/BSDebug.h"              // BSDebugOutput

// --- unported callees ---
// 0x777F20 (CGInterface, index SendMessageByType).
extern void (__thiscall* CGInterface_SendMessageByType)(CGInterface* pInterface, int nType, DWORD dwId, int bSet,
                                                        DWORD dwValue1, DWORD dwValue2, BYTE byValue,
                                                        BYTE byKind);                            // 0x777F20
// 0x799B90 (CGInterface, index ToggleIcon165): show / hide icon 165 of window 158.
extern void (__thiscall* CGInterface_ToggleIcon165)(CGInterface* pInterface, BYTE bShow);        // 0x799B90
// CIFMagicStateBoard (unported; interface panel 22): the skill / item state maps (the original passes
// the board in esi).
extern void (__thiscall* CIFMagicStateBoard_AddSkillStateMapping)(CIFWnd* pBoard, DWORD dwId, DWORD dwKey,
                                                                  BYTE byCount);                // 0x805230
extern void (__thiscall* CIFMagicStateBoard_AddItemStateMapping)(CIFWnd* pBoard, DWORD dwId, DWORD dwKey); // 0x805290
extern void (__thiscall* CIFMagicStateBoard_RemoveSkillStateMapping)(CIFWnd* pBoard, DWORD dwKey);  // 0x8052F0
extern void (__thiscall* CIFMagicStateBoard_RemoveItemStateMapping)(CIFWnd* pBoard, DWORD dwKey);   // 0x805360
extern void (__thiscall* CIFMagicStateBoard_RefreshSkillStateCount)(CIFWnd* pBoard, DWORD dwFirst,
                                                                    DWORD dwSecond);              // 0x805480
// 0x5359C0 (CIEventRuntimeObj, inside UpdateVisualState 0x535750): the event object shows byState.
extern void (__thiscall* CIEventRuntimeObj_SetVisualState)(CIGIDObject* pObject, BYTE byState);  // 0x5359C0

namespace
{
    const BYTE  STOCK_RESULT_OK         = 1;        // OnStockQuantityUpdate results
    const BYTE  STOCK_RESULT_ERROR      = 2;
    const BYTE  RESULT_OK               = 1;        // the result byte of most answers
    const BYTE  RESULT_ERROR            = 2;
    const DWORD kSystemMessageColor     = 0xFFDBC99B;
    const int   CONTROL_MAGIC_STATE_BOARD = 22;     // CGInterface panel: CIFMagicStateBoard (0x799860)
    const int   INTERFACE_MESSAGE_ICON  = 4;        // CGInterface_SendMessageByType types
    const int   INTERFACE_MESSAGE_STATE = 5;
    const int   INTERFACE_MESSAGE_TICKET = 13;
    const WORD  ERROR_TRAINING_CAMP_WITH_VALUE = 0x681D;
    const BYTE  EVENT_OBJECT_STATE      = 16;

    CIFWnd* MagicStateBoard()
    {
        return g_pCGInterface->m_windows.FindValueByKey(CONTROL_MAGIC_STATE_BOARD, true);
    }

    // Result 2 carries a WORD text id shown as a system message of nType; other results nothing.
    void ShowResult2Error(CMsgStreamBuffer* pMsg, int nType)
    {
        BYTE byResult = 0;
        *pMsg >> byResult;
        if ( byResult != RESULT_ERROR )
            return;
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(nType, wError, kSystemMessageColor, 0, 1);
    }

    // Every result but 1 carries a WORD text id shown as a system message of nType.
    void ShowResultError(CMsgStreamBuffer* pMsg, int nType)
    {
        BYTE byResult = 0;
        *pMsg >> byResult;
        if ( byResult == RESULT_OK )
            return;
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(nType, wError, kSystemMessageColor, 0, 1);
    }

    // RegisterPacketHandlers: the table of the original, in its insert order (a NULL handler is one of
    // the original's handlers not ported yet; its address follows).
    struct SPacketHandlerEntry
    {
        WORD wOpcode;
        CNetProcessThird::PFN_PACKET_HANDLER pfnHandler;
    };
    const SPacketHandlerEntry kPacketHandlers[] =
    {
        { 0x3209, &CNetProcessThird::OnInterfaceIconSet },  // 0x898F80
        { 0x320A, &CNetProcessThird::OnInterfaceIconSet },  // 0x898FF0
        { 0x320B, &CNetProcessThird::OnInterfaceIconCleared },  // 0x899060
        { 0xB11A, NULL },  // 0x8990C0
        { 0x3159, &CNetProcessThird::OnSkillStateAdded },  // 0x8992B0
        { 0x315A, &CNetProcessThird::OnSkipStateRecord },  // 0x899350
        { 0x315B, &CNetProcessThird::OnSkillStateRemoved },  // 0x8993B0
        { 0x315C, &CNetProcessThird::OnItemStateAdded },  // 0x899480
        { 0x315D, &CNetProcessThird::OnSkipThreeDwords },  // 0x8994E0
        { 0x315E, &CNetProcessThird::OnItemStateRemoved },  // 0x899530
        { 0x3161, &CNetProcessThird::OnSkillStateCount },  // 0x899420
        { 0xB15F, NULL },  // 0x89B660
        { 0xB160, &CNetProcessThird::OnSkipResultB160 },  // 0x899580
        { 0x325C, NULL },  // 0x899CF0
        { 0x325D, NULL },  // 0x899E60
        { 0x325E, NULL },  // 0x89F710
        { 0xB121, &CNetProcessThird::OnStockQuantityUpdate },
        { 0xB30D, NULL },  // 0x89C3A0
        { 0xB168, &CNetProcessThird::OnResult2Error1 },  // 0x8995E0
        { 0xB470, NULL },  // 0x899630
        { 0x3C81, NULL },  // 0x8986C0
        { 0xB471, &CNetProcessThird::OnTrainingCampResult },  // 0x899730
        { 0xB472, &CNetProcessThird::OnResult2Error29ClearWait },  // 0x8997A0
        { 0xB473, &CNetProcessThird::OnResult2Error29 },  // 0x899800
        { 0xB474, &CNetProcessThird::OnResult2Error29 },  // 0x899850
        { 0xB475, &CNetProcessThird::OnResult2Error29 },  // 0x8998A0
        { 0xB476, &CNetProcessThird::OnResult2Error29 },  // 0x8998F0
        { 0xB477, &CNetProcessThird::OnTrainingCampNoticeUpdated },  // 0x899940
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
        { 0x34E1, &CNetProcessThird::OnEventIconState },  // 0x89A540
        { 0x34F2, NULL },  // 0x89DBF0
        { 0xB519, NULL },  // 0x89A590
        { 0x751A, NULL },  // 0x89F010
        { 0xB51A, &CNetProcessThird::OnResultError35 },  // 0x89A6C0
        { 0xB51C, &CNetProcessThird::OnResult2Error13 },  // 0x89A710
        { 0xB51D, &CNetProcessThird::OnResultError1 },  // 0x89A760
        { 0x351E, &CNetProcessThird::OnEventObjectState },  // 0x89A7B0
        { 0xB50C, NULL },  // 0x89A820
        { 0xB50E, NULL },  // 0x8A38A0
        { 0xB507, &CNetProcessThird::OnOpenMarketClosed },  // 0x89A9A0
        { 0xB508, NULL },  // 0x8A31D0
        { 0xB509, NULL },  // 0x89AA00
        { 0x350D, NULL },  // 0x8A3470
        { 0xB506, NULL },  // 0x89AB50
        { 0xB50A, NULL },  // 0x89AC00
        { 0xB50B, NULL },  // 0x89AD90
        { 0x3530, NULL },  // 0x89AE80
        { 0x3531, &CNetProcessThird::OnOpenMarketTicketTime },  // 0x89AFA0
        { 0x3532, NULL },  // 0x89B000
    };
    C_ASSERT(sizeof(kPacketHandlers) / sizeof(kPacketHandlers[0]) == 62);
}

// 0x8A4820
CNetProcessThird::CNetProcessThird()
    : m_pChunkStream(NULL)
{
    RegisterPacketHandlers();
    RegisterWithCurrentProcess(1);
    m_pChunkStream = new CMsgStreamBuffer();
}

// 0x89C2C0 (deleting 0x89C380)
CNetProcessThird::~CNetProcessThird()
{
    UnregisterFromCurrentProcess();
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

// 0x898F80 [0x3209], 0x898FF0 [0x320A] (two copies)
void CNetProcessThird::OnInterfaceIconSet(CMsgStreamBuffer* pMsg)
{
    DWORD dwUnused = 0;
    DWORD dwValue = 0;
    DWORD dwId = 0;
    *pMsg >> dwUnused;
    *pMsg >> dwValue;
    *pMsg >> dwId;
    CGInterface_SendMessageByType(g_pCGInterface, INTERFACE_MESSAGE_ICON, dwId, 1, dwValue, 0, 1, 0);
}

// 0x899060 [0x320B]
void CNetProcessThird::OnInterfaceIconCleared(CMsgStreamBuffer* pMsg)
{
    DWORD dwUnused = 0;
    DWORD dwId = 0;
    *pMsg >> dwUnused;
    *pMsg >> dwId;
    CGInterface_SendMessageByType(g_pCGInterface, INTERFACE_MESSAGE_ICON, dwId, 0, 0, 0, 1, 0);
}

// 0x8992B0 [0x3159]
void CNetProcessThird::OnSkillStateAdded(CMsgStreamBuffer* pMsg)
{
    DWORD dwId = 0;
    DWORD dwValue = 0;
    DWORD dwKey = 0;
    BYTE  byCount = 0;
    *pMsg >> dwId;
    *pMsg >> dwValue;
    *pMsg >> dwKey;
    *pMsg >> byCount;
    CIFMagicStateBoard_AddSkillStateMapping(MagicStateBoard(), dwId, dwKey, byCount);
    CGInterface_SendMessageByType(g_pCGInterface, INTERFACE_MESSAGE_STATE, dwId, 1, dwValue, 0, 1, 0);
}

// 0x899350 [0x315A]: three DWORDs and a byte, dropped.
void CNetProcessThird::OnSkipStateRecord(CMsgStreamBuffer* pMsg)
{
    DWORD adwValue[3] = { 0, 0, 0 };
    BYTE  byValue = 0;
    *pMsg >> adwValue[0];
    *pMsg >> adwValue[1];
    *pMsg >> adwValue[2];
    *pMsg >> byValue;
}

// 0x8993B0 [0x315B]
void CNetProcessThird::OnSkillStateRemoved(CMsgStreamBuffer* pMsg)
{
    DWORD dwId = 0;
    DWORD dwKey = 0;
    *pMsg >> dwId;
    *pMsg >> dwKey;
    CIFMagicStateBoard_RemoveSkillStateMapping(MagicStateBoard(), dwKey);
    CGInterface_SendMessageByType(g_pCGInterface, INTERFACE_MESSAGE_STATE, dwId, 0, 0, 0, 1, 0);
}

// 0x899420 [0x3161]
void CNetProcessThird::OnSkillStateCount(CMsgStreamBuffer* pMsg)
{
    DWORD dwFirst = 0;
    DWORD dwSecond = 0;
    *pMsg >> dwFirst;
    *pMsg >> dwSecond;
    CIFMagicStateBoard_RefreshSkillStateCount(MagicStateBoard(), dwFirst, dwSecond);
}

// 0x899480 [0x315C]
void CNetProcessThird::OnItemStateAdded(CMsgStreamBuffer* pMsg)
{
    DWORD dwId = 0;
    DWORD dwUnused = 0;
    DWORD dwKey = 0;
    *pMsg >> dwId;
    *pMsg >> dwUnused;
    *pMsg >> dwKey;
    CIFMagicStateBoard_AddItemStateMapping(MagicStateBoard(), dwId, dwKey);
}

// 0x8994E0 [0x315D]: three DWORDs, dropped.
void CNetProcessThird::OnSkipThreeDwords(CMsgStreamBuffer* pMsg)
{
    DWORD adwValue[3] = { 0, 0, 0 };
    *pMsg >> adwValue[0];
    *pMsg >> adwValue[1];
    *pMsg >> adwValue[2];
}

// 0x899530 [0x315E]
void CNetProcessThird::OnItemStateRemoved(CMsgStreamBuffer* pMsg)
{
    DWORD dwUnused = 0;
    DWORD dwKey = 0;
    *pMsg >> dwUnused;
    *pMsg >> dwKey;
    CIFMagicStateBoard_RemoveItemStateMapping(MagicStateBoard(), dwKey);
}

// 0x899580 [0xB160]: result 1 two DWORDs, 2 a byte; all dropped.
void CNetProcessThird::OnSkipResultB160(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        DWORD dwValue = 0;
        *pMsg >> dwValue;
        *pMsg >> dwValue;
    }
    else if ( byResult == RESULT_ERROR )
    {
        BYTE byValue = 0;
        *pMsg >> byValue;
    }
}

// 0x8995E0 [0xB168]
void CNetProcessThird::OnResult2Error1(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 1);
}

// 0x899730 [0xB471]: result 2 an error (29); the error 0x681D carries a DWORD (dropped).
void CNetProcessThird::OnTrainingCampResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != RESULT_ERROR )
        return;
    WORD wError = 0;
    *pMsg >> wError;
    g_pCGInterface->ShowSystemMessage(29, wError, kSystemMessageColor, 0, 1);
    if ( wError == ERROR_TRAINING_CAMP_WITH_VALUE )
    {
        DWORD dwValue = 0;
        *pMsg >> dwValue;
    }
}

// 0x8997A0 [0xB472]: result 2 clears the interface wait flag (+0x509) and shows the error (29).
void CNetProcessThird::OnResult2Error29ClearWait(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != RESULT_ERROR )
        return;
    g_pCGInterface->m_by509 = 0;                // inline setter 0x777BD0
    WORD wError = 0;
    *pMsg >> wError;
    g_pCGInterface->ShowSystemMessage(29, wError, kSystemMessageColor, 0, 1);
}

// 0x899800 [0xB473], 0x899850 [0xB474], 0x8998A0 [0xB475], 0x8998F0 [0xB476] (four copies)
void CNetProcessThird::OnResult2Error29(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 29);
}

// 0x899940 [0xB477]: result 1 the training camp notice was updated, 2 an error (29).
void CNetProcessThird::OnTrainingCampNoticeUpdated(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_TC_COMMON_KNOW_REMIND_UPDATE"));
    }
    else if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(29, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x89A540 [0x34E1]: 1 shows the icon of window 158, 0 hides it and empties the global data map +0x764.
void CNetProcessThird::OnEventIconState(CMsgStreamBuffer* pMsg)
{
    BYTE byState = 0;
    *pMsg >> byState;
    if ( byState == 1 )
    {
        CGInterface_ToggleIcon165(g_pCGInterface, 1);
    }
    else if ( byState == 0 )
    {
        CGInterface_ToggleIcon165(g_pCGInterface, 0);
        g_GlobalDataManager.ClearEntryMap764();
    }
}

// 0x89A6C0 [0xB51A]
void CNetProcessThird::OnResultError35(CMsgStreamBuffer* pMsg)
{
    ShowResultError(pMsg, 35);
}

// 0x89A710 [0xB51C]
void CNetProcessThird::OnResult2Error13(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 13);
}

// 0x89A760 [0xB51D]
void CNetProcessThird::OnResultError1(CMsgStreamBuffer* pMsg)
{
    ShowResultError(pMsg, 1);
}

// 0x89A7B0 [0x351E]: kind 16 sets the state of an event object.
void CNetProcessThird::OnEventObjectState(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byKind = 0;
    BYTE  byState = 0;
    *pMsg >> dwGID;
    *pMsg >> byKind;
    *pMsg >> byState;
    if ( byKind != EVENT_OBJECT_STATE )
        return;
    if ( CIGIDObject* pObject = CIGIDObject::GetGidObject(dwGID) )
        CIEventRuntimeObj_SetVisualState(pObject, byState);
}

// 0x89A9A0 [0xB507]: result 1 the open market interaction closed (a trace), 2 an error (34).
void CNetProcessThird::OnOpenMarketClosed(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        // "consignment closed _ interaction closed -Close-" (EUC-KR)
        BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xc1\xbe\xb7\xe1 _ \xc0\xce\xc5\xcd\xb7\xba\xbc\xc7 \xc1\xbe\xb7\xe1 -Close-");
    }
    else if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(34, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x89AFA0 [0x3531]: the time of a consignment ticket item.
void CNetProcessThird::OnOpenMarketTicketTime(CMsgStreamBuffer* pMsg)
{
    // "consignment paid item update -TicketTimeUpdate-" (EUC-KR)
    BSDebugOutput("\xc0\xa7\xc5\xb9\xc6\xc7\xb8\xc5 \xc0\xaf\xb7\xe1 \xbe\xc6\xc0\xcc\xc5\xdb \xbe\xf7\xb5\xa5\xc0\xcc\xc6\xae -TicketTimeUpdate-");
    DWORD dwId = 0;
    DWORD dwValue = 0;
    *pMsg >> dwId;
    *pMsg >> dwValue;
    CGInterface_SendMessageByType(g_pCGInterface, INTERFACE_MESSAGE_TICKET, dwId, 1, dwValue, 0, 1, 0);
}
