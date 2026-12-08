@echo off
setlocal
cd /d "%~dp0"

if not exist "build\xex-dashboard.xex" (
  echo ERROR: build\xex-dashboard.xex does not exist. Run build.cmd first.
  exit /b 2
)
if not exist "build\xex-dashboard-runtime.xex" (
  echo ERROR: build\xex-dashboard-runtime.xex does not exist. Run build.cmd first.
  exit /b 2
)

if not exist "tools\xextool.exe" (
  echo ERROR: tools\xextool.exe was not found.
  echo Supply your own lawful copy; this repository does not distribute proprietary or third-party binaries.
  exit /b 3
)

if not exist package mkdir package
"tools\xextool.exe" -m r -r a -o "package\default.xex" "build\xex-dashboard.xex"
if errorlevel 1 exit /b %errorlevel%
"tools\xextool.exe" -m r -r a -o "package\xex-dashboard-runtime.xex" "build\xex-dashboard-runtime.xex"
if errorlevel 1 exit /b %errorlevel%

copy /y dashboard.ini package\dashboard.ini >nul
copy /y scanpaths.ini package\scanpaths.ini >nul
if not exist package\media mkdir package\media
xcopy /e /i /y media package\media >nul
echo XeUnshackle package ready in package\
exit /b 0
