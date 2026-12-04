#include "client.h"
#include <mmsystem.h>                           // timeGetTime
#include <dbghelp.h>                            // MINIDUMP_EXCEPTION_INFORMATION (before BSDebug.h)
#include "BSLib/BSDebug.h"                      // BSDebugSet*, BSDebugOutput, BSDebugLoadDbgHelp, g_pfnMiniDumpWriteDump
#include "BSLib/PoolStl.h"                      // LString
#include "EngineCommon/MemPoolManager.h"        // g_MemPoolManager
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwFrameTime, InitFrameTime
#include "CGFXMainFrame.h"                      // g_pMainFrame (the CGame object), g_pControler
#include "CGFXVideo3d.h"                        // g_pCamera (the video object)
#include "CControler.h"                         // CControler::WindowProc
#include "CProcess.h"
#include "CMsgHooker.h"                         // g_pMsgHooker, MsgHooker_Startup / MsgHooker_Shutdown
#include "CLockedQueue.h"
#include "SGWndRuntimeClass.h"
#include "SLogEntry.h"
#include "SClientSettingsView.h"                // g_clientSettings
#include "StringConvert.h"                      // WideToLString
#include <stdio.h>                              // sprintf_s
#include <stdlib.h>                             // srand, rand, atol, __argv
#include <string.h>                             // strlen, strcpy_s, strcat_s
#include <wchar.h>                              // wcslen, wcscpy_s
#include <string>

// --- foreign functions --------------------------------------------------------------------------------
// The CGame object (0x00EECE80) is not ported yet: WinMain reaches its virtual slots through g_pMainFrame
// (the same object). 0x849110 is a non-virtual CGame member (text tables, fonts, the exception filter
// again); VC8 forbids __thiscall on a free function, so it is a typed pointer with the receiver first.
extern char (__thiscall* sub_849110)(CGFXMainFrame* pGame);                       // 0x849110 (CGame)
// 0xB78EE0 (index lib): third-party library start-up InitInstance runs right after CreateWindowExA.
extern int sub_B78EE0();                                                          // 0xB78EE0 (lib)
// 0xB3F380 (index lib): append the "OS : ..", "CPU : .." and "Memory : .." lines to *pOut.
extern void sub_B3F380(std::string* pOut);                                        // 0xB3F380 (lib)
// CPSTitle (unported): the server list screen; WndProc hands it the server-status message.
extern SGWndRuntimeClass g_CPSTitleRuntimeClass;                                  // 0x00EEDBC4
extern int (__thiscall* CPSTitle_UpdateServerStatus)(CProcess* pTitle, WPARAM wParam, LPARAM lParam); // 0x869480

extern SClientSettingsView g_clientSettings;                                      // 0x00EED578

// --- resources (the wizard's resource.h ids) ------------------------------------------------------------
enum
{
    IDS_APP_TITLE = 103,        // the window title
    IDC_CLIENT    = 109,        // the window class name and the accelerator table
    IDI_CLIENT    = 132,        // the large icon
    IDI_SMALL     = 108,        // the small icon
};

// The message the server-status code posts to the game window (WM_USER + 0x96).
const UINT WM_SERVER_STATUS = 0x496;

const DWORD MAX_LOG_LINES = 1000;   // EnqueueLogMessage keeps at most this many lines

// --- globals --------------------------------------------------------------------------------------------
BOOL  g_bDevMode = FALSE;                       // 0x00EECC14
WCHAR g_szServerName[128];                      // 0x00EED9C0
WCHAR g_szCharacterName[128];                   // 0x00EEDAC0

static HINSTANCE  s_hInst;                      // 0x00EECC44 the instance (InitInstance)
static CHAR       s_szTitle[100];               // 0x00EECCB0 the window title
static CHAR       s_szWindowClass[100];         // 0x00EECC48 the window class name
static SYSTEMTIME s_stStartTime;                // 0x00EECC20 local time at start-up (written into dumps)
static DWORD      s_dwStartTime;                // 0x00EECD14 timeGetTime at start-up (written into dumps)
static bool       s_bDumpWritten;               // 0x00EECD18 the crash filter ran once
static char       s_cDumpTag = 'N';             // 0x00EC2454 dump file name tag: 'V' once an assert fired
// 0x00EC2450: the build stamp written into the dump's information block.
static const char* s_pszBuildInfo = "Build(exe) : [2000-00-00] [00:00:00]";
// 0x00EECD1C: the debug-log lines BSDebugOutput produced (newest last).
static CLockedQueue<SLogEntry*> s_logQueue;

