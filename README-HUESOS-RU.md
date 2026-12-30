# HUESOS Launcher — visual redesign

This archive contains the HUESOS launcher source with the home screen restyled to match the supplied Minecraft-themed reference.

## What changed
- Reworked the existing Qt home screen layout and styling while keeping the existing launcher actions and instance selection/launch callbacks.
- Added a bundled 1920×1080 Minecraft-style panorama (`background.png`).
- Added a more Minecraft-inspired sidebar brand mark, warm stone/wood/grass palette, profile/search header, play/version controls, CPU/RAM panel, news panel, quick actions, and recent-build cards.
- Replaced the old Windows build script with a more defensive `build.bat` that detects Visual Studio Build Tools (including installed versions with the C++ workload), installs/checks Git, CMake, Ninja and JDK 17, prepares Qt 6.8.1 and vcpkg, compiles Release x64, and deploys Qt runtime files.

## Build on Windows
1. Extract the entire ZIP to a short path such as `C:\HUESOS-Launcher`.
2. Ensure Windows has `winget` (App Installer).
3. Double-click `build.bat`. Allow the Visual Studio Installer to add the **Desktop development with C++** workload if prompted.
4. Wait for the build to finish. The script opens `dist` automatically.
5. The expected executable is `dist\HUESOS.exe`.

The first build downloads dependencies and can take a while. Keep the computer connected to the internet. If the script stops, send the complete console screenshot; do not delete the `build` or `C:\HUESOS-deps` folders before troubleshooting.

## Important
- The generated panorama is copied beside the executable as `dist\background.png`.
- This is a source build package, not a precompiled executable. The build must complete successfully before an EXE exists.
- Microsoft account authentication still depends on the launcher’s existing authentication configuration and valid client ID settings.
