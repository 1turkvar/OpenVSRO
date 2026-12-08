#pragma once

#include "ServerFramework/WindowBase.h"

// ModulePatch.dll, vftable 0x1008A3BC.
class CModuleVersionFileGroupListWindow : public ServerFramework::CWindowBase
{
public:
    CModuleVersionFileGroupListWindow();
    virtual ~CModuleVersionFileGroupListWindow();
    bool Create(HINSTANCE module, HWND parent);
    void Reset();
    void AddGroup(DWORD id, const char* name);
    bool SelectedGroup(DWORD& id);
};
