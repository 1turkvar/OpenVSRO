#pragma once

// ScreenPrimitives.h: the screen-space primitives in one colour (free cdecl functions 0x841F30 ..
// 0x842230; no owner class in the binary, file name ours). They draw untextured pre-transformed
// vertices with the colour as the texture factor.

#include <windows.h>

// 0x842230: the rectangle (nLeft, nTop) .. (nRight, nBottom) filled with dwColor.
void DrawScreenFilledRect(int nLeft, int nTop, int nRight, int nBottom, DWORD dwColor);
