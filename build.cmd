@echo off
rem Builds account-name.asi (x64) with the newest Visual Studio C++ tools on this PC.
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS (echo No Visual Studio C++ tools found. & exit /b 1)
call "%VS%\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O1 /GS- /MT /W4 /LD src\account-name.c /Fo:out\ /Fe:out\account-name.asi /link /NOLOGO /DLL kernel32.lib user32.lib || exit /b 1
del /q out\account-name.obj out\account-name.lib out\account-name.exp 2>nul
echo built %~dp0out\account-name.asi
