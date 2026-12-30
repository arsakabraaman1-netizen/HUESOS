@echo off
setlocal EnableExtensions EnableDelayedExpansion
title HUESOS Launcher - Windows x64 Build
cd /d "%~dp0"

set "DEPS=C:\HUESOS-deps"
set "QT=%DEPS%\Qt\6.8.1\msvc2022_64"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSDIR="
set "JAVA_HOME="

echo.
echo  ==========================================================
echo              HUESOS LAUNCHER - BUILD WINDOWS x64
echo  ==========================================================
echo.

if not exist "%DEPS%" mkdir "%DEPS%"

echo [1/7] Checking Windows build tools...
where winget >nul 2>nul
if errorlevel 1 (
  echo ERROR: winget is not available. Install App Installer from Microsoft Store.
  goto fail
)

where git >nul 2>nul
if errorlevel 1 (
  echo Installing Git...
  winget install -e --id Git.Git --accept-source-agreements --accept-package-agreements
)
if exist "%ProgramFiles%\Git\cmd\git.exe" set "PATH=%ProgramFiles%\Git\cmd;%PATH%"
if exist "%ProgramFiles(x86)%\Git\cmd\git.exe" set "PATH=%ProgramFiles(x86)%\Git\cmd;%PATH%"
where git >nul 2>nul || (echo ERROR: Git was not found after installation.&goto fail)

where cmake >nul 2>nul
if errorlevel 1 (
  echo Installing CMake...
  winget install -e --id Kitware.CMake --accept-source-agreements --accept-package-agreements
)
if exist "%ProgramFiles%\CMake\bin\cmake.exe" set "PATH=%ProgramFiles%\CMake\bin;%PATH%"
where cmake >nul 2>nul || (echo ERROR: CMake was not found. Reopen this script after installation.&goto fail)

where ninja >nul 2>nul
if errorlevel 1 (
  echo Installing Ninja...
  winget install -e --id Ninja-build.Ninja --accept-source-agreements --accept-package-agreements
)
if exist "%LOCALAPPDATA%\Microsoft\WinGet\Links\ninja.exe" set "PATH=%LOCALAPPDATA%\Microsoft\WinGet\Links;%PATH%"
where ninja >nul 2>nul || (echo ERROR: Ninja was not found. Reopen this script after installation.&goto fail)

call :findjdk
if not defined JAVA_HOME (
  echo Installing Eclipse Temurin JDK 17...
  winget install -e --id EclipseAdoptium.Temurin.17.JDK --accept-source-agreements --accept-package-agreements
  call :findjdk
)
if not defined JAVA_HOME (
  echo ERROR: JDK 17 was not found. Install Temurin JDK 17 and run again.
  goto fail
)
set "PATH=%JAVA_HOME%\bin;%PATH%"

echo [2/7] Locating Visual Studio C++ Build Tools...
call :findvs
if not defined VSDIR (
  echo Existing Build Tools installation found, but the C++ workload is missing.
  set "VSBASE="
  if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VSBASE=%%I"
  )
  if defined VSBASE if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vs_installer.exe" (
    echo Adding the Desktop development with C++ workload...
    "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vs_installer.exe" modify --installPath "!VSBASE!" --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --quiet --wait --norestart
  )
  call :findvs
)
if not defined VSDIR (
  echo Installing Visual Studio Build Tools 2022 with C++ workload...
  winget install -e --id Microsoft.VisualStudio.2022.BuildTools --accept-source-agreements --accept-package-agreements --override "--wait --quiet --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
  call :findvs
)
if not defined VSDIR (
  echo ERROR: MSVC C++ x64 tools were not detected.
  echo Open Visual Studio Installer, Modify Build Tools, select:
  echo   Desktop development with C++
  echo   MSVC x64/x86 build tools
  echo   Windows 10/11 SDK
  goto fail
)
if not exist "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" (
  echo ERROR: vcvars64.bat is missing in:
  echo %VSDIR%
  goto fail
)
echo Found Build Tools: "%VSDIR%"
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 goto fail
where cl >nul 2>nul || (echo ERROR: MSVC compiler cl.exe is not available.&goto fail)