// --- the BSLib hooks ------------------------------------------------------------------------------------
// 0x830DA0: the BSLib assert callback. Logs the assert and, unless the developer mode runs windowed,
// crashes deliberately so that TopLevelExceptionFilter writes a dump.
static void AssertFailHandler(int nLine, const char* pszFile, const char* pszExpr)
{
    s_cDumpTag = 'V';
    BSDebugOutput("ASSERT(\"%s\"), %d, %s", pszExpr, nLine, pszFile);
    if ( !g_pCamera->m_bWindowed || !g_bDevMode )
        *(volatile BYTE*)NULL = 0;   // access violation -> TopLevelExceptionFilter
}

// 0x8327D0: the BSLib debug-output callback: queue the line with the frame time, dropping the oldest
// lines beyond MAX_LOG_LINES.
static void EnqueueLogMessage(const char* pszText)
{
    while ( s_logQueue.GetCount() >= MAX_LOG_LINES )
        delete s_logQueue.Pop();

    SLogEntry* pEntry = new SLogEntry;
    pEntry->dwTime  = g_dwFrameTime;
    pEntry->strText = pszText;
    s_logQueue.Push(pEntry);
}

// --- start-up -------------------------------------------------------------------------------------------
// 0x830C30: the launcher handshake: lpCmdLine carries the launcher's window handle. Both launcher
// mutexes must exist; then the launcher is told to close (WM_DESTROY) and waited for (5 s).
static bool CheckLauncherHandshake(const char* pszCmdLine)
{
    HWND hLauncher = (HWND)(LONG_PTR)atol(pszCmdLine);
    HANDLE hLauncherMutex = CreateMutexA(NULL, FALSE, "Silkroad Online Launcher");
    if ( GetLastError() != ERROR_ALREADY_EXISTS )
        return false;
    HANDLE hReadyMutex = CreateMutexA(NULL, FALSE, "Ready");
    if ( GetLastError() != ERROR_ALREADY_EXISTS )
        return false;
    CloseHandle(hLauncherMutex);
    CloseHandle(hReadyMutex);

    DWORD dwProcessId;
    GetWindowThreadProcessId(hLauncher, &dwProcessId);
    typedef HANDLE (WINAPI* PFN_OPENPROCESS)(DWORD, BOOL, DWORD);
    PFN_OPENPROCESS pfnOpenProcess =
        (PFN_OPENPROCESS)GetProcAddress(GetModuleHandleA("kernel32.dll"), "OpenProcess");
    HANDLE hProcess = pfnOpenProcess(PROCESS_ALL_ACCESS, FALSE, dwProcessId);
    PostMessageA(hLauncher, WM_DESTROY, 0, 0);
    if ( WaitForSingleObject(hProcess, 5000) == WAIT_TIMEOUT )
        return false;
    CloseHandle(hProcess);
    return true;
}

// 0x8311C0: the window procedure. The server-status message goes to the server list screen when it is
// the current process; everything else to the input controller.
static LRESULT CALLBACK WndProc(HWND hWnd, UINT nMsg, WPARAM wParam, LPARAM lParam)
{
    if ( nMsg != WM_SERVER_STATUS )
        return g_pControler->WindowProc(hWnd, nMsg, wParam, lParam);

    CProcess* pProcess = g_pMainFrame->m_pProcess;
    if ( pProcess->IsKindOf(&g_CPSTitleRuntimeClass) )
        CPSTitle_UpdateServerStatus(pProcess, wParam, lParam);
    return 0;
}

