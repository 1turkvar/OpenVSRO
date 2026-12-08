#pragma once

#include <commctrl.h>
#include <map>
#include "ServerFramework/WindowBase.h"

// ModulePatch.dll, vftable 0x1008A374.
class CModuleTreeWindow : public ServerFramework::CWindowBase
{
public:
    CModuleTreeWindow();
    virtual ~CModuleTreeWindow();
    bool Create(HINSTANCE module, HWND parent);
    void Clear();
    void AddModule(BYTE id, const char* name);
    void AddVersion(BYTE id, const char* text);
    bool GetModuleAtCursor(BYTE& id);

private:
    std::map<BYTE, HTREEITEM> m_roots;
    HIMAGELIST m_images;
};
