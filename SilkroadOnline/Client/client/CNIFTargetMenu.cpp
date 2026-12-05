#include "CNIFTargetMenu.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CIGIDObject.h"                        // GetGidObject
#include "CICUser.h"                            // g_CICUserRuntimeClass
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCharacterDependentData.h"            // g_charDependentData
#include "SPartyInfo.h"
#include "SInterfaceNetSenderView.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE92B8: "CNIFTargetMenu", sizeof 0x7A0, base CNIFFrame (registered at 0xD69C50).
SGWndRuntimeClass g_CNIFTargetMenuRuntimeClass("CNIFTargetMenu", CNIFTargetMenu::CreateObject,
                                               CNIFTargetMenu::DestroyObject, &g_CNIFFrameRuntimeClass,
                                               sizeof(CNIFTargetMenu), 0);

// 0xD98244: the CNIFTargetMenu message map, walked by the unported dispatcher.
extern BYTE g_CNIFTargetMenuMessageMap_D98244;

// --- unported callees ---
// CIFChatViewer (the chat viewer, interface 1).
extern void   (__thiscall* CIFChatViewer_SetWhisperPrefix)(CIFWnd* pViewer, const LWString* pName);    // 0x7AB470
// Show (1) or hide (0) the viewer's input controls.
extern void   (__thiscall* CIFChatViewer_ShowControls)(CIFWnd* pViewer, BYTE bShow);                 // 0x7A9BD0
// The viewer's input line (its +0x4A0 child).
extern CGWnd* (__thiscall* CIFChatViewer_GetInputWnd)(CIFWnd* pViewer);                              // 0x7A9B90

namespace
{
    // The selected object when it is another player (a CICUser that is not the local player).
    CIGIDObject* GetSelectedOtherPlayer(DWORD dwSelectedId)
    {
        CIGIDObject* pObject = CIGIDObject::GetGidObject(dwSelectedId);
        if ( !pObject || pObject == g_pLocalPlayer || !pObject->IsKindOf(&g_CICUserRuntimeClass) )
            return NULL;
        return pObject;
    }
}

// 0x60A190
CNIFTargetMenu::CNIFTargetMenu()   // : CNIFFrame() (0x473600)
{
}

// 0x60A1C0: ~CNIFFrame (0x473650).
CNIFTargetMenu::~CNIFTargetMenu()
{
}

// 0x60A420
CNIFTargetMenu* CNIFTargetMenu::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFTargetMenu));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFTargetMenu();
}

// 0x60A160
void CNIFTargetMenu::DestroyObject(CNIFTargetMenu* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFTargetMenu();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x60A1B0)
void* CNIFTargetMenu::GetClassMetadataAddress()
{
    return &g_CNIFTargetMenuRuntimeClass;
}

// slot 1 (0x60A410): the dword at record+0x0C (0xEE92C4).
int CNIFTargetMenu::GetClassMetadataValue()
{
    return (int)g_CNIFTargetMenuRuntimeClass.pParent;
}

// slot 3 (0x60A180)
void* CNIFTargetMenu::GetSharedDispatchMetadata()
{
    return &g_CNIFTargetMenuMessageMap_D98244;
}

// 0x60A1F0
void CNIFTargetMenu::OnWhisperClicked()
{
    CIGIDObject* pPlayer = GetSelectedOtherPlayer(g_pCGInterface->GetSelectedObjectId());
    if ( pPlayer )
    {
        CIFChatViewer_SetWhisperPrefix(g_pCGInterface->GetChatViewer(), &pPlayer->m_strName);
        CIFChatViewer_ShowControls(g_pCGInterface->GetChatViewer(), 1);
        CIFChatViewer_GetInputWnd(g_pCGInterface->GetChatViewer())->SetFocusWindow();
    }
    SetVisible(0);
}

// 0x60A280
void CNIFTargetMenu::OnExchangeClicked()
{
    const DWORD dwSelectedId = g_pCGInterface->GetSelectedObjectId();
    if ( GetSelectedOtherPlayer(dwSelectedId) )
        g_InterfaceNetSender.SendExchangeRequest(dwSelectedId);
    SetVisible(0);
}

// 0x60A2D0
void CNIFTargetMenu::OnAddFriendClicked()
{
    CIGIDObject* pPlayer = GetSelectedOtherPlayer(g_pCGInterface->GetSelectedObjectId());
    if ( pPlayer )
        g_InterfaceNetSender.SendFriendRequest(&pPlayer->m_strName);
    SetVisible(0);
}

// 0x60A330
void CNIFTargetMenu::OnPartyClicked()
{
    const DWORD dwSelectedId = g_pCGInterface->GetSelectedObjectId();
    if ( GetSelectedOtherPlayer(dwSelectedId) )
    {
        if ( !g_charDependentData.IsPartyActive() )
            g_InterfaceNetSender.SendPartyCreateRequest(dwSelectedId);
        else if ( g_charDependentData.IsLocalPartyLeader() || g_charDependentData.GetParty()->dw08 == 1 )
            g_InterfaceNetSender.SendPartyInviteRequest(dwSelectedId);
    }
    SetVisible(0);
}

// 0x60A3D0
void CNIFTargetMenu::OnActionClicked()
{
    g_pCGInterface->OnHotkeyCommand(100, HOTKEY_TARGET_ACTION);
    SetVisible(0);
}

// 0x60A4B0 (stdcall in the original, this in ECX)
void CNIFTargetMenu::SetTargetName(LWString strName)
{
    static_cast<CNIFWnd*>(FindChildById(CONTROL_TITLE))->SetText(strName.c_str());
}
