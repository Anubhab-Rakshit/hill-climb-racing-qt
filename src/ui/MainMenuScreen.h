#pragma once

#include "Framebuffer.h"
#include "RetroButton.h"
#include "ProfileManager.h"
#include <functional>
#include <vector>

namespace UI {

/**
 * @brief Main Menu Title Screen.
 * Features animated title typography, rolling hill backdrop, interactive vehicle showcase
 * carousel, top-left utility bar (Profile, Awards, Settings), and 3 core modes:
 * SOLO, MULTIPLAYER, UNLIMITED.
 */
class MainMenuScreen {
public:
    MainMenuScreen();

    void setDimensions(int width, int height);

    void setOnSolo(std::function<void()> cb) { m_btnSolo.setOnClick(cb); }
    void setOnMultiplayer(std::function<void()> cb) { m_btnMultiplayer.setOnClick(cb); }
    void setOnUnlimited(std::function<void()> cb) { m_btnUnlimited.setOnClick(cb); }
    void setOnRamayana(std::function<void()> cb) { m_btnRamayana.setOnClick(cb); }
    void setOnAccount(std::function<void()> cb) { m_btnAccount.setOnClick(cb); }
    void setOnAchievements(std::function<void()> cb) { m_btnAchievements.setOnClick(cb); }
    void setOnSettings(std::function<void()> cb) { m_btnSettings.setOnClick(cb); }
    void setOnQuit(std::function<void()> cb) { m_btnQuit.setOnClick(cb); }
    void setOnOpenGarageForVehicle(std::function<void(int vehicleIdx)> cb) { m_onOpenGarage = cb; }
    void setOnPreviewVehicleChanged(std::function<void(int vehicleIdx)> cb) { m_onPreviewChanged = cb; }

    void setPreviewVehicleIndex(int idx);
    int previewVehicleIndex() const { return m_previewVehicleIdx; }

    void setButtonSound(std::function<void()> cb) {
        m_btnSolo.setOnSound(cb);
        m_btnMultiplayer.setOnSound(cb);
        m_btnUnlimited.setOnSound(cb);
        m_btnRamayana.setOnSound(cb);
        m_btnAccount.setOnSound(cb);
        m_btnAchievements.setOnSound(cb);
        m_btnSettings.setOnSound(cb);
        m_btnQuit.setOnSound(cb);
        m_btnPrevVeh.setOnSound(cb);
        m_btnNextVeh.setOnSound(cb);
    }

    std::vector<const RetroButton*> layoutButtons() const {
        return {
            &m_btnSolo, &m_btnMultiplayer, &m_btnUnlimited, &m_btnRamayana,
            &m_btnAccount, &m_btnAchievements, &m_btnSettings,
            &m_btnQuit, &m_btnPrevVeh, &m_btnNextVeh
        };
    }

    void onMouseMove(int px, int py);
    bool onMouseDown(int px, int py);
    void onMouseUp(int px, int py);

    void update(float dt);
    void render(Graphics::Framebuffer& fb, const Core::ProfileManager& profile);
    void render(Graphics::Framebuffer& fb, int totalCoins);

private:
    int m_width;
    int m_height;
    float m_animTime;
    int m_previewVehicleIdx = 0;

    // Showcase hit zones (clickable to enter Garage directly)
    int m_vehHitX = 160;
    int m_vehHitY = 230;
    int m_vehHitW = 220;
    int m_vehHitH = 110;
    int m_cardHitX = 22;
    int m_cardHitY = 420;
    int m_cardHitW = 500;
    int m_cardHitH = 64;
    bool m_showcaseHovered = false;
    bool m_showcasePressed = false;

    // 4 Right Console Mode Buttons
    RetroButton m_btnSolo;
    RetroButton m_btnMultiplayer;
    RetroButton m_btnUnlimited;
    RetroButton m_btnRamayana;

    // Top-Left Utility Pills & Top-Right Quit Pill
    RetroButton m_btnAccount;
    RetroButton m_btnAchievements;
    RetroButton m_btnSettings;
    RetroButton m_btnQuit;

    // Vehicle Showcase Carousel Arrows
    RetroButton m_btnPrevVeh;
    RetroButton m_btnNextVeh;

    std::function<void(int)> m_onOpenGarage;
    std::function<void(int)> m_onPreviewChanged;
};

} // namespace UI
