#pragma once

#include <windows.h>
#include <d3d9.h>            // IDirect3DDevice9, D3DFORMAT

// DXUtil.h: the helpers of the DirectX 9 SDK sample framework (dxutil.cpp / d3dutil.cpp) that the
// client's Direct3D application core calls. The framework sources are linked into the client as they
// are (index rows lib:dxutil / lib:d3dutil, plus the timer and cursor helpers indexed as free
// functions); the declarations carry the SDK names and signatures, with the client addresses.

// DXUtil_Timer commands (dxutil.h).
enum TIMER_COMMAND
{
    TIMER_RESET,              // 0 reset the timer
    TIMER_START,              // 1 start the timer
    TIMER_STOP,               // 2 stop (pause) the timer
    TIMER_ADVANCE,            // 3 advance the timer by 0.1 seconds
    TIMER_GETABSOLUTETIME,    // 4 the absolute system time
    TIMER_GETAPPTIME,         // 5 the current application time
    TIMER_GETELAPSEDTIME,     // 6 the time since the last TIMER_GETELAPSEDTIME call
};

// 0x00BAF340 (index name ApplicationTimer): performs the timer command; returns the requested time
// in seconds (0 for the control commands).
FLOAT __stdcall DXUtil_Timer(TIMER_COMMAND command);

// 0x00BAF820 (lib:dxutil): copies an ANSI string into a TCHAR buffer of cchDestChar characters.
HRESULT DXUtil_ConvertAnsiStringToGenericCch(TCHAR* tstrDestination, const CHAR* strSource, int cchDestChar);

// 0x00BB3720 (index name SetDeviceCursor): builds the device cursor image from a Win32 cursor.
HRESULT D3DUtil_SetDeviceCursor(IDirect3DDevice9* pd3dDevice, HCURSOR hCursor, BOOL bAddWatermark);

// 0x00BB4140 (lib:d3dutil): the name of a D3DFORMAT ("D3DFMT_X8R8G8B8", or without the prefix).
LPCTSTR D3DUtil_D3DFormatToString(D3DFORMAT format, bool bWithPrefix);