echo [3/7] Checking Qt 6.8.1...
if not exist "%QT%\bin\qmake.exe" (
  if not exist "%DEPS%\aqt.exe" (
    echo Downloading Qt installer helper...
    curl.exe -fL --retry 3 -o "%DEPS%\aqt.exe" https://github.com/miurahr/aqtinstall/releases/latest/download/aqt_x64.exe
    if errorlevel 1 goto fail
  )
  "%DEPS%\aqt.exe" install-qt windows desktop 6.8.1 win64_msvc2022_64 -m qt5compat qtimageformats qtnetworkauth -O "%DEPS%\Qt"
  if errorlevel 1 goto fail
)
if not exist "%QT%\bin\qmake.exe" (echo ERROR: Qt installation did not complete.&goto fail)

echo [4/7] Preparing vcpkg...
if not exist "%DEPS%\vcpkg\.git" (
  git clone https://github.com/microsoft/vcpkg "%DEPS%\vcpkg"
  if errorlevel 1 goto fail
)
if not exist "%DEPS%\vcpkg\vcpkg.exe" (
  call "%DEPS%\vcpkg\bootstrap-vcpkg.bat" -disableMetrics
  if errorlevel 1 goto fail
)
set "VCPKG_ROOT=%DEPS%\vcpkg"

echo [5/7] Configuring HUESOS...
if not exist build mkdir build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" "-DCMAKE_PREFIX_PATH=%QT%" -DCMAKE_INSTALL_PREFIX=dist -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL -DLauncher_FORCE_BUNDLED_LIBS=ON -DLauncher_ENABLE_JAVA_DOWNLOADER=ON
if errorlevel 1 goto fail

echo [6/7] Compiling...
cmake --build build --parallel
if errorlevel 1 goto fail

echo [7/7] Installing application files...
if exist dist rmdir /s /q dist
cmake --install build
if errorlevel 1 goto fail

if exist background.png copy /y background.png dist\background.png >nul
if exist logo.png copy /y logo.png dist\logo.png >nul

if exist "dist\Launcher.exe" if not exist "dist\HUESOS.exe" copy /y "dist\Launcher.exe" "dist\HUESOS.exe" >nul
if not exist "dist\HUESOS.exe" (
  echo.
  echo WARNING: Build succeeded, but HUESOS.exe was not found at the expected path.
  echo EXE files found in dist:
  dir /s /b dist\*.exe
  goto fail
)

if exist "%QT%\\bin\\windeployqt.exe" (
  echo Deploying Qt runtime libraries...
  "%QT%\\bin\\windeployqt.exe" --release --compiler-runtime --no-translations "dist\\HUESOS.exe"
  if errorlevel 1 goto fail
)

echo.
echo  ==========================================================
echo                  BUILD COMPLETED SUCCESSFULLY
echo  ==========================================================
echo.
echo  Your launcher: "%~dp0dist\HUESOS.exe"
echo.
explorer "%~dp0dist"
pause
exit /b 0

:findjdk
set "JAVA_HOME="
for /d %%D in ("%ProgramFiles%\Eclipse Adoptium\jdk-17*") do if exist "%%~D\bin\javac.exe" set "JAVA_HOME=%%~D"
for /d %%D in ("%ProgramFiles%\Eclipse Adoptium\jdk-17.*") do if exist "%%~D\bin\javac.exe" set "JAVA_HOME=%%~D"
if not defined JAVA_HOME for /d %%D in ("%ProgramFiles%\Microsoft\jdk-17*") do if exist "%%~D\bin\javac.exe" set "JAVA_HOME=%%~D"
exit /b 0

:findvs
set "VSDIR="
if exist "%VSWHERE%" (
  for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%I"
)
if defined VSDIR if exist "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" exit /b 0
set "VSDIR="
for %%V in ("%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools" "%ProgramFiles%\Microsoft Visual Studio\18\BuildTools" "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools") do (
  if exist "%%~V\VC\Auxiliary\Build\vcvars64.bat" set "VSDIR=%%~V"
)
exit /b 0

:fail
echo.
echo  BUILD FAILED. Screenshot this window and send it here.
echo  Do not close the window until you have taken the screenshot.
echo.
pause
exit /b 1
