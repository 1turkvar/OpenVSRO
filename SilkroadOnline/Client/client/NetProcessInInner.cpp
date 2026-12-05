// NetProcessInInner.cpp (D:\vss-od\Silkroad\Client\client\NetProcessInInner.cpp): the CNetProcessIn handlers of
// the chat, the stalls and the character's own state.
#include "CNetProcessIn.h"
#include "MsgStreamBuffer.h"
#include "CIGIDObject.h"
#include "CICharactor.h"
#include "CGInterface.h"                // g_pCGInterface
#include "CIFStall.h"
#include "CTextStringManager.h"         // g_TextStringManager
#include "BSLib/BSDebug.h"              // BSDebugOutput

// --- unported callees ---
// 0x7A9BB0 (CIFChatViewer, index StartChatCooldown): the chat input waits bySeconds.
extern void (__thiscall* CIFChatViewer_StartChatCooldown)(CIFWnd* pChatViewer, BYTE bySeconds);    // 0x7A9BB0
// 0xA56230 (free, index AttachHandleToActorActions): the health change nDelta (to nHealth) of pCharactor
// for its running skill actions.
extern void (__cdecl* AttachHandleToActorActions)(CICharactor* pCharactor, int nHealth, int nDelta); // 0xA56230

namespace
{
    const DWORD kSystemMessageColor = 0xFFDBC99B;
    const UINT  CONTROL_STALL       = 33;       // CGInterface panel: CIFStall

    // 0xDD961C (EUC-KR): "Bought the item.[%d,%d]" (logged with one argument).
    const char kStallBought[] =
        "\xB9\xB0\xB0\xC7\xC0\xBB \xB1\xB8\xB8\xC5\xC7\xDF\xBD\xC0\xB4\xCF\xB4\xD9.[%d,%d]";
}

// 0x872010 [0x302D]
void CNetProcessIn::OnChatCooldown(CMsgStreamBuffer* pMsg)
{
    BYTE bySeconds = 0;
    *pMsg >> bySeconds;
    CIFChatViewer_StartChatCooldown(g_pCGInterface->GetChatViewer(), bySeconds);
}

// 0x872500 [0xB0B4]
void CNetProcessIn::OnStallBuyResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        CIFStall* pStall = static_cast<CIFStall*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_STALL, true));
        BYTE byRow = 0;
        *pMsg >> byRow;
        BSDebugOutput(kStallBought, 1);
        if ( pStall )
            pStall->ShowRowItem(byRow);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(10, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8726E0 [0x30CF]
void CNetProcessIn::OnSkipDwordByte(CMsgStreamBuffer* pMsg)
{
    DWORD dwUnused = 0;
    BYTE  byUnused = 0;
    *pMsg >> dwUnused;
    *pMsg >> byUnused;
}

// 0x872710 [0x3011]
void CNetProcessIn::OnInterfaceByte648(CMsgStreamBuffer* pMsg)
{
    BYTE byValue = 0;
    *pMsg >> byValue;
    g_pCGInterface->m_by648 = byValue;
}

// 0x872740 [0x3058]
void CNetProcessIn::OnHealthChange(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    int   nDelta = 0;
    *pMsg >> dwGID;
    *pMsg >> nDelta;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwGID));
    if ( !pCharactor )
        return;
    const int nHealth = (int)pCharactor->GetClampedHealth();
    AttachHandleToActorActions(pCharactor, nDelta + nHealth, nDelta);
}

// 0x8727A0 [0xB05B]
void CNetProcessIn::OnTransitionCancelResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_TRANSITION_CANCEL_RESULT")->c_str());
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;                         // dropped
    }
}
