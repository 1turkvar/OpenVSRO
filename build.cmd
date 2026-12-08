@echo off
rem Builds targets of targets.py (the build description) with Ninja and the repository's own
rem toolchain.
rem
rem   build.cmd                 the libraries ("all")
rem   build.cmd gameserver      SR_GameServer.exe
rem   build.cmd servers         every server exe
rem   build.cmd FAST=1 client   sro_client.exe without /GL and /LTCG, into build\fast
rem   build.cmd clean client    a clean sro_client.exe
rem
rem NAME=VALUE arguments are options of targets.py (FAST, OUT, DXSDK_LIB, CLIENT_RES,
rem LAUNCHER_RES, CLIENT_UI_LANGUAGE, SECURITY_CONSTANTS, DB_FETCH_SINGLE_ROW, OPENVSRO_RELEASE,
rem CRASH_REPORT_URL, AGENT_XTRAP_DETECTION_OFF), the others are targets. tools\gen_ninja.py writes
rem build\build.ninja (FAST=1: build\fast\build.ninja) from targets.py when it is missing or the
rem options changed, and runs toolchain\ninja\ninja.exe on it; the build file writes itself again
rem when targets.py changes. "clean" deletes the configuration's output folder.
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
where python >nul 2>nul || (
    echo [build.cmd] Python is not on PATH as "python" ^(docs\INSTALL.md^).
    exit /b 1
)
rem cmd splits arguments at "=", so gen_ninja.py parses them from %*.
python -I tools\gen_ninja.py --build %*
exit /b %ERRORLEVEL%
