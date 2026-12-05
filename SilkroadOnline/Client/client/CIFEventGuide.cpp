#include "CIFEventGuide.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "SGInterfaceView.h"
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSDebugOutput (0x49D640)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBE60 (registered at 0xD70C10): "CIFEventGuide", sizeof 0x424, base CIFDecoratedStatic.
SGWndRuntimeClass g_CIFEventGuideRuntimeClass("CIFEventGuide", CIFEventGuide::CreateObject,
                                              CIFEventGuide::DestroyObject, &g_CIFDecoratedStaticRuntimeClass,
                                              sizeof(CIFEventGuide), 0);

// --- foreign (unported) callees ---
extern SGInterfaceView* g_pCGInterface;                                                  // 0x0110F80C
// CGInterface::ShowGameGuideTopic: open the game-guide window at topic nState.
extern void (__thiscall* CGInterface_ShowGameGuideTopic)(SGInterfaceView* pInterface, int nState,
                                                         int nOpen);                     // 0x79E490
// CGInterface (inlined getter): the alarm-guide bar (CAlramGuideMgrWnd, interface control 158).
extern CGWnd* (__thiscall* CGInterface_GetAlarmGuideManager)(SGInterfaceView* pInterface);   // 0x799900
// CAlramGuideMgrWnd::RemoveGuideWindow: drop (and schedule the delete of) the icon with control id
// nControlId, then lay the bar out again.
extern void (__thiscall* CAlramGuideMgrWnd_RemoveGuideWindow)(CGWnd* pManager, int nControlId);  // 0x65C870
// The player's guide-state mask (receiver g_pLocalPlayer; reads the global data manager).
extern unsigned __int64 (__thiscall* CICPlayer_GetGuideStateMask)(CICPlayer* pPlayer);  // 0x9D4CB0

namespace
{
    const char* const s_szIcon       = "icon\\etc\\eventguide_1.ddj";
    const char* const s_szDecoration = "icon\\etc\\eventguide_2.ddj";
    const DWORD       PULSE_PERIOD   = 500;
}

// 0x764FF0
CIFEventGuide::CIFEventGuide()   // : CIFDecoratedStatic() (0x634350)
{
    m_nGuideState = 0;
}

// 0x765030 (scalar deleting 0x7651E0, CTextBoard thunk 0x765150)
CIFEventGuide::~CIFEventGuide()
{
    // ~CIFDecoratedStatic (0x634550) - implicit.
}

// 0x765170
CIFEventGuide* CIFEventGuide::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFEventGuide));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFEventGuide();
}

// 0x764FD0
void CIFEventGuide::DestroyObject(CIFEventGuide* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFEventGuide();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x765020)
void* CIFEventGuide::GetClassMetadataAddress()
{
    return &g_CIFEventGuideRuntimeClass;
}

// slot 1 (0x765160): the dword at record+0x0C (0xEEBE6C).
int CIFEventGuide::GetClassMetadataValue()
{
    return (int)g_CIFEventGuideRuntimeClass.pParent;
}

// slot 10 (0x765200)
char CIFEventGuide::OnCreate(int nParam)
{
    CIFDecoratedStatic::OnCreate(nParam);
    SetPrimaryTextureName(LString(s_szIcon), 0, 0);
    SetDecorationTexture(LString(s_szDecoration));
    SetBlendMode(BLEND_PULSE);
    SetAnimationDuration(PULSE_PERIOD);
    return 1;
}

// slot 41 (0x765090)
void CIFEventGuide::RebuildGeometry()
{
    CIFDecoratedStatic::RebuildGeometry();
    CopyDecorationVertices();
}

// slot 29 (0x765050)
int CIFEventGuide::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    CGInterface_ShowGameGuideTopic(g_pCGInterface, m_nGuideState, 1);
    CAlramGuideMgrWnd_RemoveGuideWindow(CGInterface_GetAlarmGuideManager(g_pCGInterface), GetControlId());
    return 1;
}

// 0x7650A0
int CIFEventGuide::SetGuideState(int nState)
{
    // BUG(CL-2113): the state bit is a 32-bit int sign-extended to the 64-bit mask, so state 32 also
    // tests bits 32..63 and states above 32 wrap around (x86 shift count mod 32).
    const __int64 qwBit = (__int64)(1 << (nState - 1));
    if ( (CICPlayer_GetGuideStateMask(g_pLocalPlayer) & (unsigned __int64)qwBit) != 0 )
    {
        m_nGuideState = nState;
    }
    else
    {
        BSDebugOutput("Not Setted GuideState Call: %d < State : %x >", nState,
                      CICPlayer_GetGuideStateMask(g_pLocalPlayer));
        m_nGuideState = 0;
    }

    if ( !m_nGuideState )
        return SetVisible(0);
    if ( !IsVisible() )
        g_pSoundBody->PlayUiSound(L"snd_quest");
    return SetVisible(1);
}
