#include "CNInterfaceManager.h"
#include "SNInterfaceRecord.h"
#include "SNInterfaceFileRecord.h"
#include "SNIFTextBoxView.h"
#include "CNIFWnd.h"
#include "CNIFTileWnd.h"
#include "CNGFontCharManager.h"   // g_NGFontCharManager.m_fonts: the font providers
#include "SGWndRuntimeClass.h"
#include "StringConvert.h"        // MultiToLWString
#include <d3d9.h>                 // IDirect3DTexture9 / D3DSURFACE_DESC

// --- runtime-class records of the sriflib window classes (built by the unported registration code) ---
extern SGWndRuntimeClass g_CNIFMainFrameRuntimeClass;       // 0x0115DFA8  CNIFMainFrame
extern SGWndRuntimeClass g_CNIFFrameRuntimeClass;           // 0x0115DF28  CNIFFrame
extern SGWndRuntimeClass g_CNIFNormalTileRuntimeClass;      // 0x0115E328  CNIFNormalTile
extern SGWndRuntimeClass g_CNIFStretchRuntimeClass;         // 0x0115E2A0  CNIFStretch
extern SGWndRuntimeClass g_CNIFButtonRuntimeClass;          // 0x0115DEC0  CNIFButton
extern SGWndRuntimeClass g_CNIFStaticRuntimeClass;          // 0x0115E090  CNIFStatic
extern SGWndRuntimeClass g_CNIFEditRuntimeClass;            // 0x0115E010  CNIFEdit
extern SGWndRuntimeClass g_CNIFTextBoxRuntimeClass;         // 0x0115E070  CNIFTextBox
extern SGWndRuntimeClass g_CNIFSlotRuntimeClass;            // 0x0115E030  CNIFSlot
extern SGWndRuntimeClass g_CNIFLatticeRuntimeClass;         // 0x0115E348  CNIFLattice
extern SGWndRuntimeClass g_CNIFGaugeRuntimeClass;           // 0x0115E280  CNIFGauge
extern SGWndRuntimeClass g_CNIFCheckBoxRuntimeClass;        // 0x0115E0D0  CNIFCheckBox
extern SGWndRuntimeClass g_CNIFComboBoxRuntimeClass;        // 0x0115E130  CNIFComboBox
extern SGWndRuntimeClass g_CNIFVirticalScrollRuntimeClass;  // 0x0115DF88  CNIFVirticalScroll
extern SGWndRuntimeClass g_CNIFPageManagerRuntimeClass;     // 0x0115E110  CNIFPageManager
extern SGWndRuntimeClass g_CNIFBarWndRuntimeClass;          // 0x0115DF08  CNIFBarWnd
extern SGWndRuntimeClass g_CNIFTabButtonRuntimeClass;       // 0x0115DFC8  CNIFTabButton
extern SGWndRuntimeClass g_CNIFBothSidesGaugeRuntimeClass;  // 0x0115E050  CNIFBothSidesGauge
extern SGWndRuntimeClass g_CNIFWndRuntimeClass;             // 0x0115DEA0  CNIFWnd
extern SGWndRuntimeClass g_CNIFSlideCtrlRuntimeClass;       // 0x0115E150  CNIFSlideCtrl
extern SGWndRuntimeClass g_CNIFSpinButtonCtrlRuntimeClass;  // 0x0115E368  CNIFSpinButtonCtrl

// 0xB9B6A0 (cdecl, unported): the runtime-class record registered under *pName; NULL when none.
extern SGWndRuntimeClass* (__cdecl* FindRuntimeClassByName)(const LString* pName);         // 0xB9B6A0
// IsExactKindOf (0xB94B70): pObject's class is exactly pClassMeta (NULL -> false).
extern BYTE (__thiscall* IsExactKindOf)(CObj* pObject, const void* pClassMeta);            // 0xB94B70

