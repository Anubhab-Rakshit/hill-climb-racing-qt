cmake_minimum_required(VERSION 3.16)
project(HillClimbRacingQt LANGUAGES CXX)

set(HILLCLIMB_IOS_TEAM_ID "" CACHE STRING "Apple Developer Team ID for iOS code signing")
if(HILLCLIMB_IOS_TEAM_ID AND NOT CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM)
    set(CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${HILLCLIMB_IOS_TEAM_ID}" CACHE STRING "Apple Developer Team ID used by Xcode" FORCE)
endif()
set(CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "" CACHE STRING "Apple Developer Team ID used by Xcode")
set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic" CACHE STRING "iOS Xcode code signing style")
set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "Apple Development" CACHE STRING "iOS Xcode code signing identity")
set(HILLCLIMB_IOS_BUNDLE_IDENTIFIER "com.hillclimbqt.racing" CACHE STRING "iOS bundle identifier")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable compiler warnings for professional code quality
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Find Qt packages
find_package(Threads REQUIRED)
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets Multimedia Network OpenGL OpenGLWidgets)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_SOURCE_DIR}/src/graphics
    ${CMAKE_CURRENT_SOURCE_DIR}/src/physics
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
    ${CMAKE_CURRENT_SOURCE_DIR}/src/audio
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

