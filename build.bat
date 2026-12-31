@echo off
setlocal
cd /d "%~dp0"

set "VCVARS=D:\VS2022\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" (
    for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath`) do (
        set "VCVARS=%%i\VC\Auxiliary\Build\vcvars64.bat"
    )
)

call "%VCVARS%" >nul
if errorlevel 1 (
    echo [ERROR] Failed to initialize MSVC x64 environment.
    exit /b 1
)

if not exist build mkdir build

echo [1/3] Compiling resources...
rc /nologo /i res /c 65001 /fo build\app.res res\app.rc
if errorlevel 1 exit /b 1

echo [2/3] Compiling C++ sources (Release x64, static CRT /MT)...
cl /nologo /std:c++17 /O2 /Oi /GL /MT /DNDEBUG /EHsc /utf-8 /W4 /DUNICODE /D_UNICODE ^
   /Fo:build\ /Fe:zFade.exe ^
   src\main.cpp src\config.cpp src\sound.cpp src\engine.cpp src\overlay.cpp src\tray.cpp src\settings_dlg.cpp ^
   build\app.res ^
   /link /LTCG /OPT:REF /OPT:ICF /SUBSYSTEM:WINDOWS ^
   user32.lib gdi32.lib gdiplus.lib shell32.lib comdlg32.lib comctl32.lib advapi32.lib wtsapi32.lib winmm.lib uxtheme.lib
if errorlevel 1 exit /b 1

echo [3/3] Build succeeded!
for %%F in (zFade.exe) do echo Output: %%~fF (%%~zF bytes)

if /i not "%~1"=="test" exit /b 0
mt.exe -nologo -inputresource:zFade.exe;#1 -out:build\release.manifest || exit /b 1
findstr /C:"PerMonitorV2" build\release.manifest >nul || exit /b 1
echo PASS: PerMonitorV2 manifest in zFade.exe
set "TESTDIR=build\test-%RANDOM%-%RANDOM%"
mkdir "%TESTDIR%" || exit /b 1
set "TESTFLAGS=/nologo /std:c++17 /MT /EHsc /utf-8 /W4 /UNDEBUG /DUNICODE /D_UNICODE"
cl %TESTFLAGS% /Fo:%TESTDIR%\ /Fe:%TESTDIR%\layout.exe tests\reminder.cpp || exit /b 1
"%TESTDIR%\layout.exe" || exit /b 1
cl %TESTFLAGS% /Fo:%TESTDIR%\ /Fe:%TESTDIR%\integration.exe ^
   tests\win32.cpp src\config.cpp src\sound.cpp src\overlay.cpp src\tray.cpp src\settings_dlg.cpp ^
   build\app.res /link /SUBSYSTEM:CONSOLE ^
   user32.lib gdi32.lib gdiplus.lib shell32.lib comdlg32.lib comctl32.lib advapi32.lib winmm.lib uxtheme.lib
if errorlevel 1 exit /b 1
"%TESTDIR%\integration.exe" || exit /b 1
endlocal
