#include "ModuleVersionFileDirectoryWindow.h"

// 0x10011EB0
CModuleVersionFileDirectoryWindow::CModuleVersionFileDirectoryWindow() : m_images(NULL)
{
}

// Deleting destructor 0x10011F20
CModuleVersionFileDirectoryWindow::~CModuleVersionFileDirectoryWindow()
{
    if (m_images)
        ImageList_Destroy(m_images);
}

// 0x10012000
bool CModuleVersionFileDirectoryWindow::Create(HINSTANCE module, HWND parent)
{
    m_hWnd = CreateWindowExA(WS_EX_STATICEDGE, WC_TREEVIEWA, NULL,
                            WS_CHILD | WS_VISIBLE | TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT,
                            0, 0, 10, 10, parent, reinterpret_cast<HMENU>(103), module, NULL);
    if (!m_hWnd)
        return false;
    m_images = ImageList_LoadImageA(module, MAKEINTRESOURCEA(103), 16, 7,
                                   RGB(255, 0, 255), IMAGE_BITMAP, 0);
    SendMessageA(m_hWnd, TVM_SETIMAGELIST, TVSIL_NORMAL, reinterpret_cast<LPARAM>(m_images));
    return true;
}

// 0x10012090
void CModuleVersionFileDirectoryWindow::Clear()
{
    TreeView_DeleteAllItems(m_hWnd);
    m_paths.clear();
}

void CModuleVersionFileDirectoryWindow::AddPath(const char* path)
{
    if (!*path || strcmp(path, ".") == 0)
        return;
    const std::string key(path);
    if (m_paths.find(key) != m_paths.end())
        return;
    const size_t split = key.find_last_of('\\');
    HTREEITEM parent = TVI_ROOT;
    if (split > 1 && split != std::string::npos)
    {
        const std::string prefix = key.substr(0, split);
        AddPath(prefix.c_str());
        std::map<std::string, HTREEITEM>::const_iterator found = m_paths.find(prefix);
        if (found != m_paths.end())
            parent = found->second;
    }
    const char* label = path + (split == std::string::npos ? 0 : split + 1);
    if (!*label)
        label = path;
    TVINSERTSTRUCTA item = {0};
    item.hParent = parent;
    item.hInsertAfter = TVI_LAST;
    item.item.mask = TVIF_TEXT | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
    item.item.pszText = const_cast<char*>(label);
    m_paths.insert(std::make_pair(key, reinterpret_cast<HTREEITEM>(
        SendMessageA(m_hWnd, TVM_INSERTITEMA, 0, reinterpret_cast<LPARAM>(&item)))));
    if (parent != TVI_ROOT)
        TreeView_Expand(m_hWnd, parent, TVE_EXPAND);
}

// Selection used by CModulePatchWindow notification 0x100029C0.
bool CModuleVersionFileDirectoryWindow::GetPathAtCursor(std::string& path)
{
    TVHITTESTINFO hit = {0};
    GetCursorPos(&hit.pt);
    ScreenToClient(m_hWnd, &hit.pt);
    const HTREEITEM selected = TreeView_HitTest(m_hWnd, &hit);
    TreeView_SelectItem(m_hWnd, selected);
    if (!selected)
        return false;
    for (std::map<std::string, HTREEITEM>::const_iterator it = m_paths.begin(); it != m_paths.end(); ++it)
        if (it->second == selected)
        {
            path = it->first;
            return true;
        }
    return false;
}
