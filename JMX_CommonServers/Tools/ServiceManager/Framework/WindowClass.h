#pragma once

#include <windows.h>

// 0x458C60 (the plugins' copies: SR_UserPunishment 0x1000BE60, UserControl 0x10005020):
// CWindowBase::RegisterWindowClass of the 2008 window framework the console is built
// on: like ServerFramework::CWindowBase::RegisterWindowClass (CS_HREDRAW | CS_VREDRAW, the shared
// window procedure CWindowBase::StaticWndProc), with the cursor and the background brush as
// arguments.
bool SMC_RegisterWindowClass(HINSTANCE hInstance, HCURSOR hCursor, LPCSTR pszClassName,
                             HBRUSH hbrBackground);
