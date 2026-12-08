@echo off
rem Builds targets of the Makefile with Ninja and the repository's own toolchain.
rem
rem   build.cmd                 the libraries (the Makefile's "all")
rem   build.cmd gameserver      SR_GameServer.exe
rem   build.cmd servers         every server exe
rem   build.cmd FAST=1 client   sro_client.exe without /GL and /LTCG, into build\fast
rem   build.cmd clean client    a clean sro_client.exe
rem   build.cmd NMAKE=1 ...     the same with nmake instead of Ninja (no Ninja needed)
rem
rem NAME=VALUE arguments are Makefile macros (FAST, DXSDK_LIB, CLIENT_RES, LAUNCHER_RES,
rem CLIENT_UI_LANGUAGE, SECURITY_CONSTANTS, DB_FETCH_SINGLE_ROW, OUT), the others are targets.
rem tools\gen_ninja.py writes build\build.ninja (FAST=1: build\fast\build.ninja) from the Makefile
rem when it is missing or the macros changed, and runs toolchain\ninja\ninja.exe on it; the build
rem file regenerates itself when the Makefile changes. "clean" deletes the configuration's output
rem folder like "nmake clean".
rem
rem Needs toolchain\msvc8sp1 and toolchain\ninja (tools\setup.ps1 fetches both), Python on PATH
rem and, for the client, DXSDK_LIB - toolchain\local.cmd sets that, and tools\setup.ps1 writes it.
rem
rem setlocal restores the current directory as well, so no pushd/popd is needed: cmd keeps
rem reading this file from the directory it was started in.
setlocal
cd /d "%~dp0"
if not exist "toolchain\msvc8sp1\VC\bin\cl.exe" (
    echo [build.cmd] The VC++ 2005 SP1 toolchain is missing.
    echo [build.cmd] Run: powershell -ExecutionPolicy Bypass -File tools\setup.ps1
    exit /b 1
)
call "toolchain\env.cmd"
rem cmd splits arguments at "=", so the arguments are parsed by gen_ninja.py from %*.
echo(%*| findstr /i /r /c:"\<NMAKE=1\>" >nul && goto nmake
where python >nul 2>nul || (
    echo [build.cmd] Python is not on PATH as "python" ^(docs\INSTALL.md^).
    echo [build.cmd] build.cmd NMAKE=1 ... builds with nmake without it.
    exit /b 1
)
python -I tools\gen_ninja.py --build %*
exit /b %ERRORLEVEL%

:nmake
if "%~1"=="" (nmake all) else (nmake %*)
exit /b %ERRORLEVEL%
