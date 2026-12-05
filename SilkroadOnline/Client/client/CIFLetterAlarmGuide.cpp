#include "CIFLetterAlarmGuide.h"
#include "SGInterfaceView.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB448 (registered at 0xD6F0A0): "CIFLetterAlarmGuide", sizeof 0x420, base CIFDecoratedStatic.
SGWndRuntimeClass g_CIFLetterAlarmGuideRuntimeClass("CIFLetterAlarmGuide", CIFLetterAlarmGuide::CreateObject,
                                                    CIFLetterAlarmGuide::DestroyObject,
                                                    &g_CIFDecoratedStaticRuntimeClass,
                                                    sizeof(CIFLetterAlarmGuide), 0);

// --- foreign (unported) callees ---
extern SGInterfaceView* g_pCGInterface;                                                  // 0x0110F80C
// CGInterface (inlined getters): the community window (NIF interface 176) and its tab window (+0x7A4).
extern CGWnd* (__thiscall* CGInterface_GetCommunityWnd)(SGInterfaceView* pInterface);      // 0x799510
extern CGWnd* (__thiscall* CGInterface_GetCommunityTabWnd)(SGInterfaceView* pInterface);   // 0x7994F0
// CIFCommunity::ToggleCommunityWindow: show / hide the community window.
extern void (__thiscall* CIFCommunity_ToggleCommunityWindow)(CGWnd* pCommunity);          // 0x5B49C0
// CNIFCommunityWnd::OpenCommunityTab: select tab nTab.
extern void (__thiscall* CNIFCommunityWnd_OpenCommunityTab)(CGWnd* pTabWnd, int nTab);    // 0x58EEC0
// CGInterface (index ToggleIcon55): icon 55 (the letter alarm) of the alarm-guide bar on / off.
extern void (__thiscall* CGInterface_ToggleLetterAlarmIcon)(SGInterfaceView* pInterface, BYTE bOn);  // 0x798FE0

namespace
{
    const char* const s_szIcon       = "icon\\etc\\letteralarm_1.ddj";
    const char* const s_szDecoration = "icon\\etc\\letteralarm_2.ddj";
    const DWORD       PULSE_PERIOD   = 500;
    const int         TAB_LETTER     = 5;
}

// 0x7118B0
CIFLetterAlarmGuide::CIFLetterAlarmGuide()   // : CIFDecoratedStatic() (0x634350)
{
}

// 0x7118E0 (scalar deleting 0x711A20, CTextBoard thunk 0x711990)
CIFLetterAlarmGuide::~CIFLetterAlarmGuide()
{
    // ~CIFDecoratedStatic (0x634550) - implicit.
}

// 0x7119B0
CIFLetterAlarmGuide* CIFLetterAlarmGuide::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFLetterAlarmGuide));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFLetterAlarmGuide();
}

// 0x711890
void CIFLetterAlarmGuide::DestroyObject(CIFLetterAlarmGuide* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFLetterAlarmGuide();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7118D0)
void* CIFLetterAlarmGuide::GetClassMetadataAddress()
{
    return &g_CIFLetterAlarmGuideRuntimeClass;
}

// slot 1 (0x7119A0): the dword at record+0x0C (0xEEB454).
int CIFLetterAlarmGuide::GetClassMetadataValue()
{
    return (int)g_CIFLetterAlarmGuideRuntimeClass.pParent;
}

// slot 10 (0x711A40)
char CIFLetterAlarmGuide::OnCreate(int nParam)
{
    CIFDecoratedStatic::OnCreate(nParam);
    SetPrimaryTextureName(LString(s_szIcon), 0, 0);
    SetDecorationTexture(LString(s_szDecoration));
    SetBlendMode(BLEND_PULSE);
    SetAnimationDuration(PULSE_PERIOD);
    return 1;
}

// slot 41 (0x711920)
void CIFLetterAlarmGuide::RebuildGeometry()
{
    CIFDecoratedStatic::RebuildGeometry();
    CopyDecorationVertices();
}

// slot 43 (0x711900)
char CIFLetterAlarmGuide::CloseWindow()
{
    CIFDecoratedStatic::CloseWindow();
    CGInterface_ToggleLetterAlarmIcon(g_pCGInterface, 0);
    return 1;
}

// slot 29 (0x711930)
int CIFLetterAlarmGuide::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    if ( !CGInterface_GetCommunityTabWnd(g_pCGInterface)->IsVisible() )
        CIFCommunity_ToggleCommunityWindow(CGInterface_GetCommunityWnd(g_pCGInterface));
    CNIFCommunityWnd_OpenCommunityTab(CGInterface_GetCommunityTabWnd(g_pCGInterface), TAB_LETTER);
    return (unsigned char)CloseWindow();
}
