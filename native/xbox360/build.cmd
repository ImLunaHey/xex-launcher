@echo off
setlocal
cd /d "%~dp0"

if exist "%ProgramFiles(x86)%\Microsoft Visual Studio 10.0\VC\bin\vcvars32.bat" (
  call "%ProgramFiles(x86)%\Microsoft Visual Studio 10.0\VC\bin\vcvars32.bat" >nul
)

if not defined XEDK set "XEDK=%ProgramFiles(x86)%\Microsoft Xbox 360 SDK"
if exist "%XEDK%\bin\win32\xdkvars.bat" call "%XEDK%\bin\win32\xdkvars.bat" >nul
cd /d "%~dp0"

if not defined VCTargetsPath set "VCTargetsPath=%ProgramFiles(x86)%\MSBuild\Microsoft.Cpp\v4.0\"

set "MSBUILD_EXE="
for %%I in (msbuild.exe) do if not "%%~$PATH:I"=="" set "MSBUILD_EXE=%%~$PATH:I"
if not defined MSBUILD_EXE if exist "%WINDIR%\Microsoft.NET\Framework\v4.0.30319\MSBuild.exe" (
  set "MSBUILD_EXE=%WINDIR%\Microsoft.NET\Framework\v4.0.30319\MSBuild.exe"
)
if not defined MSBUILD_EXE (
  echo ERROR: MSBuild was not found. Install Visual Studio 2010 and the Xbox 360 XDK integration.
  exit /b 2
)

"%MSBUILD_EXE%" xex-dashboard.sln /m /t:Build /p:Configuration=Release_LTCG /p:Platform="Xbox 360"
if errorlevel 1 exit /b %errorlevel%

if not exist "build" mkdir "build"
if exist "Release_LTCG\xex-dashboard.xex" (
  copy /y "Release_LTCG\xex-dashboard.xex" "build\xex-dashboard.xex" >nul
)
if not exist "build\xex-dashboard.xex" (
  echo ERROR: MSBuild succeeded but xex-dashboard.xex was not found.
  exit /b 3
)
if not exist "build\xex-dashboard-runtime.xex" (
  echo ERROR: MSBuild succeeded but xex-dashboard-runtime.xex was not found.
  exit /b 4
)

echo.
echo XDK image built at build\xex-dashboard.xex
echo Resident runtime built at build\xex-dashboard-runtime.xex
echo Copy both XEX files, dashboard.ini, scanpaths.ini, and media beside the launcher. Rename only xex-dashboard.xex to default.xex if your loader expects that name.
exit /b 0
