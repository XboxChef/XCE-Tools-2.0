@echo off
rem Builds XCE_Tools2.exe without C++Builder: the unchanged units on the mini-VCL in win32port\, with clang-cl
rem (or MSVC cl if clang-cl is not installed) for 32-bit Windows. Needs Python (py), Visual Studio or the Build
rem Tools with the x86 C++ tools, and the Windows SDK. Output: win32port\build\XCE_Tools2.exe
setlocal
cd /d "%~dp0"

set OUT=win32port\build
if not exist "%OUT%" mkdir "%OUT%"

py -I tools\dfm2cpp.py win32port\gen Main.dfm Memory.dfm Allocate.dfm Search.dfm Search2.dfm Break.dfm
if errorlevel 1 exit /b 1

if defined VCINSTALLDIR if /i "%VSCMD_ARG_TGT_ARCH%"=="x86" goto haveenv
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
	echo vswhere.exe not found: install Visual Studio or the Build Tools with the C++ x86 tools.
	exit /b 1
)
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VSDIR=%%i"
call "%VSDIR%\VC\Auxiliary\Build\vcvars32.bat" >nul 2>&1
if errorlevel 1 exit /b 1
:haveenv

set "CC=%ProgramFiles%\LLVM\bin\clang-cl.exe"
set CCFLAGS=--target=i686-pc-windows-msvc -Wno-unknown-pragmas -Wno-microsoft-goto
if exist "%CC%" goto havecc
set CC=cl.exe
set CCFLAGS=/wd4068
:havecc

set SOURCES=Trainer_Tools2.cpp Main.cpp Memory.cpp Allocate.cpp Search.cpp Search2.cpp Break.cpp win32port\minivcl.cpp win32port\gen\Main_dfm.cpp win32port\gen\Memory_dfm.cpp win32port\gen\Allocate_dfm.cpp win32port\gen\Search_dfm.cpp win32port\gen\Search2_dfm.cpp win32port\gen\Break_dfm.cpp

rc.exe /nologo /I . /fo "%OUT%\Trainer_Tools2.res" win32port\Trainer_Tools2.rc
if errorlevel 1 exit /b 1

rem CCFLAGS goes after /W3, which would otherwise turn the warnings it silences back on.
"%CC%" /nologo /std:c++17 /O2 /EHsc /MT /W3 %CCFLAGS% /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32 /D_WINDOWS /Iwin32port /I. /Fo"%OUT%\\" /Fe"%OUT%\XCE_Tools2.exe" %SOURCES% "%OUT%\Trainer_Tools2.res" /link /SUBSYSTEM:WINDOWS /LARGEADDRESSAWARE user32.lib gdi32.lib gdiplus.lib comctl32.lib comdlg32.lib
if errorlevel 1 exit /b 1
echo Built %OUT%\XCE_Tools2.exe
