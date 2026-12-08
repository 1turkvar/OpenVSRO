#include "DirectGMCallWindow.h"

#include <string>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "CAS.h"
#include "CASUtil.h"
#include "GMCallManager.h"
#include "resource.h"

using namespace ServerFramework;

// The controls of the dialog 109.
enum
{
    IDC_DG_CREATE_GMCALL = IDC_SE_MEMO,     // 1038 "Create GM Call"
};

// 0x10001C60
CDirectGMCallWindow::CDirectGMCallWindow()
{
    m_hShard = NULL;
}

// 0x10001CE0
CDirectGMCallWindow::~CDirectGMCallWindow()
{
}

// 0x10001D30
bool CDirectGMCallWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_DIRECT_GMCALL, pParent))
        return false;
    InsertMsgHandler(WM_SIZE, &CDirectGMCallWindow::OnSize);
    InsertCommandHandler(IDC_DG_CREATE_GMCALL, &CDirectGMCallWindow::OnCreateGMCall);
    SetFocus(GetItem(IDC_CHAR_NAME));
    m_hShard = GetItem(IDC_SHARD);
    CertShardList* pList = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        // BUG(SMCCAS-001): the shard's name is the format string of the combo box item.
        ComboBox_AddStringFmtWithData(m_hShard, pShard->wID, (const char*)pShard + 4);
    }
    ComboBox_SetCurSel(m_hShard, 0);
    return true;
}

// 0x10001E20
LRESULT CDirectGMCallWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x10001E30: 0x7203 {WORD the shard's manager, WORD 0x400A, BYTE 2, string character}.
LRESULT CDirectGMCallWindow::OnCreateGMCall(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    WORD wShardID = (WORD)ComboBox_GetCurSelData(m_hShard);
    WORD wManagerID = CAS_GetShardManagerID(wShardID);
    std::string strCharName = GetItemText(IDC_CHAR_NAME);
    if (strCharName.size() == 0)
    {
        SMLog(SM_LOG_WARNING, "Type Character Name Plz..");
        return 0;
    }
    CMsg* pMsg = g_pSMNet->AllocMsg(CAS_OP_RELAY_TO_BODY);
    WORD wOpcode = CAS_OP_ONLINE_CHAR_JID_REQ;
    BYTE byFor = CAS_JID_FOR_DIRECT_CALL;
    *pMsg << wManagerID;
    *pMsg << wOpcode;
    *pMsg << byFor;
    *pMsg << strCharName.c_str();
    g_pSMNet->SendMsg(pMsg);
    SetItemText(IDC_CHAR_NAME, "");
    return 0;
}

// 0x10001FB0
void CDirectGMCallWindow::OnOnlineCharJIDAck(CMassiveMsg* pMassive)
{
    std::string strCharName;
    DWORD dwJID;
    ReadMassiveString(pMassive, strCharName);
    pMassive->Read(&dwJID, 4);
    if (dwJID == (DWORD)-1)
    {
        SMLog(SM_LOG_WARNING, "Character [%s] is not exists or offline.", strCharName.c_str());
        return;
    }
    // BUG(SMCCAS-008): the shard is the one selected now, not the one the request went to.
    WORD wShardID = (WORD)ComboBox_GetCurSelData(m_hShard);
    CGMCallManager::GetInstance()->Invite(strCharName, wShardID, m_hInstance, 0, dwJID);
}
