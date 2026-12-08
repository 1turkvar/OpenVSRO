#pragma once

#include <windows.h>
#include <sqltypes.h>
#include <string>

#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/WindowBase.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// Helpers that several SMC plugins carry, each in its own copy (the same source compiled into
// every DLL, as in the originals): functions of the plugins' 2008..2010 window framework that the
// port's GdiUtil and CWindowBase do not have, the time text of the division DB rows and the
// string reader of the massive messages. The VA in each comment is the one of every plugin that
// has the function. The sources are split so that a plugin links only what its original has
// (the DLLs keep unreferenced functions, /OPT:NOREF): PluginUtil.cpp (the first three),
// ComboUtil.cpp (ComboBox_SetCurSel, ComboBox_SelectStringExact), MassiveString.cpp and
// CommandHandler.cpp, each built into the plugin's own object folder. Security.dll links
// PluginUtil.cpp and CAS.dll PluginUtil.cpp and ComboUtil.cpp; Security therefore also carries
// ComboBox_GetCurSelData and Timestamp_Format, which nothing in it calls (two unreferenced
// functions its original does not have).
//
//   function                       SR_UserPunishment  ConcurrentUserLog  SR_Scheduler  Security    CAS
//   ListView_SetItemTextF          0x100175E0         0x100109A0         0x10013DA0    0x10012130  0x10020520
//   ComboBox_GetCurSelData         0x10017D70         0x10011120         0x10014510    -           0x10020CA0
//   ComboBox_SetCurSel             0x10017D60 (own)   -                  -             -           0x10020C90
//   ComboBox_SelectStringExact     0x10017D90 (own)   -                  -             -           0x10020CC0
//   Timestamp_Format               0x10009720         0x10005EF0         0x100078C0
//   ReadMassiveString              0x100098B0         -                  0x10007A50
//   InsertCommandHandlerWithCode   0x1000C260         -                  0x100087D0
//   CScopedFaceFont                -                  -                  0x10017B80 (and
//                                                                        ServerControl 0x1001EA00)

// The formatted text (4 KB, truncated) as the text of a list view cell (LVM_SETITEMA).
LRESULT ListView_SetItemTextF(HWND hList, int nItem, int nSubItem, const char* pszFormat, ...);

// The item data of the selected item of the combo box, 0 when none is selected.
LPARAM ComboBox_GetCurSelData(HWND hCombo);

// Selects the item of the combo box (ComboUtil.cpp).
LRESULT ComboBox_SetCurSel(HWND hCombo, int nItem);

// Selects the item whose text is exactly pszText; CB_ERR when there is none (ComboUtil.cpp).
LRESULT ComboBox_SelectStringExact(HWND hCombo, const char* pszText);

// "%d-%02d-%02d %02d:%02d:%02d" of the time (StringCchPrintfA into 260 characters).
std::string Timestamp_Format(const TIMESTAMP_STRUCT* pTime);

// WORD length and the characters of a massive message (an empty string for length 0).
void ReadMassiveString(ServerFramework::CMassiveMsg* pMassive, std::string& str);

// CWindowBase::InsertCommandHandler of the later window framework, with the notification code:
// the handler of WM_COMMAND MAKEWPARAM(wID, wCode) (the port's dispatcher looks up the whole
// wParam; its InsertCommandHandler is the one for code 0).
void InsertCommandHandlerWithCode(ServerFramework::CWindowBase* pWindow, WORD wID, WORD wCode,
                                  ServerFramework::PFN_WINDOW_HANDLER pfn);

template <class T>
inline void InsertCommandHandlerWithCode(T* pWindow, WORD wID, WORD wCode,
                                         LRESULT (T::*pfn)(WPARAM, LPARAM))
{
    InsertCommandHandlerWithCode(static_cast<ServerFramework::CWindowBase*>(pWindow), wID, wCode,
                                 static_cast<ServerFramework::PFN_WINDOW_HANDLER>(pfn));
}

// A font of the face and point size selected into the DC for the scope (2009 / 2010 window
// framework; constructor and destructor 0x10017B80 / 0x10017BE0 in SR_Scheduler).
class CScopedFaceFont : public ServerFramework::CGdiScopedObject
{
public:
    CScopedFaceFont(HDC hDC, int nPointSize, const char* pszFace)
    {
        int nHeight = MulDiv(nPointSize, GetDeviceCaps(hDC, LOGPIXELSY), 72);
        Select(hDC, CreateFontA(-nHeight, 0, 0, 0, 0, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0,
                                pszFace));
    }
};
