#pragma once

#include "Framebuffer.h"
#include "RetroButton.h"
#include <functional>

namespace UI {

/**
 * @brief Animated Storyboard Intro for the Ramayana Special Event:
 * "Ravan has abducted Mata Sita to Golden Lanka — Race across the realms to rescue her!"
 */
class RamayanaStoryScreen {
public:
    RamayanaStoryScreen();

    void reset();
    void setDimensions(int width, int height);
    void setOnStartQuest(std::function<void()> cb) { m_onStartQuest = cb; }
    void setOnBack(std::function<void()> cb) { m_btnBack.setOnClick(cb); }
    void setButtonSound(std::function<void()> cb) {
        m_btnLaunch.setOnSound(cb);
        m_btnBack.setOnSound(cb);
    }

    void onMouseMove(int px, int py);
    bool onMouseDown(int px, int py);
    void onMouseUp(int px, int py);
    void beginQuestNow();

    void update(float dt);
    void render(Graphics::Framebuffer& fb);

private:
    int m_width = 960;
    int m_height = 540;
    float m_elapsed = 0.0f;
    static constexpr float DURATION = 11.4f;
    bool m_launched = false;

    RetroButton m_btnLaunch;
    RetroButton m_btnBack;
    std::function<void()> m_onStartQuest;
};

} // namespace UI