// 0x831310
static ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXA wcex;
    wcex.cbSize        = sizeof(WNDCLASSEXA);
    wcex.style         = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wcex.lpfnWndProc   = WndProc;
    wcex.cbClsExtra    = 0;
    wcex.cbWndExtra    = 0;
    wcex.hInstance     = hInstance;
    wcex.hIcon         = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_CLIENT));
    wcex.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wcex.hbrBackground = NULL;
    wcex.lpszMenuName  = NULL;
    wcex.lpszClassName = s_szWindowClass;
    wcex.hIconSm       = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_SMALL));
    return RegisterClassExA(&wcex);
}

// 0x831060: create the 1024 x 768 popup game window centred on the desktop, hook it, and hand it to the
// main frame (the original stores into the static CGame object; g_pMainFrame is that object).
// nCmdShow is unused: the window is shown by the video set-up.
static BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    s_hInst = hInstance;

    RECT rcDesktop;
    GetClientRect(GetDesktopWindow(), &rcDesktop);
    HWND hWnd = CreateWindowExA(0, s_szWindowClass, s_szTitle, WS_POPUP | WS_CLIPCHILDREN,
                                (rcDesktop.right - 1024) / 2, (rcDesktop.bottom - 768) / 2, 1024, 768,
                                GetDesktopWindow(), NULL, hInstance, NULL);
    sub_B78EE0();
    if ( !hWnd )
        return FALSE;

    RECT rcWindow = { 0, 0, 1024, 768 };
    AdjustWindowRect(&rcWindow, GetWindowLongA(hWnd, GWL_STYLE), FALSE);
    RECT rcScreen;
    GetWindowRect(GetDesktopWindow(), &rcScreen);
    int x = rcScreen.right  > 1024 ? rcScreen.right / 2 - 512 : 0;
    int y = rcScreen.bottom > 768  ? rcScreen.bottom / 2 - 384 : 0;
    SetWindowPos(hWnd, NULL, x, y, rcWindow.right - rcWindow.left, rcWindow.bottom - rcWindow.top,
                 SWP_NOZORDER | SWP_NOACTIVATE);

    if ( g_pMsgHooker )
        g_pMsgHooker->InstallHooks(hWnd);

    g_pMainFrame->m_hWnd            = hWnd;
    g_pMainFrame->m_hInstance       = hInstance;
    g_pMainFrame->m_bHardwareRender = 1;
    return TRUE;
}