// The name/text table (unported) and its lookup by a wide key.
extern char g_nameTextTable;                                                                // 0x00EEDE90
extern const LWString* (__thiscall* GetTextByAnsiKey)(void* pTable, const LWString* pKey); // 0x8C9BB0

// 0x5008F0: the cached texture of that name (acquired; NULL when it cannot be loaded).
extern void* AcquireCachedTextureByName(void* pName);                                       // 0x5008F0

// --- the embedded CNGFontTexture of the text board (unported members) ---
// 0x4774F0 / 0x477690: set / clear state-flag mask nMask of state nState (5 = all four states).
extern void (__thiscall* CNGFontTexture_AddStateFlags)(CNGFontTexture* pFont, unsigned char nState,
                                                       int nMask);                         // 0x4774F0
extern void (__thiscall* CNGFontTexture_RemoveStateFlags)(CNGFontTexture* pFont, unsigned char nState,
                                                          int nMask);                      // 0x477690
extern void (__thiscall* CNGFontTexture_SetStateColor)(CNGFontTexture* pFont, int nState,
                                                       DWORD dwColor);                     // 0x475D10

// --- the sriflib window classes CreateInterfaceWindow configures (unported) ---
// 0x49B040 (window in ESI, name by value): CNIFStretch texture set "<base>..." from one base name.
extern void (__thiscall* CNIFStretchWnd_SetTextureSet)(CNIFWnd* pStretch, LString strBaseName); // 0x49B040
// 0x47A4E0 (window in ESI, name by value): the tab button's texture set from one base name.
extern void (__thiscall* CNIFTabButton_SetTextureSetFromBaseName)(CNIFWnd* pTab, LString strBaseName); // 0x47A4E0
// 0x485EE0: create the page manager's page buttons.
extern void (__thiscall* CNIFPageManager_InitializePageButtons)(CNIFWnd* pPageManager);    // 0x485EE0
extern void (__thiscall* CNIFListCtrl_ClearItems)(CNIFWnd* pList);                         // 0x4847F0
// 0x4813E0: the inlined clear of the list control's line list (+0x3AC, passed in EBX).
extern void (__thiscall* CNIFListCtrl_ClearLineList)(CNIFWnd* pList);                      // 0x4813E0
// 0x4807A0 (text box in EDI, colour in ESI): clear the box (the two calls above again) and add the
// text as its one line with the style flags.
extern void (__thiscall* CNIFTextBox_ResetAndAddLine)(CNIFWnd* pTextBox, DWORD dwColor, const LWString* pText,
                                                     int nFlags);                           // 0x4807A0

namespace
{
    // The font-state selector that addresses all four states of a CNGFontTexture.
    const unsigned char FONT_STATE_ALL = 5;
    // CNIFTextBox line height used when the layout entry gives none.
    const int TEXTBOX_DEFAULT_LINE_HEIGHT = 23;

    // Create a window of the layout entry's registered class pszClassName, or of pDefault when the
    // name is NULL / not registered.
    CNIFWnd* CreateRegisteredWindow(CGWnd* pParent, const char* pszClassName, SGWndRuntimeClass* pDefault,
                                    const RECT* pRect, int nControlId)
    {
        LString strClass;
        if ( pszClassName )
            strClass = pszClassName;
        SGWndRuntimeClass* pClass = FindRuntimeClassByName(&strClass);
        return static_cast<CNIFWnd*>(CGWnd::CreateWnd(pParent, pClass ? pClass : pDefault, pRect, nControlId, 0));
    }

    CNIFWnd* CreateWindowOfClass(CGWnd* pParent, SGWndRuntimeClass* pClass, const RECT* pRect, int nControlId)
    {
        return static_cast<CNIFWnd*>(CGWnd::CreateWnd(pParent, pClass, pRect, nControlId, 0));
    }

