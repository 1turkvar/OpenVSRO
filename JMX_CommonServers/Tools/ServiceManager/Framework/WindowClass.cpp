#include "WindowClass.h"

#include "ServerFramework/WindowBase.h"

// 0x458C60
bool SMC_RegisterWindowClass(HINSTANCE hInstance, HCURSOR hCursor, LPCSTR pszClassName,
                             HBRUSH hbrBackground)
{
    WNDCLASSA wc;
    wc.hCursor = hCursor;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.lpszMenuName = NULL;
    wc.hInstance = hInstance;
    wc.hIcon = NULL;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.hbrBackground = hbrBackground;
    wc.lpszClassName = pszClassName;
    wc.lpfnWndProc = ServerFramework::CWindowBase::StaticWndProc;
    return RegisterClassA(&wc) != 0;
}
