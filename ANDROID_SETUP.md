# Building Hill Climb Racing Qt for Android

The codebase is now Android-ready:
- `OpenGLCanvas` & `GpuSceneRenderer` automatically switch to **OpenGL ES 3.0** (`#version 300 es`) on Android and use multi-touch input (`Qt::WA_AcceptTouchEvents`) for on-screen Gas, Brake, and Boost pedals.
- `android/AndroidManifest.xml` & `android/build.gradle` configure landscape fullscreen mode.
- `hill-climbing-qt.pro` includes `android { ... }` packaging rules.

## Step-by-Step Setup in Qt Creator (Windows)

1. **Install the Qt 6.11.1 Android Kit**
   - Open **Qt Maintenance Tool** (`E:\qt\MaintenanceTool.exe`).
   - Choose **Add or remove components**.
   - Expand **Qt -> Qt 6.11.1** and check **Android** (ARM64-v8a).
   - Finish the installation.

2. **Configure Android SDK, NDK, and JDK in Qt Creator**
   - Open **Qt Creator** → **Edit → Preferences → Devices → Android**.
   - Click **Set Up SDK** (Qt Creator will automatically download Android SDK, NDK, Java JDK 17, and Gradle for you).
   - Wait until all green checkmarks appear.

3. **Connect Your Android Phone (or Emulator)**
   - On your Android phone: enable **Developer Options** → **USB Debugging**.
   - Plug the phone into your PC via USB and accept the "Allow USB debugging" prompt.

4. **Build & Run on Android**
   - Open `hill-climbing-qt.pro` in **Qt Creator**.
   - In the bottom-left **Kit Selector**, select **Android Qt 6.11.1 Clang arm64-v8a**.
   - Click **Run** (green play button) — Qt Creator will compile the `.apk`, install it on your phone, and launch the game!
   - To export a shareable `.apk`, click **Projects → Build Android APK → Build**.
