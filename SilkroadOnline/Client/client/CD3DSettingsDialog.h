#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "CD3DSettings.h"

class CD3DEnumeration;

// CD3DSettingsDialog (no vtable, no RTTI; class name as in the DirectX 9 SDK sample framework,
// d3dsettings.h). sizeof 0x74 (CD3DApplication::UserSelectNewDevice keeps one in a 0x74-byte stack
// frame). The device-settings dialog (dialog resource 0x90) that lets the user pick an adapter /
// device / mode; the dialog edits its own copy of the settings and hands them back on IDOK.
//
// Not ported yet (index owner CD3DSettingsDialog: constructor 0xBB4E50, GetSettings 0xBB08F0, the
// dialog procedure range 0xBB4E80..0xBB6220). The members below are the ones CD3DApplication calls;
// their bodies come with the class port.
class CD3DSettingsDialog
{
public:
    // 0x00BB4E50: s_pSettingsDialog = this, keep the enumeration, copy the settings.
    CD3DSettingsDialog(CD3DEnumeration* pEnumeration, CD3DSettings* pSettings);

    // 0x00BB6220: DialogBoxParam(resource 0x90, parent hWndParent); IDOK when the user accepted.
    INT_PTR ShowDialog(HWND hWndParent);

    // Inlined by the callers (out-of-line copy 0x00BB08F0): the edited settings.
    void GetFinalSettings(CD3DSettings* pSettings) { *pSettings = m_d3dSettings; }

public:
    HWND             m_hDlg;           // +0x00 set by the dialog procedure
    CD3DEnumeration* m_pEnumeration;   // +0x04
    CD3DSettings     m_d3dSettings;    // +0x08
};

C_ASSERT(offsetof(CD3DSettingsDialog, m_pEnumeration) == 0x04);
C_ASSERT(offsetof(CD3DSettingsDialog, m_d3dSettings)  == 0x08);
C_ASSERT(sizeof(CD3DSettingsDialog) == 0x74);
