#include "PluginUtil.h"

// Combo box helpers of the 2008 framework that only some plugins carry (CAS.dll links this file;
// SR_UserPunishment keeps its own copies in PunishmentUtil.cpp). Kept apart from
// PluginUtil.cpp so that a plugin links only what its original has (the DLLs keep unreferenced
// functions, /OPT:NOREF).

// CAS 0x10020C90 (SR_UserPunishment 0x10017D60)
LRESULT ComboBox_SetCurSel(HWND hCombo, int nItem)
{
    return SendMessageA(hCombo, CB_SETCURSEL, nItem, 0);
}

// CAS 0x10020CC0 (SR_UserPunishment 0x10017D90)
LRESULT ComboBox_SelectStringExact(HWND hCombo, const char* pszText)
{
    LRESULT nItem = SendMessageA(hCombo, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)pszText);
    if (nItem == CB_ERR)
        return nItem;
    return ComboBox_SetCurSel(hCombo, (int)nItem);
}
