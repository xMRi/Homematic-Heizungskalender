@echo off
setlocal EnableExtensions DisableDelayedExpansion

for %%I in ("%~dp0.") do set "ROOT=%%~fI"
set "SCRIPTS=%ROOT%\Skripte\"
set "ADDON=%ROOT%\Addon"
set "ADDON_BUILD=%ADDON%\build"
set "SOLUTION_DIR=%ROOT%\HeizkalenderInstallation"
set "SOLUTION=%SOLUTION_DIR%\HeizkalenderInstallation.slnx"
set "QT_DIR=%ROOT%\HeizkalenderInstallationQT"
set "QT_SOLUTION=%QT_DIR%\HeizkalenderInstallationQT.slnx"
set "QT_EXE=%QT_DIR%\out\vs-static\Release\HeizkalenderInstallationQT.exe"
set "QT_MSBUILD=C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe"
if /I "%~1"=="--qt-only" goto :build_qt
set "BASH=C:\Program Files\Git\bin\bash.exe"
set "VCVARS=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat"
set "DEVENV=C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\devenv.com"
for %%I in ("%ROOT%\..") do set "GITHUB_ROOT=%%~fI"
rem WMIC supplies a locale-independent date on Windows versions that include it.
for /f "tokens=2 delims==" %%I in ('wmic os get LocalDateTime /value 2^>nul') do if not defined BUILD_DATE set "BUILD_DATE=%%I"
if defined BUILD_DATE set "BUILD_DATE=%BUILD_DATE:~0,4%-%BUILD_DATE:~4,2%-%BUILD_DATE:~6,2%"
rem Fallback for German regional settings when WMIC is unavailable.
if not defined BUILD_DATE set "BUILD_DATE=%DATE:~6,4%-%DATE:~3,2%-%DATE:~0,2%"
if not defined BUILD_DATE goto :fail_date
set "ZIP=%GITHUB_ROOT%\Heizkalender-MRi-%BUILD_DATE%.zip"

if /I "%~1"=="--package-only" goto :package
if not exist "%BASH%" goto :missing_bash
if not exist "%VCVARS%" goto :missing_vcvars
if not exist "%DEVENV%" goto :missing_devenv
if not exist "%SOLUTION%" goto :missing_solution
if not exist "%ADDON%\build.sh" goto :missing_build_script

echo Running Addon build with Git Bash...
pushd "%ROOT%" || goto :fail_pushd
"%BASH%" "%ADDON%\build.sh"
set "RC=%ERRORLEVEL%"
popd
if not "%RC%"=="0" goto :fail_addon

set "ARCHIVE_COUNT=0"
set "ARCHIVE="
for /f "delims=" %%F in ('dir /b /a-d "%ADDON_BUILD%\*.tar.gz" 2^>nul') do (
    set /a ARCHIVE_COUNT+=1
    set "ARCHIVE=%ADDON_BUILD%\%%F"
)
if "%ARCHIVE_COUNT%"=="0" goto :missing_archive
if not "%ARCHIVE_COUNT%"=="1" goto :ambiguous_archive
move /Y "%ARCHIVE%" "%SCRIPTS%" >nul
if errorlevel 1 goto :fail_move

echo Building Debug x64 with Visual Studio...
call "%VCVARS%" amd64 >nul
if errorlevel 1 goto :fail_vcvars
call "%DEVENV%" "%SOLUTION%" /Build "Debug|x64"
if errorlevel 1 goto :fail_debug

echo Building Release x64 with Visual Studio...
call "%VCVARS%" amd64 >nul
if errorlevel 1 goto :fail_vcvars
call "%DEVENV%" "%SOLUTION%" /Build "Release|x64"
if errorlevel 1 goto :fail_release

set "EXE=%SOLUTION_DIR%\Bin\x64\Release\HeizkalenderInstallation.exe"
if not exist "%EXE%" goto :missing_exe
copy /Y "%EXE%" "%SCRIPTS%" >nul
if errorlevel 1 goto :fail_copy

rem Branches without the Qt project still support the original MFC build.
if not exist "%QT_DIR%\CMakeLists.txt" goto :package
call :build_qt
if errorlevel 1 goto :fail

:package
set "SEVENZIP="
set "SEVENZIP_DIR="
rem First check the Windows App Paths registration for a direct executable path.
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\App Paths\7z.exe" /ve 2^>nul ^| findstr /i "REG_SZ REG_EXPAND_SZ"') do if not defined SEVENZIP set "SEVENZIP=%%B"
for /f "tokens=2,*" %%A in ('reg query "HKCU\SOFTWARE\Microsoft\Windows\CurrentVersion\App Paths\7z.exe" /ve 2^>nul ^| findstr /i "REG_SZ REG_EXPAND_SZ"') do if not defined SEVENZIP set "SEVENZIP=%%B"
rem Then check the 7-Zip application registration, including 32-bit registry view.
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\7-Zip" /v Path 2^>nul ^| findstr /i "REG_SZ REG_EXPAND_SZ"') do if not defined SEVENZIP_DIR set "SEVENZIP_DIR=%%B"
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\WOW6432Node\7-Zip" /v Path 2^>nul ^| findstr /i "REG_SZ REG_EXPAND_SZ"') do if not defined SEVENZIP_DIR set "SEVENZIP_DIR=%%B"
for /f "tokens=2,*" %%A in ('reg query "HKCU\SOFTWARE\7-Zip" /v Path 2^>nul ^| findstr /i "REG_SZ REG_EXPAND_SZ"') do if not defined SEVENZIP_DIR set "SEVENZIP_DIR=%%B"
if not defined SEVENZIP if defined SEVENZIP_DIR set "SEVENZIP=%SEVENZIP_DIR%\7z.exe"
if not defined SEVENZIP goto :missing_7z
if not exist "%SEVENZIP%" goto :missing_7z

