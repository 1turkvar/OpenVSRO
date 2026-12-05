#include "CIFCASChatView.h"
#include "CIFStatic.h"
#include "CIFTextBox.h"
#include "CIFScrollBar.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CGFXMainFrame.h"                      // g_pMainFrame (the font)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEC7C8 (registered at 0xD73700): "CIFCASChatView", sizeof 0x7E4, base CIFFrame.
SGWndRuntimeClass g_CIFCASChatViewRuntimeClass("CIFCASChatView", CIFCASChatView::CreateObject, CIFCASChatView::DestroyObject,
                                   &g_CIFFrameRuntimeClass, sizeof(CIFCASChatView), 0);

// 0xDCDC64: the CIFCASChatView message map, walked by the unported dispatcher.
extern BYTE g_CIFCASChatViewMessageMap_DCDC64;

namespace
{
    const char* const s_szLayout = "resinfo\\ifcaschatview.txt";
    const int   HEADER_LEFT         = 10;
    const int   HEADER_RIGHT_MARGIN = 21;
    const int   TITLE_TOP           = 12;
    const int   TITLE_HEIGHT        = 12;
    const int   DRAG_AREA_HEIGHT    = 34;
    const int   TITLE_COLOR_SLOT    = 5;
    const DWORD TITLE_COLOR         = 0xFFEFDAA4;
    const int   TEXT_ROW_HEIGHT     = 14;
    const int   TEXT_VISIBLE_ROWS   = 20;

    // The title / drag area setup of OnCreate.
    void SetupHeaderControl(CIFWnd* pWnd)
    {
        const RECT rcNoMargins = { 0, 0, 0, 0 };
        pWnd->SetClientMargins(&rcNoMargins);
        pWnd->SetFontHandle(g_pMainFrame->GetFontHandle(0));
        pWnd->SetLayoutValue1(1);
        pWnd->SetLayoutValue2(0);
    }
}

// 0x7EF9B0
CIFCASChatView::CIFCASChatView()   // : CIFFrame() (0x8151E0)
{
    m_dw7C4 = 0;
}

// 0x7EFA20: ~CIFFrame (0x815210).
CIFCASChatView::~CIFCASChatView()
{
}

// 0x7EFA80
CIFCASChatView* CIFCASChatView::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCASChatView));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCASChatView();
}

// 0x7EF930
void CIFCASChatView::DestroyObject(CIFCASChatView* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCASChatView();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7EF9F0)
void* CIFCASChatView::GetClassMetadataAddress()
{
    return &g_CIFCASChatViewRuntimeClass;
}

// slot 1 (0x7EFA10): the dword at record+0x0C.
int CIFCASChatView::GetClassMetadataValue()
{
    return (int)g_CIFCASChatViewRuntimeClass.pParent;
}

// slot 3 (0x7EF950)
void* CIFCASChatView::GetSharedDispatchMetadata()
{
    return &g_CIFCASChatViewMessageMap_DCDC64;
}

// slot 10 (0x7F0140)
char CIFCASChatView::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    RECT rc = { HEADER_LEFT, TITLE_TOP, rcWindow.right - HEADER_RIGHT_MARGIN, TITLE_HEIGHT };
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, CONTROL_TITLE, 0));
    m_pTitle->FontTexture().SetColorSlot(TITLE_COLOR_SLOT, TITLE_COLOR);
    rc.top    = 0;
    rc.bottom = DRAG_AREA_HEIGHT;
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rc,
                                                        CONTROL_DRAG_AREA, 0));
    // (The original then fills a 16 x 16 rectangle at the top right that is never used.)
    SetupHeaderControl(m_pTitle);
    SetupHeaderControl(m_pDragArea);

    m_pTextBox = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_TEXT, true));
    m_pTextBox->SetRowHeight(TEXT_ROW_HEIGHT);
    m_pTextBox->SetIndentWrappedLines(1);
    m_pTextBox->m_nMaxVisibleRows = TEXT_VISIBLE_ROWS;
    m_pControl42 = m_resource.FindValueByKey(CONTROL_42, true);
    m_pScrollBar = static_cast<CIFScrollBar*>(m_resource.FindValueByKey(CONTROL_SCROLL, true));
    m_pScrollBar->SetRange(0, 0, 1);
    m_pTextBox->SetScrollBar(m_pScrollBar);
    return 1;
}
