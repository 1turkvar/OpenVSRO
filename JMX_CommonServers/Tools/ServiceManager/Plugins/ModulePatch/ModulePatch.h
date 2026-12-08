#pragma once

#include "ModulePatchWindow.h"

// ModulePatch.dll, vftable 0x10089A90.
class CModulePatch : public ISMPlugin
{
public:
    CModulePatch();
    virtual bool Create(sPluginCreateInfo* info);
    virtual void Destroy();
    virtual HWND GetHWnd();
    virtual bool OnMsg(CMsg* msg, ServerFramework::CMassiveMsg* massive);
    virtual ~CModulePatch();

private:
    CModulePatchWindow m_window;
};
