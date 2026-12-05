#include "CIFCameraDataMainWnd.h"
#include "CCameraScenario.h"
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE77F8 (registered at 0xD65710): "CIFCameraDataMainWnd", sizeof 0x370, base CIFWnd.
SGWndRuntimeClass g_CIFCameraDataMainWndRuntimeClass("CIFCameraDataMainWnd",
                                                     CIFCameraDataMainWnd::CreateObject,
                                                     CIFCameraDataMainWnd::DestroyObject,
                                                     &g_CIFWndRuntimeClass,
                                                     sizeof(CIFCameraDataMainWnd), 0);

// 0xD87278: the CIFCameraDataMainWnd message map (static data of the original).
extern BYTE g_CIFCameraDataMainWndMessageMap_D87278;

// --- unported callees ---
// CCamerWorkingObject (unported, sizeof 0x18C, base CIObject): its camera path (+0x168, inlined
// accessor).
extern CCameraScenario* (__thiscall* CameraTool_GetScenario)(void* pCameraObject);                         // 0x4DF180
// CCameraScenario members not ported yet: the next / previous key made current.
extern void (__thiscall* CCameraScenario_SelectNextEntry)(CCameraScenario* pScenario);                     // 0x4E4CF0
extern void (__thiscall* CCameraScenario_SelectPrevEntry)(CCameraScenario* pScenario);                     // 0x4E4DD0

// The fields of the unported CCamerWorkingObject that OnDrawClicked reads (stand-in view until the
// class is ported; CIObject is its base).
struct SCamerWorkingObjectView
{
    BYTE    abCIObject[0xDC];   // +0x000 the CIObject base
    void*   pDebugMesh0;        // +0x0DC the path's debug mesh buffers (CreateDebugMesh 0x4E01E0)
    void*   pDebugMesh1;        // +0x0E0
    BYTE    ab0E4[0x80];        // +0x0E4
    BOOL    bDrawPath;          // +0x164 RenderDebugPath draws the path
};
C_ASSERT(offsetof(SCamerWorkingObjectView, pDebugMesh0) == 0xDC);
C_ASSERT(offsetof(SCamerWorkingObjectView, bDrawPath)   == 0x164);

namespace
{
    const char* const s_szLayout   = "resinfo\\ifcameradatamainwnd.txt";
    const int         RIGHT_OFFSET  = 160;   // OnCreate: the window's distance from the screen's right
    const int         BOTTOM_OFFSET = 400;   // ... and bottom edges
}

// 0x535A10
CIFCameraDataMainWnd::CIFCameraDataMainWnd()   // : CIFWnd() (0x654520)
{
    m_pCameraObject = NULL;
}

// 0x535A50 (scalar deleting 0x535B80)
CIFCameraDataMainWnd::~CIFCameraDataMainWnd()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x535B10
CIFCameraDataMainWnd* CIFCameraDataMainWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCameraDataMainWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCameraDataMainWnd();
}

// 0x5359E0
void CIFCameraDataMainWnd::DestroyObject(CIFCameraDataMainWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCameraDataMainWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x535A40)
void* CIFCameraDataMainWnd::GetClassMetadataAddress()
{
    return &g_CIFCameraDataMainWndRuntimeClass;
}

// slot 1 (0x535B00): the dword at record+0x0C (0xEE7804).
int CIFCameraDataMainWnd::GetClassMetadataValue()
{
    return (int)g_CIFCameraDataMainWndRuntimeClass.pParent;
}

// slot 3 (0x535A00)
void* CIFCameraDataMainWnd::GetSharedDispatchMetadata()
{
    return &g_CIFCameraDataMainWndMessageMap_D87278;
}

// slot 10 (0x535BA0)
char CIFCameraDataMainWnd::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.FindValueByKey(CONTROL_NEXT, true)->SetText(L"Next");
    m_resource.FindValueByKey(CONTROL_PREVIOUS, true)->SetText(L"Previous");
    m_resource.FindValueByKey(CONTROL_DELETE, true)->SetText(L"Delete");
    m_resource.FindValueByKey(CONTROL_DRAW, true)->SetText(L"Draw");
    MoveTo(GetCurrentDisplayConfig()->nScreenWidth - RIGHT_OFFSET,
           GetCurrentDisplayConfig()->nScreenHeight - BOTTOM_OFFSET);
    return 1;
}

// 0x535A80
void CIFCameraDataMainWnd::OnNextClicked()
{
    if ( m_pCameraObject )
        CCameraScenario_SelectNextEntry(CameraTool_GetScenario(m_pCameraObject));
}

// 0x535AA0
void CIFCameraDataMainWnd::OnPreviousClicked()
{
    if ( m_pCameraObject )
        CCameraScenario_SelectPrevEntry(CameraTool_GetScenario(m_pCameraObject));
}

// 0x535AC0
void CIFCameraDataMainWnd::OnDeleteClicked()
{
    if ( m_pCameraObject )
        CameraTool_GetScenario(m_pCameraObject)->RemoveCurrentEntry();
}

// 0x535AE0
void CIFCameraDataMainWnd::OnDrawClicked()
{
    SCamerWorkingObjectView* pObject = reinterpret_cast<SCamerWorkingObjectView*>(m_pCameraObject);
    if ( pObject && pObject->pDebugMesh1 && pObject->pDebugMesh0 )
        pObject->bDrawPath = !pObject->bDrawPath;
}
