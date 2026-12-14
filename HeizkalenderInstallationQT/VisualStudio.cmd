@echo off
setlocal
cd /d "%~dp0"
set "staticBuild="
set "configureOnly="
set "config="
set "target=HeizkalenderInstallationQT"
set "cleanFirst="
for %%a in (%*) do (
    if /i "%%~a"=="Debug" set "config=Debug"
    if /i "%%~a"=="Release" set "config=Release"
    if /i "%%~a"=="ReleaseStatic" set "config=ReleaseStatic"
    if /i "%%~a"=="DebugStatic" set "config=DebugStatic"
    if /i "%%~a"=="--clean" set "target=clean"
    if /i "%%~a"=="--rebuild" set "cleanFirst=--clean-first"
    if /i "%%~a"=="--static" set "staticBuild=1"
    if /i "%%~a"=="--configure-only" set "configureOnly=1"
)
set "cmake=cmake.exe"
for %%i in (Community Professional Enterprise BuildTools) do (
    if exist "%ProgramFiles%\Microsoft Visual Studio\18\%%i\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" (
        set "cmake=%ProgramFiles%\Microsoft Visual Studio\18\%%i\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
        if not defined VCPKG_ROOT set "VCPKG_ROOT=%ProgramFiles%\Microsoft Visual Studio\18\%%i\VC\vcpkg"
    )
)
if /i "%~1"=="--setup" (
    "%cmake%" "-Daction=%~2" "-Dfolder=%~3" -P SetupQt.cmake
    exit /b
)
if "%config%"=="ReleaseStatic" goto staticProject
if "%config%"=="DebugStatic" goto staticProject
if defined staticBuild goto static
set "buildDir=out\windows-qt"
if "%target%"=="clean" goto clean
if not defined QTDIR set "QTDIR=%USERPROFILE%\AppData\Local\Temp\HeizkalenderQtSdk"
if not exist "%QTDIR%\lib\cmake\Qt6\Qt6Config.cmake" (
    echo Bitte QTDIR auf das Qt-Verzeichnis fuer MSVC x64 setzen.
    goto failed
)
"%cmake%" -S . -B "%buildDir%" -G "Visual Studio 18 2026" -A x64 "-DCMAKE_PREFIX_PATH=%QTDIR%"
if errorlevel 1 goto failed
goto open

:staticProject
set "config=%config:Static=%"
set "buildDir=out\vs-static\static-tools-build"
if "%target%"=="clean" goto clean
if not exist "%LOCALAPPDATA%\Heizkalender\QtStaticTools\heizkalender-manifest.sha256" (
    echo Qt nicht eingerichtet. Bitte zuerst SetupQt.cmd im Qt-Projektordner ausfuehren.
    exit /b 1
)
if exist "%buildDir%\HeizkalenderInstallationQT.vcxproj" if exist "%buildDir%\CMakeCache.txt" goto build
"%cmake%" --preset vs-static
if errorlevel 1 goto failed
goto build

:clean
if not exist "%buildDir%\CMakeCache.txt" exit /b 0
goto build

:build
"%cmake%" --build "%buildDir%" --config %config% --target %target% %cleanFirst%
exit /b %errorlevel%

:static
set "buildDir=out\vs-static"
if not exist "%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" (
    echo Bitte vcpkg installieren und VCPKG_ROOT setzen.
    goto failed
)
"%cmake%" -S static -B "%buildDir%" -G "Visual Studio 18 2026" -A x64 "-DVCPKG_ROOT=%VCPKG_ROOT%"
if errorlevel 1 goto failed

:open
if defined config goto build
if defined configureOnly exit /b 0
for %%f in ("%buildDir%\HeizkalenderInstallationQT.slnx" "%buildDir%\HeizkalenderInstallationQT.sln") do (
    if exist "%%~f" (
        start "" "%%~f"
        exit /b 0
    )
)
:failed
if defined config exit /b 1
if not defined configureOnly pause
exit /b 1