// 0x8328C0
int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    // The original first calls the empty function 0x831B20 and returns when EAX is 0 afterwards (a
    // stripped start-up check); EAX is never 0 there, so start-up always continues.
    s_dwStartTime = timeGetTime();
    GetLocalTime(&s_stStartTime);
    SetUnhandledExceptionFilter(TopLevelExceptionFilter);
    BSDebugSetAssertCallback(AssertFailHandler);
    if ( g_bDevMode )
        BSDebugSetFlags(0x512, 0x52A);
    else
        BSDebugSetFlags(0x512, 0x501);
    BSDebugSetOutputCallback(EnqueueLogMessage);
    InitFrameTime();
    BSDebugOutput("Start Program");

    LoadStringA(hInstance, IDS_APP_TITLE, s_szTitle, 100);
    LoadStringA(hInstance, IDC_CLIENT, s_szWindowClass, 100);

    // One client at a time: a second start brings the running one to the front. (The original also
    // passes three banner lines to a stripped logger, 0x49D620.)
    CreateMutexA(NULL, FALSE, "Silkroad Client");
    if ( GetLastError() == ERROR_ALREADY_EXISTS )
    {
        HWND hRunning = FindWindowA(s_szWindowClass, s_szTitle);
        if ( hRunning )
            SetForegroundWindow(hRunning);
        return 0;
    }

    srand(timeGetTime());

    // The shipped client is patched here (0x8329DA: the developer-mode test jumps straight past the
    // check), so it starts without the launcher. Kept switched off for that reason.
    static const bool kLauncherCheck = false;
    if ( kLauncherCheck && !g_bDevMode && !CheckLauncherHandshake(lpCmdLine) )
    {
        MessageBoxA(NULL, "Please Execute the \"Silkroad.exe.\"", "ERROR", MB_OK);
        return 0;
    }

    sub_849110(g_pMainFrame);
    MsgHooker_Startup();
    if ( g_pMsgHooker )
        g_pMsgHooker->Slot0();

    MyRegisterClass(hInstance);
    if ( !InitInstance(hInstance, nCmdShow) )
        return 0;

    HACCEL hAccelTable = LoadAcceleratorsA(hInstance, MAKEINTRESOURCEA(IDC_CLIENT));
    g_pMainFrame->Initialize(0);   // CGame::InitializeGame (0x841A60)
    // The original compares 0x00EECC18 here, but the branch it guarded is patched to NOPs, so the
    // assignment always runs.
    g_clientSettings.dwValue160 = 5;

    // Idle: one frame whenever no message waits; Alt+Tab and the Alt key are filtered outside the
    // developer mode.
    MSG msg;
    for ( ;; )
    {
        while ( !PeekMessageA(&msg, NULL, 0, 0, PM_NOREMOVE) )
            g_pMainFrame->ProcessFrame();
        if ( !GetMessageA(&msg, NULL, 0, 0) )
            break;
        if ( TranslateAcceleratorA(msg.hwnd, hAccelTable, &msg) )
            continue;

        if ( !g_bDevMode && GetKeyState(VK_MENU) < 0 && msg.wParam == VK_TAB )
        {
            if ( msg.message == WM_KEYDOWN || msg.message == WM_KEYUP || msg.message == WM_CHAR
                 || msg.message == WM_SYSKEYDOWN || msg.message == WM_SYSKEYUP )
                continue;
        }
        else if ( msg.wParam == VK_MENU && (msg.message == WM_SYSKEYDOWN || msg.message == WM_SYSKEYUP) )
        {
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    g_pMainFrame->SetNextProcess(NULL);   // CGame::StopGame (0x834FA0)
    g_MemPoolManager.ClearAll();
    while ( s_logQueue.GetCount() != 0 )
        delete s_logQueue.Pop();
    MsgHooker_Shutdown();
    return (int)msg.wParam;
}

// --- the crash filter -----------------------------------------------------------------------------------
// 0x830D10
int GetExecutableDirectory(char* pszOut, rsize_t cbOut)
{
    strcpy_s(pszOut, cbOut, __argv[0]);
    int i = (int)strlen(pszOut) - 1;
    for ( ; i >= 0; --i )
    {
        if ( pszOut[i] == '\\' )
        {
            pszOut[i + 1] = '\0';
            return i;
        }
    }
    return i;
}

// 0x830D60: <exe dir>\Dump\ (created; also made the current directory's parent).
static errno_t GetDumpDirectory(char* pszOut, rsize_t cbOut)
{
    GetExecutableDirectory(pszOut, cbOut);
    SetCurrentDirectoryA(pszOut);
    CreateDirectoryA("Dump", NULL);
    return strcat_s(pszOut, cbOut, "Dump\\");
}

// 0x832110
LONG WINAPI TopLevelExceptionFilter(EXCEPTION_POINTERS* pExceptionInfo)
{
    BSDebugOutput("Terminate Program");

    if ( !s_bDumpWritten )
    {
        MsgHooker_Shutdown();
        if ( g_pCamera )
            g_pCamera->ReleaseDisplay();
        // (the original reads the window of the static CGame object; g_pMainFrame points at it)
        if ( g_pMainFrame->GetHWnd() )
            ShowWindow(g_pMainFrame->GetHWnd(), SW_HIDE);
    }

    if ( !BSDebugLoadDbgHelp() || s_bDumpWritten )
        return EXCEPTION_EXECUTE_HANDLER;
    s_bDumpWritten = true;

    // <exe dir>\Dump\<digit><tag>[date time]_<random>_<value> <server>_<character>.dmp
    SYSTEMTIME stNow;
    GetLocalTime(&stNow);
    char szDumpDir[MAX_PATH];
    GetDumpDirectory(szDumpDir, MAX_PATH);
    char szFileName[MAX_PATH];
    {
        LString strCharacter = WideToLString(g_szCharacterName);
        LString strServer    = WideToLString(g_szServerName);
        sprintf_s(szFileName, MAX_PATH, "%s%d%c[%04d-%02d-%02d %02d-%02d-%02d]_%02d_%02d %s_%s.dmp",
                  szDumpDir, g_clientSettings.dwValue0F0 % 10, s_cDumpTag,
                  stNow.wYear, stNow.wMonth, stNow.wDay, stNow.wHour, stNow.wMinute, stNow.wSecond,
                  rand() % 100, g_clientSettings.dwValue118, strServer.c_str(), strCharacter.c_str());
    }

    // 1. the minidump
    HANDLE hFile = CreateFileA(szFileName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    MINIDUMP_EXCEPTION_INFORMATION mei;
    mei.ThreadId          = GetCurrentThreadId();
    mei.ExceptionPointers = pExceptionInfo;
    mei.ClientPointers    = FALSE;
    g_pfnMiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), hFile, MiniDumpScanMemory, &mei,
                           NULL, NULL);

    // 2. the log block: line count, start-up time, then per line its time, length and text (without the
    // trailing newline); the queue is emptied
    DWORD dwLogOffset = SetFilePointer(hFile, 0, NULL, FILE_END);
    DWORD dwWritten;
    DWORD dwLineCount = (DWORD)s_logQueue.GetCount();
    WriteFile(hFile, &dwLineCount, 4, &dwWritten, NULL);
    WriteFile(hFile, &s_stStartTime, sizeof(SYSTEMTIME), &dwWritten, NULL);
    WriteFile(hFile, &s_dwStartTime, 4, &dwWritten, NULL);
    while ( s_logQueue.GetCount() != 0 )
    {
        SLogEntry* pEntry = s_logQueue.Pop();
        WriteFile(hFile, &pEntry->dwTime, 4, &dwWritten, NULL);
        WORD wLength = (WORD)(pEntry->strText.size() - 1);
        WriteFile(hFile, &wLength, 2, &dwWritten, NULL);
        WriteFile(hFile, pEntry->strText.c_str(), wLength, &dwWritten, NULL);
        delete pEntry;
    }
    WriteFile(hFile, &dwLogOffset, 4, &dwWritten, NULL);

    // 3. the information block: system, graphics card and driver, build stamp
    DWORD dwInfoOffset = SetFilePointer(hFile, 0, NULL, FILE_CURRENT);
    std::string strSystem;
    sub_B3F380(&strSystem);
    LString strInfo(strSystem.c_str());
    if ( g_pCamera )
    {
        strInfo.append("Graphic Card : ");
        strInfo.append(g_pCamera->m_strDeviceStats);
        const LARGE_INTEGER& version =
            g_pCamera->m_d3dSettings.pFullscreen_AdapterInfo->AdapterIdentifier.DriverVersion;
        char szVersion[256];
        sprintf_s(szVersion, 256, "\r\nGraphic Card Version : %d.%d.%04d.%04d",
                  HIWORD(version.HighPart), LOWORD(version.HighPart),
                  HIWORD(version.LowPart), LOWORD(version.LowPart));
        strInfo.append(szVersion);
        strInfo.append("\r\nGraphic Driver Date : ");
        strInfo.append(g_clientSettings.strGraphicDriverDate, 0, LString::npos);
        strInfo.append("\r\n");
        strInfo.append(s_pszBuildInfo);
        strInfo.append("\r\n");
    }
    WriteFile(hFile, strInfo.c_str(), (DWORD)strInfo.size(), &dwWritten, NULL);
    WriteFile(hFile, &dwInfoOffset, 4, &dwWritten, NULL);
    CloseHandle(hFile);

    // 4. hand the dump to the error reporter
    char szSender[512];
    GetExecutableDirectory(szSender, 512);
    strcat_s(szSender, 512, "SilkErrSender.exe");
    if ( wcslen(g_szServerName) == 0 )
        wcscpy_s(g_szServerName, 128, L"LogIn");
    char szCmdLine[512];
    sprintf_s(szCmdLine, 512, "\"%s\" /\"dmp.sro.joymax.com\" \"%s\" \"%d\" \"%d\" \"%d\"",
              szSender, szFileName, g_clientSettings.dwValue118, g_clientSettings.dwValue160, 1);
    WinExec(szCmdLine, SW_SHOW);
    return EXCEPTION_EXECUTE_HANDLER;
}
