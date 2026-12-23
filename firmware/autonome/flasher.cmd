@echo off
rem Compile le firmware autonome et le televerse sur la carte branchee en USB.
rem Double-clic, ou depuis un terminal :   flasher          (port detecte tout seul)
rem                                        flasher COM11    (port impose)
setlocal
cd /d "%~dp0"

set "PIO=%USERPROFILE%\.platformio\penv\Scripts\pio.exe"
if not exist "%PIO%" (
  where pio >nul 2>nul && (set "PIO=pio") || (
    echo PlatformIO est introuvable. Installez-le : https://platformio.org/install/cli
    goto :fin
  )
)

if "%~1"=="" (
  "%PIO%" run -t upload
) else (
  "%PIO%" run -t upload --upload-port %~1
)

if errorlevel 1 (
  echo.
  echo ECHEC. Si la carte n'est pas trouvee : debranchez-la, maintenez BOOT, rebranchez, relachez,
  echo puis relancez. Pour imposer un port :  flasher COM11
) else (
  echo.
  echo Firmware installe. Si vous aviez maintenu BOOT, appuyez sur RESET.
)

:fin
echo.
pause
