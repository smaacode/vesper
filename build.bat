@echo off
rem Compile l'application, prepare le dossier dist et l'archive a publier. Double-cliquer suffit.
rem   /q      ne pas attendre une touche a la fin
rem   /test   lancer aussi les tests et compiler la fenetre temoin
rem Le nom de l'application et du fichier viennent de config\identite.cmake.
setlocal EnableExtensions
cd /d "%~dp0"

set "QUIET="
set "TEST="
set "BIN="
set "RESULT=1"
:options
if /i "%~1"=="/q" set "QUIET=1"
if /i "%~1"=="/test" set "TEST=1"
shift
if not "%~1"=="" goto :options

call :find
if not defined BIN call :install
if not defined BIN goto :end

where cmake >nul 2>nul
if errorlevel 1 call :cmake
where cmake >nul 2>nul
if errorlevel 1 (
    echo CMake est introuvable. Installez-le depuis https://cmake.org puis relancez ce fichier.
    goto :end
)

set "GENERATOR=MinGW Makefiles"
where ninja >nul 2>nul
if not errorlevel 1 set "GENERATOR=Ninja"

echo Preparation...
call :configure
if errorlevel 1 (
    rem Dossier laisse par un autre compilateur : on repart de zero.
    if exist build rmdir /s /q build
    call :configure
)
if errorlevel 1 goto :failed

call build\identite.bat
if exist "dist\%APP_EXE%" del /q "dist\%APP_EXE%" >nul 2>nul
if exist "dist\%APP_EXE%" (
    echo L'application est ouverte. Fermez-la puis relancez ce fichier.
    goto :end
)

echo Compilation...
cmake --build build --target dist
if errorlevel 1 goto :failed

if defined TEST call :test
if errorlevel 1 goto :failed

echo.
echo Archive...
cmake -DDESTINATION=dist "-DNOM=%APP_ARCHIVE%" -DSORTIE=archive -P tools\archive.cmake
if errorlevel 1 goto :failed

echo.
echo C'est bon : dist\%APP_EXE%
set "RESULT=0"
goto :end

:failed
echo.
echo La compilation n'a pas abouti. Le message ci-dessus en donne la raison.
goto :end


:configure
cmake -S . -B build -G "%GENERATOR%" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++ -DCMAKE_RC_COMPILER=windres
exit /b %ERRORLEVEL%

:test
echo.
echo Tests...
cmake -S tests -B build\tests -G "%GENERATOR%" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++
if errorlevel 1 exit /b 1
cmake --build build\tests
if errorlevel 1 exit /b 1
build\tests\logique.exe
if errorlevel 1 exit /b 1
build\tests\stockage.exe
if errorlevel 1 exit /b 1
build\tests\moteur.exe
exit /b %ERRORLEVEL%


rem Cherche d'abord une installation faite par winget, puis g++ dans le PATH.
:find
set "PACKAGES=%LOCALAPPDATA%\Microsoft\WinGet\Packages"
for /f "delims=" %%D in ('dir /b /ad "%PACKAGES%\BrechtSanders.WinLibs.*" 2^>nul') do (
    if not defined BIN call :use "%PACKAGES%\%%D\mingw64\bin\"
)
if defined BIN exit /b 0
for /f "delims=" %%G in ('where g++ 2^>nul') do if not defined BIN call :use "%%~dpG"
exit /b 0

:use
if not exist "%~1g++.exe" exit /b 0
if not exist "%~1windres.exe" exit /b 0
set "BIN=%~1"
set "PATH=%~1;%PATH%"
exit /b 0

:install
echo Aucun compilateur C++ MinGW-w64 sur ce PC.
where winget >nul 2>nul
if errorlevel 1 (
    echo Installez WinLibs depuis https://winlibs.com puis relancez ce fichier.
    exit /b 0
)
choice /c ON /n /m "Installer WinLibs (gratuit, CMake compris) avec winget ? O = oui, N = non : "
if errorlevel 2 exit /b 0
rem Variante MSVCRT : la bibliotheque C deja utilisee par les versions precedentes.
winget install -e --id BrechtSanders.WinLibs.POSIX.MSVCRT
call :find
if not defined BIN echo Compilateur introuvable. Fermez cette fenetre et relancez ce fichier.
exit /b 0

:cmake
where winget >nul 2>nul
if errorlevel 1 exit /b 0
choice /c ON /n /m "CMake est absent. L'installer avec winget ? O = oui, N = non : "
if errorlevel 2 exit /b 0
winget install -e --id Kitware.CMake
set "PATH=%ProgramFiles%\CMake\bin;%PATH%"
exit /b 0

:end
if not defined QUIET pause
exit /b %RESULT%
