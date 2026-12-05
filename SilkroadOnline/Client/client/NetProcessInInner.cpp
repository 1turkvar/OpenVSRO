// NetProcessInInner.cpp (D:\vss-od\Silkroad\Client\client\NetProcessInInner.cpp): the CNetProcessIn handlers of
// the chat, the stalls and the character's own state.
#include "CNetProcessIn.h"
#include "MsgStreamBuffer.h"
#include "CIGIDObject.h"
#include "CICharactor.h"
#include "CICUser.h"
#include "CICPlayer.h"                  // g_pLocalPlayer, g_dwLocalPlayerGID
#include "StringConvert.h"              // MultiToWide / MultiToLWString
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
    const char  kInnerSourceFile[]  = "D:\\vss-od\\Silkroad\\Client\\client\\NetProcessInInner.cpp";
    const int   ASSERT_LINE_STALL_OPENED  = 4961;   // GetGidObjectChecked lines
    const int   ASSERT_LINE_STALL_RENAMED = 4981;
    const int   ASSERT_LINE_STALL_CLOSED  = 5039;
    const BYTE  STANCE_NONE         = 0;        // CICharactor::m_byStance
    const BYTE  STANCE_STALL        = 4;
    const DWORD STALL_TITLE_COLOR   = 0xFFFEB5FF;

    // 0xDD957C / 0xDD9594 / 0xDD9600 (EUC-KR): "Opened the stall[%d]", "Closed the stall[%d]",
    // "Left the stall.[%d]".
    const char kStallOpened[] = "\xB3\xEB\xC1\xA1\xC0\xBB \xBF\xAD\xBE\xFA\xBD\xC0\xB4\xCF\xB4\xD9[%d]";
    const char kStallClosed[] = "\xB3\xEB\xC1\xA1\xC0\xBB \xB4\xDD\xBE\xD2\xBD\xC0\xB4\xCF\xB4\xD9[%d]";
    const char kStallLeft[]   = "\xB3\xEB\xC1\xA1\xBF\xA1\xBC\xAD \xB6\xB0\xB3\xB5\xBD\xC0\xB4\xCF\xB4\xD9.[%d]";

    // The stall window (NULL when not created).
    CIFStall* StallWnd()
    {
        return static_cast<CIFStall*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_STALL, true));
    }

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

// 0x872040 [0xB0B1]
void CNetProcessIn::OnStallOpenResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    BSDebugOutput(kStallOpened, byResult);
    if ( byResult == 1 )
    {
        CIFStall* pStall = StallWnd();
        if ( pStall )
        {
            pStall->AddChatUser(g_dwLocalPlayerGID);
            pStall->SetTrading(0);
            pStall->SetVisible(1);
            g_pCGInterface->OnWndToggled(pStall);
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(10, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8720F0 [0xB0B2]
void CNetProcessIn::OnStallCloseResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    BSDebugOutput(kStallClosed, byResult);
    if ( byResult == 1 )
    {
        CIFStall* pStall = StallWnd();
        if ( pStall )
        {
            pStall->CIFWnd::CloseWindow();
            pStall->SetTrading(0);
        }
        g_pLocalPlayer->SetStance(STANCE_NONE);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(10, wError, kSystemMessageColor, 0, 1);
    }
    g_pCGInterface->ToggleStallWnd(0);
}

// 0x8721B0 [0x30B9]
void CNetProcessIn::OnStallClosed(CMsgStreamBuffer* pMsg)
{
    DWORD dwOwnerGid = 0;
    WORD  wUnused = 0;
    *pMsg >> dwOwnerGid >> wUnused;
    CICUser* pOwner = static_cast<CICUser*>(
        CIGIDObject::GetGidObjectChecked(dwOwnerGid, kInnerSourceFile, ASSERT_LINE_STALL_CLOSED));
    pOwner->SetStance(STANCE_NONE);
    // The stall shown is the closed one: it closes too.
    CIFStall* pStall = StallWnd();
    if ( pStall && pStall->m_dwOwnerGID == dwOwnerGid )
    {
        pStall->SetTrading(0);
        g_pCGInterface->ToggleStallWnd(0);
    }
    pOwner->SetStallOpen(0);
}

// 0x872450 [0xB0B5]
void CNetProcessIn::OnStallLeaveResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    BSDebugOutput(kStallLeft, byResult);
    if ( byResult == 1 )
    {
        CIFStall* pStall = StallWnd();
        if ( pStall )
        {
            pStall->SetVisible(0);
            pStall->SetTrading(0);
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(10, wError, kSystemMessageColor, 0, 1);
    }
    g_pCGInterface->ToggleStallWnd(0);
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

// 0x873C10 [0x30B8]
void CNetProcessIn::OnStallOpened(CMsgStreamBuffer* pMsg)
{
    DWORD dwOwnerGid = 0;
    LString strNarrowTitle;
    DWORD dwStallItemId = 0;
    *pMsg >> dwOwnerGid >> strNarrowTitle >> dwStallItemId;
    LWString strTitle;
    MultiToWide(strNarrowTitle.c_str(), &strTitle);
    CICUser* pOwner = static_cast<CICUser*>(
        CIGIDObject::GetGidObjectChecked(dwOwnerGid, kInnerSourceFile, ASSERT_LINE_STALL_OPENED));
    pOwner->SetStallName(&strTitle);
    pOwner->SetStance(STANCE_STALL);
    pOwner->m_dwStallItemId = dwStallItemId;
    pOwner->SetStallOpen(1);
}

// 0x873D60 [0x30BB]
void CNetProcessIn::OnStallRenamed(CMsgStreamBuffer* pMsg)
{
    DWORD dwOwnerGid = 0;
    LString strNarrowTitle;
    *pMsg >> dwOwnerGid >> strNarrowTitle;
    LWString strTitle;
    strTitle.assign(MultiToLWString(strNarrowTitle), 0, LWString::npos);
    CICUser* pOwner = static_cast<CICUser*>(
        CIGIDObject::GetGidObjectChecked(dwOwnerGid, kInnerSourceFile, ASSERT_LINE_STALL_RENAMED));
    pOwner->SetStallName(&strTitle);
    pOwner->SetLabelText(&strTitle, STALL_TITLE_COLOR);
    // The stall shown is the renamed one: its title follows.
    CIFStall* pStall = StallWnd();
    if ( pStall && pStall->IsVisible() && pStall->m_dwOwnerGID == dwOwnerGid )
        pStall->SetTitle(strTitle, true);
}
