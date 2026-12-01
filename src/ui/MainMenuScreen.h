#pragma once

#include "Framebuffer.h"
#include "RetroButton.h"
#include "ProfileManager.h"
#include <functional>

namespace UI {

/**
 * @brief Main Menu Title Screen.
 * Features animated title typography, rolling hill backdrop, and navigation buttons.
 * Includes Single Player and 2-Player Split-Screen Racing options.
 */
class MainMenuScreen {
public:
    MainMenuScreen();

    void setDimensions(int width, int height);

    void setOnStart(std::function<void()> cb) { m_btnStart.setOnClick(cb); }
    void setOnMultiplayer(std::function<void()> cb) { m_btnMultiplayer.setOnClick(cb); }
    void setOnOnlineMultiplayer(std::function<void()> cb) { m_btnOnline.setOnClick(cb); }
    void setOnGrandPrix(std::function<void()> cb) { m_btnGrandPrix.setOnClick(cb); }
    void setOnGarage(std::function<void()> cb) { m_btnGarage.setOnClick(cb); }
    void setOnStages(std::function<void()> cb) { m_btnStages.setOnClick(cb); }
    void setOnAccount(std::function<void()> cb) { m_btnAccount.setOnClick(cb); }
    void setOnAchievements(std::function<void()> cb) { m_btnAchievements.setOnClick(cb); }
    void setOnEvaluator(std::function<void()> cb) { m_btnEvaluator.setOnClick(cb); }
    void setOnQuit(std::function<void()> cb) { m_btnQuit.setOnClick(cb); }
    void setButtonSound(std::function<void()> cb) {
        m_btnStart.setOnSound(cb);
        m_btnMultiplayer.setOnSound(cb);
        m_btnOnline.setOnSound(cb);
        m_btnGrandPrix.setOnSound(cb);
        m_btnGarage.setOnSound(cb);
        m_btnStages.setOnSound(cb);
        m_btnAccount.setOnSound(cb);
        m_btnAchievements.setOnSound(cb);
        m_btnEvaluator.setOnSound(cb);
        m_btnQuit.setOnSound(cb);
    }

    void onMouseMove(int px, int py);
    bool onMouseDown(int px, int py);
    void onMouseUp(int px, int py);

    void update(float dt);
    void render(Graphics::Framebuffer& fb, const Core::ProfileManager& profile);
    void render(Graphics::Framebuffer& fb, int totalCoins);

    bool compactMode() const { return m_width <= 760; }
    bool mobileExtrasPage() const { return m_mobilePage == 1; }
    const RetroButton& button(int index) const;

private:
    int m_width;
    int m_height;
    float m_animTime;
    int m_mobilePage = 0;

    RetroButton m_btnStart;
    RetroButton m_btnMultiplayer;
    RetroButton m_btnOnline;
    RetroButton m_btnGrandPrix;
    RetroButton m_btnGarage;
    RetroButton m_btnStages;
    RetroButton m_btnAccount;
    RetroButton m_btnAchievements;
    RetroButton m_btnEvaluator;
    RetroButton m_btnQuit;
    RetroButton m_btnMore;

    void renderMobile(Graphics::Framebuffer& fb, const Core::ProfileManager& profile);
};

} // namespace UI
