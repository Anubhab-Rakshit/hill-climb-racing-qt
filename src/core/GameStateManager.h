#pragma once

#include "GameState.h"
#include "ProfileManager.h"
#include "PhysicsWorld.h"
#include "Camera.h"
#include "ScanlineRasterizer.h"
#include "ParticleSystem.h"
#include "HUD.h"
#include "MainMenuScreen.h"
#include "GarageScreen.h"
#include "StageSelectScreen.h"
#include "PauseOverlay.h"
#include "GameOverScreen.h"
#include "LevelCompleteScreen.h"
#include "SoundManager.h"
#include "AccountScreen.h"
#include "AchievementManager.h"
#include "AchievementsScreen.h"
#include "LobbyScreen.h"
#include "ChallengeScreen.h"
#include "MultiplayerHubScreen.h"
#include "SettingsScreen.h"
#include "IntroSplashScreen.h"
#include "RamayanaStoryScreen.h"
#include "EvaluatorOverlay.h"
#include "MinimapRadar.h"
#include "DeveloperOverlay.h"
#include "LocalizationManager.h"
#include "GameServer.h"
#include "GameClient.h"

namespace Core {

/**
 * @brief Manages screen transitions, coordinates rendering, network multiplayer, accounts, and challenge circuits.
 */
class GameStateManager {
public:
    GameStateManager();

    void setDimensions(int width, int height);

    void changeState(StateType newState);
    StateType currentState() const { return m_currentState; }
    void startSoloLevel(int soloLevel);
    void startRace(const std::string& biomeId, int level = 0);
    void startMultiplayerHub();
    void startMultiplayerRace();
    void startLocalMultiplayerCup();
    void startLocalMultiplayerRace(const std::string& biomeId);
    void startAiMultiplayer();
    void startAiRound(const std::string& biomeId);
    void startNetworkMultiplayer(bool isHost, const std::string& biomeId);
    void startGrandPrixChallenge();
    void advanceGrandPrixRound();
    void startInteractiveEntryFlow();
    void startRamayanaEvent();
    void startRamayanaRace();
    void startEvaluatorMode();
    void setRacePausedSynced(bool paused, const std::string& byName = "", bool broadcastToNet = true);

    void handleInput(const InputController::State& input);
    void fixedUpdate(float dt);
    void updateAudio(float dt);
    void render(Graphics::Framebuffer& fb, float alpha);
    void renderUiOverlayOnly(Graphics::Framebuffer& fb, float alpha);

    bool isWorldSceneActive() const;
    bool isSplitScreenActive() const;
    bool isAiMultiplayerActive() const;
    bool isRamayanaEvent() const { return m_isRamayanaEvent; }
    float ramayanaPursuerX() const { return m_ramayanaPursuerX; }
    float ramayanaPursuerY() const { return m_ramayanaPursuerY; }
    bool getGhostRenderState(Network::RemotePlayerState& outState) const;
    Graphics::Camera& camera2() { return m_camera2; }
    const Graphics::Camera& camera2() const { return m_camera2; }
    const std::map<int, Network::RemotePlayerState>& networkOpponents() const { return m_networkOpponents; }

    void onKeyTyped(int key, const std::string& text);

    ProfileManager& profile() { return m_profile; }
    Physics::PhysicsWorld& physics() { return m_physics; }
    UI::GarageScreen& garageScreen() { return m_garage; }
    const UI::GarageScreen& garageScreen() const { return m_garage; }
    UI::StageSelectScreen& stageSelectScreen() { return m_stageSelect; }
    const UI::StageSelectScreen& stageSelectScreen() const { return m_stageSelect; }
    Graphics::Camera& camera() { return m_camera; }
    const Graphics::Camera& camera() const { return m_camera; }
    Graphics::ScanlineRasterizer& terrainRasterizer() { return m_terrainRasterizer; }
    Graphics::ParticleSystem& particleSystem() { return m_particleSystem; }
    UI::HUD& hud() { return m_hud; }
    const UI::HUD& hud() const { return m_hud; }
    UI::MinimapRadar& minimapRadar() { return m_minimapRadar; }
    const UI::MinimapRadar& minimapRadar() const { return m_minimapRadar; }
    float gameTime() const { return m_gameTime; }
    int currentLevel() const { return m_currentLevel; }

private:
    StateType m_currentState;
    int m_width;
    int m_height;
    float m_gameTime;
    float m_levelTime = 0.0f;
    float m_transitionTimer;
    float m_smokeTimer;
    float m_smokeTimer2 = 0.0f;
    float m_netTelemetryTimer = 0.0f;
    float m_achievementToastTimer = 0.0f;
    std::string m_achievementToastTitle;
    std::string m_selectedBiome;
    int m_currentLevel = 1;
    bool m_isSoloProgression = false;
    int m_soloLevel = 1;

    // Subsystems
    ProfileManager m_profile;
    AchievementManager m_achievements;
    Physics::PhysicsWorld m_physics;
    Graphics::Camera m_camera;
    Graphics::Camera m_camera2;
    Graphics::ScanlineRasterizer m_terrainRasterizer;
    Graphics::ParticleSystem m_particleSystem;
    Audio::SoundManager m_audio;