    // Tile / frame windows: frame the window with the layout's frame texture path, or with pszDefault
    // (then rebuilt only when bRebuildDefault).
    void ApplyFrameTexture(CNIFTileWnd* pWnd, SNInterfaceRecord* pRec, const SNInterfaceFileRecord* pFile,
                           const char* pszDefault, bool bRebuildDefault)
    {
        if ( pFile )
        {
            LString strPath(pFile->szFrameTexture);
            if ( !strPath.empty() )
            {
                pRec->strFrameTexture = strPath;
                pWnd->LoadFrameTextures(strPath);
                pWnd->RebuildGeometry();
                return;
            }
        }
        pRec->strFrameTexture = pszDefault;
        pWnd->LoadFrameTextures(pRec->strFrameTexture);
        if ( bRebuildDefault )
            pWnd->RebuildGeometry();
    }

    // Textured windows: the layout's primary texture path (then rebuilt), or pszDefault (not rebuilt;
    // NULL = keep the class default).
    void ApplyPrimaryTexture(CNIFWnd* pWnd, SNInterfaceRecord* pRec, const SNInterfaceFileRecord* pFile,
                             const char* pszDefault)
    {
        if ( pFile )
        {
            LString strPath(pFile->szTexture);
            if ( !strPath.empty() )
            {
                pRec->strTexture = strPath;
                pWnd->SetPrimaryTextureName(strPath, 0, 0);
                pWnd->RebuildGeometry();
                return;
            }
        }
        if ( pszDefault )
        {
            pRec->strTexture = pszDefault;
            pWnd->SetPrimaryTextureName(pRec->strTexture, 0, 0);
        }
    }

    // Move pWnd from its parent into pNewParent and rebuild its layout path.
    void MoveWindowUnder(CNIFWnd* pWnd, CNIFWnd* pNewParent)
    {
        pNewParent->AppendChildReference(pWnd);
        pWnd->GetParent()->RemoveChildReference(pWnd);
        pWnd->m_pParent = pNewParent;
        pWnd->BuildChildPath(pNewParent);
    }
}

// 0x489910
CNInterfaceManager::CNInterfaceManager()
    : m_nIdCounter(0), m_pCurrentWnd(NULL), m_nCurrentId(0), m_bEditMode(1)
{
    // The record list, the vector and the two window lists self-construct (the head-node allocations
    // and zeroed vector pointers of the original).
}

// 0x489A10
CNInterfaceManager::~CNInterfaceManager()
{
    ClearAllRecords();
    // The members are destroyed in reverse order (the topmost list, the selection, the vector, the
    // record list).
}

// 0x489B10
CNInterfaceManager* CNInterfaceManager::GetInstance()
{
    static CNInterfaceManager s_instance;   // 0x115E9C8 (guard bit 0 of 0x1161A20, atexit 0xD7BBD0)
    return &s_instance;
}

