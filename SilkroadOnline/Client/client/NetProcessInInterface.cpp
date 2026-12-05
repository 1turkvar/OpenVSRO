// NetProcessInInterface.cpp (D:\vss-od\Silkroad\Client\client\NetProcessInInterface.cpp): the CNetProcessIn
// handlers that mostly drive interface windows.
#include "CNetProcessIn.h"
#include "MsgStreamBuffer.h"
#include "CIGIDObject.h"
#include "CICUser.h"
#include "CICPlayer.h"                  // g_pLocalPlayer
#include "CGInterface.h"                // g_pCGInterface
#include "CIFCOS.h"
#include "CIFCOSInventory.h"

// --- unported callees ---
class CIFMainPopup;                     // unported
// 0x6A1D50 (CIFMainPopup): its second panel, the equipment window.
extern CIFWnd* (__thiscall* CIFMainPopup_GetSecondPanel)(CIFMainPopup* pPopup);                    // 0x6A1D50
// 0x6AB830 (CIFEquipment, index CopySlot7To): the equipment window's slot 7 value.
extern void (__thiscall* CIFEquipment_CopySlot7To)(CIFWnd* pEquipment, WORD wValue);              // 0x6AB830
// 0x6AE4E0 (CIFEquipment, index ConsumeEquippedItem).
extern void (__thiscall* CIFEquipment_ConsumeEquippedItem)(CIFWnd* pEquipment, int nParam);       // 0x6AE4E0

namespace
{
    const DWORD kSystemMessageColor = 0xFFDBC99B;
    const UINT  CONTROL_COS         = 120;      // CGInterface panel: CIFCOS
    const BYTE  QUEST_STATE_REMOVED = 1;        // CICPlayer::UpdateQuestState kind

    // Result 2 carries a WORD text id shown as a system message of nType; other results nothing.
    void ShowResult2Error(CMsgStreamBuffer* pMsg, int nType)
    {
        BYTE byResult = 0;
        *pMsg >> byResult;
        if ( byResult != 2 )
            return;
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(nType, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x880970 [0x30E8]
void CNetProcessIn::OnCosGrade(CMsgStreamBuffer* pMsg)
{
    BYTE byGrade = 0;
    *pMsg >> byGrade;
    g_pLocalPlayer->m_byUnknown50E = byGrade;     // inline setter 0x9C7A70
    CIFCOS* pCosWnd = static_cast<CIFCOS*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_COS, true));
    if ( pCosWnd && pCosWnd->GetInventoryWnd() )
        pCosWnd->GetInventoryWnd()->SetGradeStars(byGrade);
}

// 0x8809D0 [0xB05A]
void CNetProcessIn::OnResult2Error13(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 13);
}

// 0x880A70 [0xB03F]
void CNetProcessIn::OnResultError13(CMsgStreamBuffer* pMsg)
{
    ShowResultError(pMsg, 13);
}

// 0x881280 [0x30D7]
void CNetProcessIn::OnQuestRemoved(CMsgStreamBuffer* pMsg)
{
    DWORD dwQuestId = 0;
    *pMsg >> dwQuestId;
    g_pLocalPlayer->UpdateQuestState(QUEST_STATE_REMOVED, dwQuestId, NULL);
}

// 0x881670 [0x30EB]
void CNetProcessIn::OnSkipDword(CMsgStreamBuffer* pMsg)
{
    DWORD dwUnused = 0;
    *pMsg >> dwUnused;
}

// 0x881950 [0xB0F3]
void CNetProcessIn::OnResult2Error16ClearWait(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != 2 )
        return;
    g_pCGInterface->m_by509 = 0;                 // inline setter 0x777BD0
    WORD wError = 0;
    *pMsg >> wError;
    g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
}

// 0x8819B0 [0x3100]
void CNetProcessIn::OnGuildDataReleased(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    *pMsg >> dwGID;
    static_cast<CICUser*>(CIGIDObject::GetGidObject(dwGID))->ReleaseGuildData();
}

// 0x881F30 [0xB112]
void CNetProcessIn::OnResult2Error16(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 16);
}

// 0x882280 [0x3201]
void CNetProcessIn::OnEquipmentSlot7(CMsgStreamBuffer* pMsg)
{
    WORD wValue = 0;
    *pMsg >> wValue;
    CIFWnd* pEquipment = CIFMainPopup_GetSecondPanel(g_pCGInterface->GetMainPopup());
    CIFEquipment_CopySlot7To(pEquipment, wValue);
    CIFEquipment_ConsumeEquippedItem(pEquipment, 0);
}

// 0x882DE0 [0x3153]
void CNetProcessIn::OnInterfaceValues4AC(CMsgStreamBuffer* pMsg)
{
    DWORD dwA = 0;
    DWORD dwB = 0;
    DWORD dwC = 0;
    *pMsg >> dwA;
    *pMsg >> dwB;
    *pMsg >> dwC;
    g_pCGInterface->SetValues4AC(dwA, dwB, dwC);
}
