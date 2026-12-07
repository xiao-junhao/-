@echo off
cd /d "%~dp0"
if not exist "release\TheQuietAnnex.exe" (
  echo Please run the build script first.
  pause
  exit /b 1
)
"release\TheQuietAnnex.exe"
if errorlevel 1 (
  echo Program failed. See last-error.log for details.
  pause
)
