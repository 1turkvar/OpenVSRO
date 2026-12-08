#pragma once

#include "ServerFramework/WindowBase.h"
#include "ServerFramework/ModuleVersion.h"

// ModulePatch.dll, vftable 0x1008A428.
class CModuleVersionFileListWindow : public ServerFramework::CWindowBase
{
public:
    CModuleVersionFileListWindow();
    virtual ~CModuleVersionFileListWindow();
    bool Create(HINSTANCE module, HWND parent);
    void Clear();
    void AddFile(const MODULE_VERSION_FILE& file, const char* packedName);
};
