#pragma once

#include "ServerFramework/WindowBase.h"

#include <commctrl.h>

// ModulePatch.dll, vftable 0x1008A380.
class CModuleVersionFileDirectoryWindow : public ServerFramework::CWindowBase
{
public:
    CModuleVersionFileDirectoryWindow();
    virtual ~CModuleVersionFileDirectoryWindow();
    bool Create(HINSTANCE module, HWND parent);
    void Clear();
    void AddPath(const char* path);
    bool GetPathAtCursor(std::string& path);

private:
    std::map<std::string, HTREEITEM> m_paths;
    HIMAGELIST m_images;
};
