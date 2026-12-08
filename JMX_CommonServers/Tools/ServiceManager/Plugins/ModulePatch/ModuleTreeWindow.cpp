#include <windows.h>
#include "ModuleTreeWindow.h"

// 0x100109B0
CModuleTreeWindow::CModuleTreeWindow() : m_images(NULL)
{
}

// Deleting destructor 0x10010A10
CModuleTreeWindow::~CModuleTreeWindow()
{
    if (m_images)
        ImageList_Destroy(m_images);
}

// 0x10010AF0
bool CModuleTreeWindow::Create(HINSTANCE module, HWND parent)
{
    m_hWnd = CreateWindowExA(WS_EX_STATICEDGE, WC_TREEVIEWA, NULL,
                            WS_CHILD | WS_VISIBLE | TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT,
                            0, 0, 10, 10, parent, reinterpret_cast<HMENU>(100), module, NULL);
    if (!m_hWnd)
        return false;
    m_images = ImageList_Create(16, 16, ILC_COLOR8 | ILC_MASK, 0, 0);
    if (m_images)
    {
        ImageList_AddIcon(m_images, LoadIconA(module, MAKEINTRESOURCEA(101)));
        ImageList_AddIcon(m_images, LoadIconA(module, MAKEINTRESOURCEA(102)));
        SendMessageA(m_hWnd, TVM_SETIMAGELIST, TVSIL_NORMAL, reinterpret_cast<LPARAM>(m_images));
    }
    return true;
}

// 0x10010BE0
void CModuleTreeWindow::Clear()
{
    TreeView_DeleteAllItems(m_hWnd);
    m_roots.clear();
}

// 0x10010C30
void CModuleTreeWindow::AddModule(BYTE id, const char* name)
{
    TVINSERTSTRUCTA item = {0};
    item.hParent = TVI_ROOT;
    item.hInsertAfter = TVI_LAST;
    item.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
    item.item.pszText = const_cast<char*>(name);
    item.item.lParam = id;
    m_roots[id] = reinterpret_cast<HTREEITEM>(
        SendMessageA(m_hWnd, TVM_INSERTITEMA, 0, reinterpret_cast<LPARAM>(&item)));
}

// 0x10010C30 / 0x10010CC0
void CModuleTreeWindow::AddVersion(BYTE id, const char* text)
{
    std::map<BYTE, HTREEITEM>::const_iterator root = m_roots.find(id);
    if (root == m_roots.end())
        return;
    TVINSERTSTRUCTA item = {0};
    item.hParent = root->second;
    item.hInsertAfter = TVI_LAST;
    item.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
    item.item.pszText = const_cast<char*>(text);
    item.item.lParam = id;
    item.item.iImage = item.item.iSelectedImage = 1;
    SendMessageA(m_hWnd, TVM_INSERTITEMA, 0, reinterpret_cast<LPARAM>(&item));
}

// Selection used by CModulePatchWindow notification 0x100029C0.
bool CModuleTreeWindow::GetModuleAtCursor(BYTE& id)
{
    TVHITTESTINFO hit = {0};
    GetCursorPos(&hit.pt);
    ScreenToClient(m_hWnd, &hit.pt);
    const HTREEITEM selected = TreeView_HitTest(m_hWnd, &hit);
    TreeView_SelectItem(m_hWnd, selected);
    if (!selected || TreeView_GetParent(m_hWnd, selected))
        return false;
    TVITEMA item = {0};
    item.hItem = selected;
    item.mask = TVIF_PARAM;
    if (!SendMessageA(m_hWnd, TVM_GETITEMA, 0, reinterpret_cast<LPARAM>(&item)))
        return false;
    id = static_cast<BYTE>(item.lParam);
    return true;
}
