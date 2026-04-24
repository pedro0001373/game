@echo off
setlocal

if not exist build mkdir build
set "OUT_EXE=build\SamuraiSiege.exe"
set "SRC_MSVC=..\src\GameData.cpp ..\src\GameAppCore.cpp ..\src\GameAppGameplay.cpp ..\src\GameAppRender.cpp ..\src\AutoplayAgent.cpp ..\src\main.cpp"
set "SRC_GCC=src\GameData.cpp src\GameAppCore.cpp src\GameAppGameplay.cpp src\GameAppRender.cpp src\AutoplayAgent.cpp src\main.cpp"
set "WINLIBS_GPP=%LOCALAPPDATA%\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin\g++.exe"

where cl >nul 2>nul
if not errorlevel 1 goto build_msvc

where g++ >nul 2>nul
if not errorlevel 1 goto build_gcc_path

if exist "%WINLIBS_GPP%" goto build_gcc_direct

echo Nenhum compilador C++ compativel foi encontrado.
echo.
echo Opcoes:
echo 1. Instale Visual Studio Build Tools e rode este script em um Developer Command Prompt.
echo 2. Instale WinLibs via winget:
echo    winget install --id BrechtSanders.WinLibs.POSIX.UCRT --accept-package-agreements --accept-source-agreements
exit /b 1

:build_msvc
pushd build
cl /nologo /std:c++17 /EHsc /O2 %SRC_MSVC% /link user32.lib gdi32.lib /OUT:SamuraiSiege.exe
set "BUILD_RESULT=%ERRORLEVEL%"
popd
if not "%BUILD_RESULT%"=="0" exit /b %BUILD_RESULT%
goto success

:build_gcc_path
g++ -std=c++17 -O2 -static -static-libgcc -static-libstdc++ -mwindows %SRC_GCC% -o %OUT_EXE% -lgdi32 -luser32
if errorlevel 1 exit /b 1
goto success

:build_gcc_direct
"%WINLIBS_GPP%" -std=c++17 -O2 -static -static-libgcc -static-libstdc++ -mwindows %SRC_GCC% -o %OUT_EXE% -lgdi32 -luser32
if errorlevel 1 exit /b 1

:success
echo.
echo Build concluido. Execute %OUT_EXE%
