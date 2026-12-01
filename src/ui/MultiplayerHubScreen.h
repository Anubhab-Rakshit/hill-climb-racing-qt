#pragma once

#include "Framebuffer.h"
#include "RetroButton.h"
#include <functional>

namespace UI {

/**
 * @brief Multiplayer Hub Screen offering Online Multiplayer, Multiplayer with AI,
 * and Local 2P Split-Screen Championship (each running 5 rotating terrain rounds).
 */
class MultiplayerHubScreen {
public:
    MultiplayerHubScreen();

    void setDimensions(int width, int height);

    void setOnBack(std::function<void()> cb) { m_btnBack.setOnClick(cb); }
    void setOnOnline(std::function<void()> cb) { m_btnOnline.setOnClick(cb); }
    void setOnVsAi(std::function<void()> cb) { m_btnVsAi.setOnClick(cb); }
    void setOnLocal2P(std::function<void()> cb) { m_btnLocal2P.setOnClick(cb); }

    void setButtonSound(std::function<void()> cb) {
        m_btnBack.setOnSound(cb);
        m_btnOnline.setOnSound(cb);
        m_btnVsAi.setOnSound(cb);
        m_btnLocal2P.setOnSound(cb);
    }

    void onMouseMove(int px, int py);
    bool onMouseDown(int px, int py);
    void onMouseUp(int px, int py);

    void update(float dt);
    void render(Graphics::Framebuffer& fb);

private:
    int m_width = 960;
    int m_height = 540;
    float m_animTime = 0.0f;

    RetroButton m_btnBack;
    RetroButton m_btnOnline;
    RetroButton m_btnVsAi;
    RetroButton m_btnLocal2P;
};

} // namespace UI
