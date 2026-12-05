#include "CIFEventGuideSecond.h"
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "SGInterfaceView.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBE80 (registered at 0xD70C40): "CIFEventGuideSecond", sizeof 0x428, base CIFDecoratedStatic.
SGWndRuntimeClass g_CIFEventGuideSecondRuntimeClass("CIFEventGuideSecond", CIFEventGuideSecond::CreateObject,
                                                    CIFEventGuideSecond::DestroyObject,
                                                    &g_CIFDecoratedStaticRuntimeClass,
                                                    sizeof(CIFEventGuideSecond), 0);

// --- foreign (unported) callees ---
extern SGInterfaceView* g_pCGInterface;                                                  // 0x0110F80C
// CGInterface::ToggleMentorMatchWnd: open (1) / close (0) the mentor matching window.
extern void (__thiscall* CGInterface_ToggleMentorMatchWnd)(SGInterfaceView* pInterface, BYTE bOpen);  // 0x79C420
// CGlobalDataManager (inlined accessor, index QueryModeSix): the object at +0xB6C asked (9, 6) through
// its slot 1; 0 without one.
extern int (__thiscall* CGlobalDataManager_QueryModeSix)(CGlobalDataManager* pManager);  // 0x8CBBE0

namespace
{
    const char* const s_szIcon       = "icon\\etc\\wintereventguide_1.ddj";
    const char* const s_szDecoration = "icon\\etc\\wintereventguide_2.ddj";
    const DWORD       PULSE_PERIOD   = 500;
}

// 0x7652B0
CIFEventGuideSecond::CIFEventGuideSecond()   // : CIFDecoratedStatic() (0x634350)
{
}

// 0x7652E0 (scalar deleting 0x765430, CTextBoard thunk 0x7653A0)
CIFEventGuideSecond::~CIFEventGuideSecond()
{
    // ~CIFDecoratedStatic (0x634550) - implicit.
}

// 0x7653C0
CIFEventGuideSecond* CIFEventGuideSecond::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFEventGuideSecond));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFEventGuideSecond();
}

// 0x765290
void CIFEventGuideSecond::DestroyObject(CIFEventGuideSecond* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFEventGuideSecond();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7652D0)
void* CIFEventGuideSecond::GetClassMetadataAddress()
{
    return &g_CIFEventGuideSecondRuntimeClass;
}

// slot 1 (0x7653B0): the dword at record+0x0C (0xEEBE8C).
int CIFEventGuideSecond::GetClassMetadataValue()
{
    return (int)g_CIFEventGuideSecondRuntimeClass.pParent;
}

// slot 10 (0x765450)
char CIFEventGuideSecond::OnCreate(int nParam)
{
    CIFDecoratedStatic::OnCreate(nParam);
    SetPrimaryTextureName(LString(s_szIcon), 0, 0);
    SetDecorationTexture(LString(s_szDecoration));
    SetBlendMode(BLEND_PULSE);
    SetAnimationDuration(PULSE_PERIOD);
    g_pSoundBody->PlayUiSound(L"snd_quest");
    return 1;
}

// slot 41 (0x765320)
void CIFEventGuideSecond::RebuildGeometry()
{
    CIFDecoratedStatic::RebuildGeometry();
    CopyDecorationVertices();
}

// slot 29 (0x765300)
int CIFEventGuideSecond::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    CGInterface_ToggleMentorMatchWnd(g_pCGInterface, 1);
    CGlobalDataManager_QueryModeSix(&g_GlobalDataManager);   // result unused
    return 1;
}
