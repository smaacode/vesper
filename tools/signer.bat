@echo off
rem Signe l'executable de dist avec votre certificat, verifie la signature, puis refait les empreintes
rem et l'archive a publier.
rem   tools\signer.bat EMPREINTE
rem EMPREINTE : empreinte SHA-1 du certificat, visible dans certmgr.msc.
rem Le certificat reste dans le magasin de Windows ou sur sa cle materielle : ce script ne demande
rem et n'enregistre aucun mot de passe.
setlocal EnableExtensions
cd /d "%~dp0.."

rem Le nom de l'application peut contenir des accents : identite.bat est lu en UTF-8.
set "PAGE="
for /f "tokens=2 delims=:." %%C in ('chcp') do set "PAGE=%%C"
chcp 65001 >nul
call :signer "%~1"
set "RESULT=%ERRORLEVEL%"
if defined PAGE chcp %PAGE% >nul
exit /b %RESULT%


:signer
if "%~1"=="" (
    echo Utilisation : tools\signer.bat EMPREINTE_DU_CERTIFICAT
    exit /b 1
)
if not exist build\identite.bat (
    echo Lancez d'abord build.bat.
    exit /b 1
)
call build\identite.bat
if not exist "dist\%APP_EXE%" (
    echo dist\%APP_EXE% est absent. Lancez d'abord build.bat.
    exit /b 1
)

where cmake >nul 2>nul
if errorlevel 1 call :cmake
where cmake >nul 2>nul
if errorlevel 1 (
    echo CMake est introuvable. Lancez d'abord build.bat.
    exit /b 1
)

set "SIGNTOOL="
for /f "delims=" %%S in ('where signtool 2^>nul') do if not defined SIGNTOOL set "SIGNTOOL=%%S"
set "KITS=%ProgramFiles(x86)%\Windows Kits\10\bin"
for /f "delims=" %%V in ('dir /b /ad /o-n "%KITS%\10.*" 2^>nul') do (
    if not defined SIGNTOOL if exist "%KITS%\%%V\x64\signtool.exe" set "SIGNTOOL=%KITS%\%%V\x64\signtool.exe"
)
if not defined SIGNTOOL (
    echo signtool est introuvable. Il fait partie du SDK Windows : winget install Microsoft.WindowsSDK.10.0.26100
    exit /b 1
)

rem L'horodatage garde la signature valable apres l'expiration du certificat.
"%SIGNTOOL%" sign /sha1 "%~1" /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 /d "%APP_NOM%" "dist\%APP_EXE%"
if errorlevel 1 exit /b 1
"%SIGNTOOL%" verify /pa "dist\%APP_EXE%"
if errorlevel 1 exit /b 1

cmake -DDESTINATION=dist -P tools\sums.cmake
if errorlevel 1 exit /b 1
cmake -DDESTINATION=dist "-DNOM=%APP_ARCHIVE%" -DSORTIE=archive -P tools\archive.cmake
exit /b %ERRORLEVEL%


rem CMake installe par winget avec WinLibs, quand il n'est pas dans le PATH.
:cmake
set "PACKAGES=%LOCALAPPDATA%\Microsoft\WinGet\Packages"
for /f "delims=" %%D in ('dir /b /ad "%PACKAGES%\BrechtSanders.WinLibs.*" 2^>nul') do (
    if exist "%PACKAGES%\%%D\mingw64\bin\cmake.exe" call :chemin "%PACKAGES%\%%D\mingw64\bin"
)
exit /b 0

:chemin
set "PATH=%~1;%PATH%"
exit /b 0
