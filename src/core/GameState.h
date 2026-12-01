#pragma once

#include "Framebuffer.h"
#include "InputController.h"

namespace Core {

enum class StateType {
    AUTH_LOGIN,
    INTRO_SPLASH,
    MAIN_MENU,
    STAGE_SELECT,
    GARAGE,
    GAMEPLAY,
    MULTIPLAYER_RACE,
    ONLINE_RACE,
    NETWORK_LOBBY,
    MULTIPLAYER_HUB,
    SETTINGS,
    ACCOUNT_PROFILE,
    ACHIEVEMENTS,
    GRAND_PRIX_CHALLENGE,
    RAMAYANA_STORY,
    PAUSED,
    GAME_OVER,
    LEVEL_COMPLETE
};

class GameEngine;

/**
 * @brief Abstract Base Class for Game States (State Pattern).
 */
class IGameState {
public:
    virtual ~IGameState() = default;

    virtual void enter() = 0;
    virtual void exit() = 0;
    virtual void handleInput(const InputController::State& input) = 0;
    virtual void fixedUpdate(float dt) = 0;
    virtual void render(Graphics::Framebuffer& fb, float alpha) = 0;
};

} // namespace Core