set "LIST=%TEMP%\Heizkalender-files-%RANDOM%-%RANDOM%.txt"
pushd "%SCRIPTS%" || goto :fail_pushd
rem Keep filenames with umlauts independent of the console code page.
cmd.exe /d /u /c dir /b /a:-d-h-s >"%LIST%"
set "RC=%ERRORLEVEL%"
popd
if not "%RC%"=="0" goto :empty_scripts
set "QT_EXCLUDE="
if /I not "%~1"=="--package-only" if not exist "%QT_DIR%\CMakeLists.txt" set "QT_EXCLUDE=-x!HeizkalenderInstallationQT.exe"
if not exist "%LIST%" goto :empty_scripts
for %%A in ("%LIST%") do if %%~zA EQU 0 goto :empty_scripts

if exist "%ZIP%" del /Q "%ZIP%"
if exist "%ZIP%" goto :fail_remove_zip
pushd "%SCRIPTS%" || goto :fail_pushd
"%SEVENZIP%" a -tzip -mx=9 -mcu=on -r- -scsUTF-16LE %QT_EXCLUDE% "%ZIP%" @"%LIST%"
set "RC=%ERRORLEVEL%"
popd
del /Q "%LIST%" >nul 2>&1
if not "%RC%"=="0" goto :fail_zip

echo.
echo ZIP created successfully.
echo ZIP: "%ZIP%"
exit /b 0

:build_qt
if not exist "%QT_SOLUTION%" (
    echo ERROR: Qt solution not found: "%QT_SOLUTION%"
    exit /b 1
)
if not exist "%QT_MSBUILD%" (
    echo ERROR: MSBuild not found: "%QT_MSBUILD%"
    exit /b 1
)
echo Building Qt ReleaseStatic x64...
"%QT_MSBUILD%" "%QT_SOLUTION%" /t:Build /p:Configuration=ReleaseStatic /p:Platform=x64 /v:minimal /nologo
if errorlevel 1 (
    echo ERROR: Qt ReleaseStatic build failed. Check "%QT_DIR%\SetupQt.cmd".
    exit /b 1
)
if not exist "%QT_EXE%" (
    echo ERROR: Qt executable not found: "%QT_EXE%"
    exit /b 1
)
copy /Y "%QT_EXE%" "%SCRIPTS%HeizkalenderInstallationQT.exe" >nul
if errorlevel 1 (
    echo ERROR: Could not copy the Qt release executable.
    exit /b 1
)
echo Qt installer copied to "%SCRIPTS%HeizkalenderInstallationQT.exe"
exit /b 0
:missing_bash
echo ERROR: Git Bash not found: "%BASH%"
goto :fail
:missing_vcvars
echo ERROR: vcvarsall.bat not found: "%VCVARS%"
goto :fail
:missing_devenv
echo ERROR: devenv.com not found: "%DEVENV%"
goto :fail
:missing_solution
echo ERROR: Solution not found: "%SOLUTION%"
goto :fail
:missing_build_script
echo ERROR: Addon build script not found: "%ADDON%\build.sh"
goto :fail
:fail_date
echo ERROR: Could not determine today's date.
goto :fail
:fail_pushd
echo ERROR: Could not access a required directory.
goto :fail
:fail_addon
echo ERROR: Addon build failed with exit code %RC%.
goto :fail
:missing_archive
echo ERROR: No .tar.gz file found in "%ADDON_BUILD%".
goto :fail
:ambiguous_archive
echo ERROR: Expected exactly one .tar.gz file in "%ADDON_BUILD%"; found %ARCHIVE_COUNT%. Nothing was moved.
goto :fail
:fail_move
echo ERROR: Could not move the Addon archive.
goto :fail
:fail_vcvars
echo ERROR: vcvarsall.bat failed.
goto :fail
:fail_debug
echo ERROR: Visual Studio Debug x64 build failed.
goto :fail
:fail_release
echo ERROR: Visual Studio Release x64 build failed.
goto :fail
:missing_exe
echo ERROR: Release executable not found: "%EXE%"
goto :fail
:fail_copy
echo ERROR: Could not copy the Release executable.
goto :fail
:missing_7z
echo ERROR: 7-Zip was not found on PATH.
goto :fail
:empty_scripts
echo ERROR: No files found to add to the ZIP.
del /Q "%LIST%" >nul 2>&1
goto :fail
:fail_remove_zip
echo ERROR: Could not replace existing ZIP: "%ZIP%"
goto :fail
:fail_zip
echo ERROR: 7-Zip failed with exit code %RC%.
goto :fail
:fail
echo.
echo Build failed.
exit /b 1
