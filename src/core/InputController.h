#pragma once

#include <QKeyEvent>
#include <QMouseEvent>
#include <QTouchEvent>
#include <map>

namespace Core {

/**
 * @brief Low-latency non-blocking Input Controller.
 * Eliminates OS key-repeat delays and combines keyboard + touch/mouse pedal states.
 * Supports dual-player split keyboard controls: P1 (WASD) vs P2 (Arrow Keys).
 */
class InputController {
public:
    struct PlayerControls {
        bool gas = false;
        bool brake = false;
        bool reverse = false;
        bool tiltLeft = false;
        bool tiltRight = false;
        bool boost = false;
    };

    struct State {
        // Player 1 controls (W = gas, S = brake/rev, A = tilt left, D = tilt right, Shift = boost)
        PlayerControls p1;

        // Player 2 controls (Up = gas, Down = brake/rev, Left = tilt left, Right = tilt right, Ctrl/0 = boost)
        PlayerControls p2;

        // Single Player combined convenience flags
        bool gas = false;
        bool brake = false;
        bool reverse = false;
        bool boost = false;

        bool pause = false;
        bool restart = false;
        bool enter = false;
        bool multiplayer = false;
        bool onlineMultiplayer = false;
        int mouseX = 0;
        int mouseY = 0;
        bool mouseDown = false;
        bool mouseJustPressed = false;
        bool mouseJustReleased = false;
        bool mouseMoved = false;
    };

    InputController();

    void onKeyPress(QKeyEvent* event);
    void onKeyRelease(QKeyEvent* event);
    void onMouseMove(QMouseEvent* event, int virtualW, int virtualH, int widgetW, int widgetH);
    void onMousePress(QMouseEvent* event, int virtualW, int virtualH, int widgetW, int widgetH);
    void onMouseRelease(QMouseEvent* event, int virtualW, int virtualH, int widgetW, int widgetH);
    void onTouchEvent(QTouchEvent* event, int virtualW, int virtualH, int widgetW, int widgetH);

    const State& state() const { return m_state; }
    State& state() { return m_state; }

    void setOnKeyTyped(std::function<void(int key, const std::string& text)> cb) { m_keyTypedCallback = cb; }

    void resetTransientActions();

private:
    State m_state;
    std::function<void(int, const std::string&)> m_keyTypedCallback;
    PlayerControls m_keyP1;
    PlayerControls m_keyP2;
    PlayerControls m_touchControls;
    std::map<int, QPointF> m_touchPoints;
    std::map<int, QPointF> m_touchStartPoints;

    void updateCombinedInputs();
    void updateTouchControls();
};

} // namespace Core