set(BOX2D_VERSION 2.2.1)
set(BOX2D_BUILD_STATIC ON CACHE BOOL "" FORCE)
set(BOX2D_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(BOX2D_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/Box2D EXCLUDE_FROM_ALL)

set(SOURCES
    src/main.cpp
    # Core Engine & State
    src/core/GameEngine.cpp
    src/core/GameStateManager.cpp
    src/core/InputController.cpp
    src/core/ProfileManager.cpp
    src/core/AccountManager.cpp
    src/core/AchievementManager.cpp
    src/core/LocalizationManager.cpp
    # Networking
    src/network/GameServer.cpp
    src/network/GameClient.cpp
    # Graphics & Software Rasterizer
    src/graphics/Framebuffer.cpp
    src/graphics/PixelCanvas.cpp
    src/graphics/GpuSceneRenderer.cpp
    src/graphics/OpenGLCanvas.cpp
    src/graphics/RasterFont.cpp
    src/graphics/Sprite.cpp
    src/graphics/ItemRenderer.cpp
    src/graphics/ScanlineRasterizer.cpp
    src/graphics/DayNightCycle.cpp
    src/graphics/EnvironmentRenderer.cpp
    src/graphics/Camera.cpp
    src/graphics/ParticleSystem.cpp
    # Physics Backend & Interfaces for teammates
    src/physics/SurfaceMaterial.cpp
    src/physics/TrackRecipe.cpp
    src/physics/TerrainConfig.cpp
    src/physics/Terrain.cpp
    src/physics/VehicleConfig.cpp
    src/physics/Vehicle.cpp
    src/physics/PhysicsWorld.cpp
    src/physics/Box2DPhysics.cpp
    # UI / UX Layer
    src/ui/RetroButton.cpp
    src/ui/AnalogGauge.cpp
    src/ui/FuelBar.cpp
    src/ui/StuntBanner.cpp
    src/ui/HUD.cpp
    src/ui/MainMenuScreen.cpp
    src/ui/AchievementsScreen.cpp
    src/ui/GarageScreen.cpp
    src/ui/StageSelectScreen.cpp
    src/ui/PauseOverlay.cpp
    src/ui/GameOverScreen.cpp
    src/ui/LevelCompleteScreen.cpp
    src/ui/UIComponents.cpp
    src/ui/AccountScreen.cpp
    src/ui/LobbyScreen.cpp
    src/ui/MultiplayerHubScreen.cpp
    src/ui/SettingsScreen.cpp
    src/ui/IntroSplashScreen.cpp
    src/ui/RamayanaStoryScreen.cpp
    src/ui/ChallengeScreen.cpp
    src/ui/EvaluatorOverlay.cpp
    src/ui/MinimapRadar.cpp
    src/ui/DeveloperOverlay.cpp
    src/ui/UILayoutRegression.cpp
    # Audio
    src/audio/SoundManager.cpp
    # Vehicle & Driver Pixel Sprites
    src/graphics/VehicleSprites.cpp
    assets/vehicles.qrc
    assets/audio.qrc
)

set(HEADERS
    src/core/ThreadPool.h
    src/core/GameEngine.h
    src/core/GameState.h
    src/core/GameStateManager.h
    src/core/InputController.h
    src/core/ProfileManager.h
    src/core/AccountManager.h
    src/core/AchievementManager.h
    src/core/LocalizationManager.h
    src/network/NetworkTypes.h
    src/network/GameServer.h
    src/network/GameClient.h
    src/graphics/Framebuffer.h
    src/graphics/PixelCanvas.h
    src/graphics/GpuSceneRenderer.h
    src/graphics/OpenGLCanvas.h
    src/graphics/RasterFont.h
    src/graphics/Sprite.h
    src/graphics/VehicleSprites.h
    src/graphics/ScanlineRasterizer.h
    src/graphics/DayNightCycle.h
    src/graphics/EnvironmentRenderer.h
    src/graphics/Camera.h
    src/graphics/ParticleSystem.h
    src/physics/PhysicsTypes.h
    src/physics/SurfaceMaterial.h
    src/physics/TrackRecipe.h
    src/physics/TerrainConfig.h
    src/physics/Terrain.h
    src/physics/VehicleConfig.h
    src/physics/Vehicle.h
    src/physics/PhysicsWorld.h
    src/physics/Box2DPhysics.h
    src/ui/UITheme.h
    src/ui/UIComponents.h
    src/ui/RetroButton.h
    src/ui/AnalogGauge.h
    src/ui/FuelBar.h
    src/ui/StuntBanner.h
    src/ui/HUD.h
    src/ui/MainMenuScreen.h
    src/ui/AchievementsScreen.h
    src/ui/GarageScreen.h
    src/ui/StageSelectScreen.h
    src/ui/PauseOverlay.h
    src/ui/GameOverScreen.h
    src/ui/AccountScreen.h
    src/ui/LobbyScreen.h
    src/ui/MultiplayerHubScreen.h
    src/ui/SettingsScreen.h
    src/ui/IntroSplashScreen.h
    src/ui/RamayanaStoryScreen.h
    src/ui/ChallengeScreen.h
    src/ui/EvaluatorOverlay.h
    src/ui/MinimapRadar.h
    src/ui/DeveloperOverlay.h
    src/ui/UILayoutRegression.h
    src/audio/SoundManager.h
)

if(ANDROID OR IOS)
    list(REMOVE_ITEM SOURCES
        src/graphics/GpuSceneRenderer.cpp
        src/graphics/OpenGLCanvas.cpp
    )
    list(REMOVE_ITEM HEADERS
        src/graphics/GpuSceneRenderer.h
        src/graphics/OpenGLCanvas.h
    )
endif()

set(HILLCLIMB_QT_EXECUTABLE_OPTIONS MANUAL_FINALIZATION)
if(IOS)
    list(APPEND HILLCLIMB_QT_EXECUTABLE_OPTIONS MACOSX_BUNDLE)
endif()
qt_add_executable(${PROJECT_NAME}
    ${HILLCLIMB_QT_EXECUTABLE_OPTIONS}
    ${SOURCES}
    ${HEADERS}
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
    Qt6::Multimedia
    Qt6::Network
    Box2D
    Threads::Threads
)

if(ANDROID)
    target_link_options(${PROJECT_NAME} PRIVATE
        "-Wl,-z,max-page-size=16384"
        "-Wl,-z,common-page-size=16384"
    )
    set_target_properties(${PROJECT_NAME} PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        QT_ANDROID_PACKAGE_NAME "com.hillclimbqt.racing"
        QT_ANDROID_APP_NAME "Hill Climb Racing Qt"
        QT_ANDROID_VERSION_CODE 1
        QT_ANDROID_VERSION_NAME "1.0.0"
        QT_ANDROID_MIN_SDK_VERSION 28
        QT_ANDROID_TARGET_SDK_VERSION 36
        QT_ANDROID_COMPILE_SDK_VERSION 36
        QT_ANDROID_ABIS "arm64-v8a;armeabi-v7a"
        QT_ANDROID_LEGACY_PACKAGING FALSE
    )
endif()

if(IOS)
    if(CMAKE_VERSION VERSION_LESS 3.28)
        message(FATAL_ERROR "iOS builds require CMake 3.28 or later for Qt Multimedia FFmpeg embedding.")
    endif()
    if(COMMAND qt_add_ios_ffmpeg_libraries)
        qt_add_ios_ffmpeg_libraries(${PROJECT_NAME})
    elseif(COMMAND qt6_add_ios_ffmpeg_libraries)
        qt6_add_ios_ffmpeg_libraries(${PROJECT_NAME})
    else()
        message(FATAL_ERROR "Qt Multimedia iOS FFmpeg helper not found; reinstall Qt 6.11.1 for iOS with Multimedia.")
    endif()
    target_link_libraries(${PROJECT_NAME} PRIVATE
        "-framework AVFoundation"
        "-framework AudioToolbox"
        "-framework CoreMedia"
        "-framework CoreVideo"
        "-framework VideoToolbox"
    )
    set(IOS_APPICON_CATALOG "${CMAKE_CURRENT_SOURCE_DIR}/ios/Assets.xcassets")
    target_sources(${PROJECT_NAME} PRIVATE ${IOS_APPICON_CATALOG})
    set_source_files_properties(${IOS_APPICON_CATALOG} PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources"
    )
    set_target_properties(${PROJECT_NAME} PROPERTIES
        XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${HILLCLIMB_IOS_BUNDLE_IDENTIFIER}"
        MACOSX_BUNDLE_BUNDLE_NAME "Hill Climb Racing Qt"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0.0"
        MACOSX_BUNDLE_BUNDLE_VERSION "1"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/ios/Info.plist.in"
        XCODE_ATTRIBUTE_CODE_SIGN_STYLE "${CMAKE_XCODE_ATTRIBUTE_CODE_SIGN_STYLE}"
        XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "${CMAKE_XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY}"
    )
    if(CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM)
        set_property(TARGET ${PROJECT_NAME} PROPERTY
            XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM}"
        )
    endif()
endif()

qt_finalize_executable(${PROJECT_NAME})

# add_subdirectory(tests)