    // Multiplayer Split-Screen Viewport Buffers
    Graphics::Framebuffer m_fbP1;
    Graphics::Framebuffer m_fbP2;

    // Networking
    Network::GameServer m_server;
    Network::GameClient m_client;
    bool m_isNetworkHost = false;
    bool m_isNetworkClient = false;
    bool m_isLocalMultiplayerFlow = false;
    bool m_onlineResultShown = false;
    bool m_localOutcomeBroadcast = false;
    float m_localFinishTime = 0.0f;
    std::string m_onlineResultTitle;
    std::string m_onlineResultDetail;
    std::map<int, Network::RemotePlayerState> m_networkOpponents;

    // Grand Prix Circuit
    bool m_isGrandPrix = false;
    int m_gpRound = 1;
    std::vector<UI::GrandPrixRacerScore> m_gpStandings;

    // Evaluator Sandbox
    bool m_isEvaluatorMode = false;

    // Dramatic Crash Slow-Mo Sequence
    float m_crashSequenceTimer = 0.0f;
    bool m_inCrashSequence = false;
    std::string m_crashBannerText;
    std::string m_crashBannerSubtext;

    // In-Run Dynamic Micro-Bounties
    struct InRunBounty {
        std::string title;
        std::string desc;
        float target;
        float current = 0.0f;
        int reward = 250;
        bool completed = false;
    };
    std::vector<InRunBounty> m_bounties;
    size_t m_currentBountyIdx = 0;

    // Personal Best Ghost Racer
    struct GhostFrame {
        float x = 0.0f;
        float y = 0.0f;
        float angle = 0.0f;
        float speedKmh = 0.0f;
        float rearSuspLen = 0.0f;
        float frontSuspLen = 0.0f;
        float rearWheelAngle = 0.0f;
        float frontWheelAngle = 0.0f;
    };
    std::vector<GhostFrame> m_currentRunGhost;
    std::vector<GhostFrame> m_bestRunGhost;
    float m_ghostRecordDist = 0.0f;
    float m_ghostSampleTimer = 0.0f;
    std::string m_ghostBiome;

    // UI Screens
    UI::MainMenuScreen m_mainMenu;
    UI::GarageScreen m_garage;
    UI::StageSelectScreen m_stageSelect;
    UI::HUD m_hud;
    UI::PauseOverlay m_pauseOverlay;
    UI::RetroButton m_btnOnlineRematch;
    UI::RetroButton m_btnOnlineLobby;
    UI::GameOverScreen m_gameOverScreen;
    UI::LevelCompleteScreen m_levelCompleteScreen;
    UI::AccountScreen m_accountScreen;
    UI::AchievementsScreen m_achievementsScreen;
    UI::LobbyScreen m_lobbyScreen;
    UI::ChallengeScreen m_challengeScreen;
    UI::MultiplayerHubScreen m_multiplayerHub;
    UI::SettingsScreen m_settingsScreen;
    UI::IntroSplashScreen m_introSplash;
    UI::RamayanaStoryScreen m_ramayanaStory;
    UI::EvaluatorOverlay m_evaluatorOverlay;
    UI::MinimapRadar m_minimapRadar;
    UI::DeveloperOverlay m_devOverlay;
    bool m_showDevOverlay = false;
    bool m_isAiMultiplayer = false;
    bool m_isRamayanaEvent = false;
    float m_ramayanaPursuerX = -14.0f;
    float m_ramayanaPursuerY = 4.5f;
    int m_ramayanaStage = 0;
    bool m_introPending = false;
    bool m_applyingRemotePause = false;
    float m_readyBannerTimer = 0.0f;

    void setupUiCallbacks();
    void advanceLevel();
    void syncAchievementProfileStats();
    void pushAchievementToast(const AchievementDefinition& def);
    void setupNetworkCallbacks();
    void renderMultiplayer(Graphics::Framebuffer& fb, float alpha);
    void renderNetworkRace(Graphics::Framebuffer& fb, float alpha);
    void renderLocalMultiplayerRace(Graphics::Framebuffer& fb, float alpha);
    void renderOnlineResultOverlay(Graphics::Framebuffer& fb);
    void renderCompactHud(Graphics::Framebuffer& fb, const Physics::Vehicle& veh, float dist,
                          const std::string& pLabel, uint32_t tagCol, const std::string& ctrlHint);
    void renderOverheadTag(Graphics::Framebuffer& fb, const Graphics::Camera& cam, const Physics::Vec2& worldPos,
                           const std::string& name, uint32_t color, float distDiff);
    void checkNetworkRaceFinish();
    void broadcastLocalRaceOutcome(bool crashed, float distance, float time);
    void driveAiRacer(Physics::Vehicle& aiVeh, const Physics::Terrain& terrain, float playerX);
    void recordMultiplayerRoundStandings();
    void triggerReadyIntro();
    void renderReadyBannerOverlay(Graphics::Framebuffer& fb);

    void initRunBounties();
    void updateRunBounties(float dt);
    void renderSpeedStreaks(Graphics::Framebuffer& fb, float intensity);
    void renderCrashSequenceOverlay(Graphics::Framebuffer& fb);
    void renderGhostVehicle(Graphics::Framebuffer& fb, const Graphics::Camera& cam);
};

} // namespace Core