// 0x489B80
SNInterfaceRecord* CNInterfaceManager::CreateInterfaceWindow(CGWnd* pParent, int nType, int nControlId,
                                                             const char* pszClassName,
                                                             const SNInterfaceFileRecord* pFile, RECT rc)
{
    // The counter always advances to the next id that is free under pParent, even when the entry
    // brings its own id.
    do
    {
        ++m_nIdCounter;
    }
    while ( FindWindowByIdAndParent(m_nIdCounter, pParent->GetControlId()) );
    int nId = nControlId ? nControlId : m_nIdCounter;

    SNInterfaceRecord* pRec = new SNInterfaceRecord;
    pRec->nType = nType;
    pRec->nParentId = pParent->GetControlId();
    pRec->nControlId = nId;
    pRec->pWnd = NULL;
    if ( pszClassName )
        pRec->wstrClassName = MultiToLWString(LString(pszClassName));

    switch ( nType )
    {
    case WND_MAINFRAME:
        pRec->pWnd = CreateRegisteredWindow(pParent, pszClassName, &g_CNIFMainFrameRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFMainFrame";
        ApplyFrameTexture(static_cast<CNIFTileWnd*>(pRec->pWnd), pRec, pFile, "interface\\frame\\mframe_wnd_", true);
        break;
    case WND_FRAME:
        pRec->pWnd = CreateRegisteredWindow(pParent, pszClassName, &g_CNIFFrameRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFrame";   // sic
        ApplyFrameTexture(static_cast<CNIFTileWnd*>(pRec->pWnd), pRec, pFile, "interface\\inventory\\int_window_", true);
        break;
    case WND_NORMALTILE:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFNormalTileRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFNormaltile";
        ApplyFrameTexture(static_cast<CNIFTileWnd*>(pRec->pWnd), pRec, pFile,
                          "interface\\ifcommon\\bg_tile\\com_bg_tile_b.ddj", false);
        break;
    case WND_STRETCH:
    {
        CNIFWnd* pWnd = CreateWindowOfClass(pParent, &g_CNIFStretchRuntimeClass, &rc, nId);
        pRec->pWnd = pWnd;
        pWnd->VirtualHook49(0);
        pRec->strTypeName = "CNIFStretch";
        LString strPath;
        if ( pFile )
            strPath = pFile->szFrameTexture;
        if ( strPath.empty() )
            strPath = "interface\\ifcommon\\com_blacksquare_";
        pRec->strFrameTexture = strPath;
        CNIFStretchWnd_SetTextureSet(pWnd, strPath);
        pWnd->RebuildGeometry();
        break;
    }
    case WND_BUTTON:
        pRec->pWnd = CreateRegisteredWindow(pParent, pszClassName, &g_CNIFButtonRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFButton";
        ApplyPrimaryTexture(pRec->pWnd, pRec, pFile, "interface\\ifcommon\\com_button.ddj");
        break;
    case WND_STATIC:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFStaticRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFStatic";
        ApplyPrimaryTexture(pRec->pWnd, pRec, pFile, NULL);
        break;
    case WND_EDIT:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFEditRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFEdit";
        break;
    case WND_TEXTBOX:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFTextBoxRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFTextBox";
        break;
    case WND_SLOT:
        pRec->pWnd = CreateRegisteredWindow(pParent, pszClassName, &g_CNIFSlotRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFSlot";
        ApplyPrimaryTexture(pRec->pWnd, pRec, pFile, NULL);
        break;
    case WND_LATTICE:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFLatticeRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFLattice";
        ApplyFrameTexture(static_cast<CNIFTileWnd*>(pRec->pWnd), pRec, pFile,
                          "interface\\ifcommon\\lattice_window\\com_lattice_", false);
        break;
    case WND_GAUGE:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFGaugeRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFGauge";
        ApplyPrimaryTexture(pRec->pWnd, pRec, pFile, "interface\\playerminiinfo\\pmi_hp.ddj");
        break;
    case WND_CHECKBOX:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFCheckBoxRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFCheckBox";
        ApplyPrimaryTexture(pRec->pWnd, pRec, pFile, "interface\\ifcommon\\com_checkbutton02_on.ddj");
        break;
    case WND_COMBOBOX:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFComboBoxRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFComboBox";
        break;
    case WND_VERTICALSCROLL:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFVirticalScrollRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFVirticalScroll";
        break;
    case WND_PAGEMANAGER:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFPageManagerRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFPageManager";
        CNIFPageManager_InitializePageButtons(pRec->pWnd);
        break;
    case WND_BARWND:
        pRec->pWnd = CreateRegisteredWindow(pParent, pszClassName, &g_CNIFBarWndRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFBarWnd";
        if ( pFile )
        {
            // No empty check and no default: an empty path is stored and applied as it is.
            LString strPath(pFile->szTexture);
            pRec->strTexture = strPath;
            pRec->pWnd->SetPrimaryTextureName(strPath, 0, 0);
        }
        break;
    case WND_TABBUTTON:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFTabButtonRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFTabButton";
        if ( pFile )
        {
            LString strPath(pFile->szTexture);
            pRec->strTexture = strPath;
            CNIFTabButton_SetTextureSetFromBaseName(pRec->pWnd, strPath);
        }
        break;
    case WND_BOTHSIDESGAUGE:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFBothSidesGaugeRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFBothSidesGauge";
        break;
    case WND_WND:
        pRec->pWnd = CreateRegisteredWindow(pParent, pszClassName, &g_CNIFWndRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFWnd";
        ApplyPrimaryTexture(pRec->pWnd, pRec, pFile, NULL);
        break;
    case WND_SLIDECTRL:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFSlideCtrlRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFSlideCtrl";
        if ( pFile )
        {
            // The layout path is applied (even when empty) but not stored in the record.
            pRec->pWnd->SetPrimaryTextureName(LString(pFile->szTexture), 0, 0);
        }
        else
        {
            pRec->strTexture = "interface\\recovery\\re_selectbar.ddj";
            pRec->pWnd->SetPrimaryTextureName(pRec->strTexture, 0, 0);
        }
        break;
    case WND_SPINBUTTONCTRL:
        pRec->pWnd = CreateWindowOfClass(pParent, &g_CNIFSpinButtonCtrlRuntimeClass, &rc, nId);
        pRec->strTypeName = "CNIFSpinButtonCtrl";
        break;
    default:
        break;
    }

    // An unknown type (or a failed creation) leaves pWnd NULL; the original dereferences it anyway.
    CNIFWnd* pWnd = pRec->pWnd;
    pWnd->m_n340 = nType;

    if ( pFile )
    {
        pWnd->SetLayoutValue1(pFile->byHAlign);
        pWnd->SetLayoutValue2(pFile->byVAlign);

        // Text style: the font provider (checked access: an out-of-range index is a range failure,
        // 0x4942B0), the two state flags on all four font states, and the m_state68 switch.
        const SNInterfaceTextStyle& style = pFile->style;
        pWnd->m_font.m_provider = g_NGFontCharManager.m_fonts[style.byFontIndex];
        if ( style.byStyle2 )
            CNGFontTexture_AddStateFlags(&pWnd->m_font, FONT_STATE_ALL, 2);
        else
            CNGFontTexture_RemoveStateFlags(&pWnd->m_font, FONT_STATE_ALL, 2);
        if ( style.byStyle1 )
            CNGFontTexture_AddStateFlags(&pWnd->m_font, FONT_STATE_ALL, 1);
        else
            CNGFontTexture_RemoveStateFlags(&pWnd->m_font, FONT_STATE_ALL, 1);
        pWnd->m_font.m_state68 = style.bState68 ? 1 : 0;

        pWnd->m_dw94 = pFile->dwTextColor;
        CNGFontTexture_SetStateColor(&pWnd->m_font, 0, pFile->dwTextColor);
        pWnd->m_dw98 = pFile->dwBackColor;
        pWnd->m_font.m_config0C = (int)pFile->dwBackColor;

        // The window text: the text-table entry of the layout's text key.
        LWString wstrKey = MultiToLWString(pFile->szTextKey);
        pWnd->SetText(GetTextByAnsiKey(&g_nameTextTable, &wstrKey)->c_str());

        if ( IsExactKindOf(pWnd, &g_CNIFTextBoxRuntimeClass) )
        {
            // A text box shows the text as one formatted line; in editor mode a box without a text
            // key shows the entry name instead.
            LWString wstrText = MultiToLWString(pFile->szTextKey);
            if ( !wstrText.empty() )
                wstrText = *GetTextByAnsiKey(&g_nameTextTable, &wstrText);
            else if ( m_bEditMode )
                wstrText = MultiToLWString(pFile->szName);

            int nFlags = 0;
            if ( style.byStyle2 )
                nFlags = 0x02;
            if ( style.bState68 )
                nFlags |= 0x10;
            if ( style.byStyle1 )
                nFlags |= 0x01;

            // The original stores the default back into the caller's layout buffer.
            int nLineHeight = pFile->nLineHeight ? pFile->nLineHeight : TEXTBOX_DEFAULT_LINE_HEIGHT;
            static_cast<SNIFTextBoxView*>(pWnd)->nLineHeight = nLineHeight;
            if ( !wstrText.empty() )
            {
                CNIFListCtrl_ClearItems(pWnd);
                CNIFListCtrl_ClearLineList(pWnd);
                CNIFTextBox_ResetAndAddLine(pWnd, pFile->dwTextColor, &wstrText, nFlags);
            }
        }
    }

    ClearSelection();
    if ( m_bEditMode )
    {
        // Editor: the resize handles (hidden), the entry name as the text of a window without a text
        // key, the new window selected, and the primary texture's level-0 size remembered.
        pWnd->CreateBorderWindows();
        pWnd->SetBorderWindowsVisible(0);
        if ( pFile && MultiToLWString(pFile->szTextKey).empty() )
            pWnd->SetText(MultiToLWString(pFile->szName).c_str());
        m_listSelected.push_back(pWnd);

        LString strTexture(pRec->strTexture.c_str());
        IDirect3DTexture9* pTexture = static_cast<IDirect3DTexture9*>(AcquireCachedTextureByName(&strTexture));
        if ( pTexture )
        {
            D3DSURFACE_DESC desc;
            pTexture->GetLevelDesc(0, &desc);
            pRec->nTextureWidth = desc.Width;
            pRec->nTextureHeight = desc.Height;
        }
        else
        {
            pRec->nTextureWidth = 0;
            pRec->nTextureHeight = 0;
        }
    }

    m_listRecords.push_back(pRec);
    return pRec;
}

// 0x48B3F0
void CNInterfaceManager::RemoveWindowRecursive(int nControlId, int nParentId, CNIFWnd* pRoot)
{
    for ( LList<SNInterfaceRecord*>::Type::iterator it = m_listRecords.begin(); it != m_listRecords.end(); ++it )
    {
        SNInterfaceRecord* pRec = *it;
        CNIFWnd* pWnd = pRec->pWnd;
        if ( pWnd->GetControlId() != nControlId || pWnd->GetParent()->GetControlId() != nParentId
             || pWnd->m_pLayoutRoot != pRoot )
            continue;

        // The children first (a child record that is missing is dereferenced, as in the original).
        LVector<DWORD>::Type vecChildIds;
        CollectChildWindowIds(&vecChildIds, nControlId, nParentId);
        for ( size_t i = 0; i < vecChildIds.size(); ++i )
        {
            SNInterfaceRecord* pChild = FindRecordByIdAndParent(vecChildIds[i], pWnd->GetControlId());
            RemoveWindowRecursive(pChild->pWnd->GetControlId(), pChild->pWnd->GetParent()->GetControlId(), pRoot);
        }

        RemoveTopmostWindow(pWnd);
        CGWnd::ScheduleWindowDelete(pWnd);
        delete pRec;
        m_listRecords.erase(it);
        return;
    }
}

// 0x48B970
void CNInterfaceManager::ClearAllRecords()
{
    for ( LList<SNInterfaceRecord*>::Type::iterator it = m_listRecords.begin(); it != m_listRecords.end(); ++it )
    {
        SNInterfaceRecord* pRec = *it;
        CGWnd::ScheduleWindowDelete(pRec->pWnd);
        delete pRec;
    }
    m_listRecords.clear();
    m_listSelected.clear();
}

// 0x48BC70
CNIFWnd* CNInterfaceManager::FindWindowByIdAndParent(int nControlId, int nParentId)
{
    if ( m_pCurrentWnd && m_pCurrentWnd->GetControlId() == nControlId )
        return m_pCurrentWnd;
    for ( LList<SNInterfaceRecord*>::Type::iterator it = m_listRecords.begin(); it != m_listRecords.end(); ++it )
    {
        CNIFWnd* pWnd = (*it)->pWnd;
        if ( pWnd->GetControlId() == nControlId && pWnd->GetParent()->GetControlId() == nParentId )
            return pWnd;
    }
    return NULL;
}

// 0x48BE70
SNInterfaceRecord* CNInterfaceManager::FindRecordByIdAndParent(int nControlId, int nParentId)
{
    for ( LList<SNInterfaceRecord*>::Type::iterator it = m_listRecords.begin(); it != m_listRecords.end(); ++it )
    {
        CNIFWnd* pWnd = (*it)->pWnd;
        if ( pWnd->GetControlId() == nControlId && pWnd->GetParent()->GetControlId() == nParentId )
            return *it;
    }
    return NULL;
}

// 0x48C640
void CNInterfaceManager::CollectChildWindowIds(LVector<DWORD>::Type* pOut, int nParentId, int nGrandParentId)
{
    pOut->clear();
    for ( LList<SNInterfaceRecord*>::Type::iterator it = m_listRecords.begin(); it != m_listRecords.end(); ++it )
    {
        CNIFWnd* pWnd = (*it)->pWnd;
        CGWnd* pParent = pWnd->GetParent();
        if ( pParent->GetControlId() == nParentId && pParent->GetParent()
             && pParent->GetParent()->GetControlId() == nGrandParentId )
            pOut->push_back(pWnd->GetControlId());
    }
}

// 0x48C930
void CNInterfaceManager::ClearSelection()
{
    for ( LList<CNIFWnd*>::Type::iterator it = m_listSelected.begin(); it != m_listSelected.end(); ++it )
        (*it)->SetBorderWindowsVisible(0);
    m_listSelected.clear();
}

// 0x48CB00
int CNInterfaceManager::ReparentSelectionInto(int nParentId, int nGrandParentId, CNIFWnd* pWnd)
{
    LList<CNIFWnd*>::Type::iterator itSel;
    if ( nParentId == m_nCurrentId )
    {
        // The current window takes the whole selection; pWnd is ignored.
        if ( m_pCurrentWnd )
        {
            for ( itSel = m_listSelected.begin(); itSel != m_listSelected.end(); ++itSel )
                MoveWindowUnder(*itSel, m_pCurrentWnd);
        }
        return 1;
    }

    for ( LList<SNInterfaceRecord*>::Type::iterator it = m_listRecords.begin(); it != m_listRecords.end(); ++it )
    {
        CNIFWnd* pTarget = (*it)->pWnd;
        if ( pTarget->GetControlId() != nParentId || pTarget->GetParent()->GetControlId() != nGrandParentId )
            continue;

        if ( !pWnd )
        {
            for ( itSel = m_listSelected.begin(); itSel != m_listSelected.end(); ++itSel )
                MoveWindowUnder(*itSel, pTarget);
            return 1;
        }
        if ( pTarget->m_pLayoutRoot == pWnd->m_pLayoutRoot )
        {
            if ( pTarget->FindChildById(pWnd->GetControlId()) )
                return 0;
            MoveWindowUnder(pWnd, pTarget);
            return 1;
        }
    }
    return 0;
}

// 0x48CF10
void CNInterfaceManager::RefreshContainedWindows()
{
    for ( LList<CNIFWnd*>::Type::iterator it = m_listTopmost.begin(); it != m_listTopmost.end(); ++it )
        (*it)->RequestTailReorderAlternate();
}

// 0x48CF60
void CNInterfaceManager::RemoveTopmostWindow(CNIFWnd* pWnd)
{
    for ( LList<CNIFWnd*>::Type::iterator it = m_listTopmost.begin(); it != m_listTopmost.end(); ++it )
    {
        if ( *it == pWnd )
        {
            m_listTopmost.erase(it);
            return;
        }
    }
}
