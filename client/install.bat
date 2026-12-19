@echo off
setlocal
cd /d "%~dp0"

net session >nul 2>&1
if errorlevel 1 (
  echo [!] Run install.bat as Administrator
  pause
  exit /b 1
)

if not exist "%~dp0gtinject14.dll" (
  echo [!] gtinject14.dll not found in %~dp0
  pause
  exit /b 1
)

set "K=HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Windows"
reg add "%K%" /v AppInit_DLLs /t REG_SZ /d "%~dp0gtinject14.dll" /f >nul
reg add "%K%" /v LoadAppInit_DLLs /t REG_DWORD /d 1 /f >nul
reg add "%K%" /v RequireSignedAppInit_DLLs /t REG_DWORD /d 0 /f >nul
echo [OK] AppInit_DLLs = %~dp0gtinject14.dll
endlocal
