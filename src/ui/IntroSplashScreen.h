#pragma once

#include "Framebuffer.h"
#include "RetroButton.h"
#include "ProfileManager.h"
#include <functional>

namespace UI {

/**
 * @brief 10-second animated opening sequence featuring parallax hills,
 * a driving Off-Roader with nitro exhaust, zooming title emblem, and skip button.
 */
class IntroSplashScreen {
public:
    IntroSplashScreen();

    void reset();
    void setDimensions(int width, int height);
    void setOnFinished(std::function<void()> cb) { m_onFinished = cb; }
    void setButtonSound(std::function<void()> cb) { m_btnSkip.setOnSound(cb); }

    void onMouseMove(int px, int py);
    bool onMouseDown(int px, int py);
    void onMouseUp(int px, int py);
    void skip();

    void update(float dt);
    void render(Graphics::Framebuffer& fb, const Core::ProfileManager& profile);

private:
    int m_width = 960;
    int m_height = 540;
    float m_elapsed = 0.0f;
    static constexpr float DURATION = 10.0f;
    bool m_completed = false;

    RetroButton m_btnSkip;
    std::function<void()> m_onFinished;
};

} // namespace UI
