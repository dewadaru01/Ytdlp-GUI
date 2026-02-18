@echo off
REM ================================================================
REM  build.bat  -  Build yt-dlp GUI Wrapper
REM  Supports: MinGW-w64 (g++) and MSVC (cl.exe)
REM  Usage:
REM    build.bat          -> auto-detect compiler
REM    build.bat mingw    -> force MinGW-w64
REM    build.bat msvc     -> force MSVC
REM ================================================================
setlocal EnableDelayedExpansion

set APP_NAME=ytdlp-gui
set SRC=main.cpp
set OUT=%APP_NAME%.exe

REM ── Detect or override compiler ───────────────────────────────
set COMPILER=auto
if not "%1"=="" set COMPILER=%1

if /i "%COMPILER%"=="auto" (
    where g++ >nul 2>&1
    if !errorlevel!==0 (
        set COMPILER=mingw
    ) else (
        where cl >nul 2>&1
        if !errorlevel!==0 (
            set COMPILER=msvc
        ) else (
            echo [ERROR] Neither g++ nor cl.exe found in PATH.
            echo  - For MinGW-w64: https://www.mingw-w64.org/
            echo  - For MSVC:      Run from a "Developer Command Prompt"
            exit /b 1
        )
    )
)

REM ── Create a minimal resource file for the manifest ───────────
echo #include ^<windows.h^> > res_tmp.rc
echo 1 MANIFEST CREATEPROCESS_MANIFEST_RESOURCE_ID ^{ >> res_tmp.rc
echo ^"^<?xml version='1.0' encoding='UTF-8' standalone='yes'^?^>^" >> res_tmp.rc
echo ^"^<assembly xmlns='urn:schemas-microsoft-com:asm.v1'^" >> res_tmp.rc
echo ^"  manifestVersion='1.0'^>^" >> res_tmp.rc
echo ^"^<dependency^>^<dependentAssembly^>^" >> res_tmp.rc
echo ^"^<assemblyIdentity type='win32' name='Microsoft.Windows.Common-Controls'^" >> res_tmp.rc
echo ^"  version='6.0.0.0' processorArchitecture='*'^" >> res_tmp.rc
echo ^"  publicKeyToken='6595b64144ccf1df' language='*'/^>^" >> res_tmp.rc
echo ^"^</dependentAssembly^>^</dependency^>^</assembly^>^" >> res_tmp.rc
echo ^} >> res_tmp.rc

REM ================================================================
REM  MinGW-w64 build
REM ================================================================
if /i "%COMPILER%"=="mingw" (
    echo [BUILD] Using MinGW-w64 ^(g++^)
    echo [BUILD] Compiling resources...

    windres res_tmp.rc -o res_tmp.o >nul 2>&1
    if !errorlevel! neq 0 (
        echo [WARN] windres not found or failed; skipping manifest.
        set RESOBJ=
    ) else (
        set RESOBJ=res_tmp.o
    )

    echo [BUILD] Compiling %SRC% ...
    g++ ^
        -std=c++17 ^
        -O2 ^
        -DUNICODE -D_UNICODE ^
        -mwindows ^
        -municode ^
        -static -static-libgcc -static-libstdc++ ^
        -Wall -Wextra -Wno-unused-parameter ^
        %SRC% !RESOBJ! ^
        -lcomctl32 -lshell32 -lole32 -lcomdlg32 ^
        -o %OUT%

    if !errorlevel! neq 0 (
        echo [FAIL] Compilation failed.
        del /f /q res_tmp.rc res_tmp.o 2>nul
        exit /b 1
    )
    echo [OK] Build succeeded: %OUT%
    del /f /q res_tmp.rc res_tmp.o 2>nul
    goto :done
)

REM ================================================================
REM  MSVC build
REM ================================================================
if /i "%COMPILER%"=="msvc" (
    echo [BUILD] Using MSVC ^(cl.exe^)
    echo [BUILD] Compiling resources...

    rc.exe /nologo /fo res_tmp.res res_tmp.rc >nul 2>&1
    if !errorlevel! neq 0 (
        echo [WARN] rc.exe not found or failed; skipping manifest.
        set RESOBJ=
    ) else (
        set RESOBJ=res_tmp.res
    )

    echo [BUILD] Compiling %SRC% ...
    cl.exe /nologo /std:c++17 /O2 /EHsc ^
        /DUNICODE /D_UNICODE ^
        /W3 ^
        %SRC% !RESOBJ! ^
        /link ^
        /SUBSYSTEM:WINDOWS ^
        /ENTRY:wWinMainCRTStartup ^
        comctl32.lib shell32.lib ole32.lib comdlg32.lib user32.lib gdi32.lib ^
        /OUT:%OUT%

    if !errorlevel! neq 0 (
        echo [FAIL] Compilation failed.
        del /f /q res_tmp.rc res_tmp.res *.obj 2>nul
        exit /b 1
    )
    echo [OK] Build succeeded: %OUT%
    del /f /q res_tmp.rc res_tmp.res *.obj 2>nul
    goto :done
)

echo [ERROR] Unknown compiler: %COMPILER%. Use "mingw" or "msvc".
exit /b 1

:done
echo.
echo [INFO] Next steps:
echo   1. Place yt-dlp.exe inside a folder named "yt-dlp\" next to %OUT%
echo   2. Or ensure Python + yt-dlp is installed and on PATH
echo   3. Run: %OUT%
exit /b 0