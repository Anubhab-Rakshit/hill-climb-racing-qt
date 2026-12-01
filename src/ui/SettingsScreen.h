#pragma once

#include "Framebuffer.h"
#include "RetroButton.h"
#include "ProfileManager.h"
#include <functional>
#include <string>

namespace UI {

/**
 * @brief Top-left Settings Screen for Driver Name, Driver Sprite, Soundtrack,
 * Audio Volumes, Language Toggle, and quick navigation to Profile/Achievements.
 */
class SettingsScreen {
public:
    SettingsScreen();

    void setDimensions(int width, int height);
    void syncFromProfile(const Core::ProfileManager& profile);

    void setOnBack(std::function<void()> cb) { m_btnBack.setOnClick(cb); }
    void setOnOpenProfile(std::function<void()> cb) { m_btnProfile.setOnClick(cb); }
    void setOnOpenAchievements(std::function<void()> cb) { m_btnAchievements.setOnClick(cb); }
    void setOnMusicChanged(std::function<void(int trackIdx)> cb) { m_onMusicChanged = cb; }
    void setOnVolumeChanged(std::function<void()> cb) { m_onVolumeChanged = cb; }
    void setOnDriverNameChanged(std::function<void(const std::string&)> cb) { m_onDriverNameChanged = cb; }

    void setButtonSound(std::function<void()> cb);

    void onKeyPress(int key, const std::string& text, Core::ProfileManager& profile);
    void onMouseMove(int px, int py);
    bool onMouseDown(int px, int py, Core::ProfileManager& profile);
    void onMouseUp(int px, int py);

    void update(float dt);
    void render(Graphics::Framebuffer& fb, const Core::ProfileManager& profile);

    static const char* musicTrackLabel(int trackIdx);
    static const char* driverLabel(Physics::DriverType type);

private:
    int m_width = 960;
    int m_height = 540;
    float m_animTime = 0.0f;
    bool m_editingName = false;
    std::string m_nameDraft = "DRIVER 01";

    RetroButton m_btnBack;
    RetroButton m_btnProfile;
    RetroButton m_btnAchievements;

    RetroButton m_btnDriverPrev;
    RetroButton m_btnDriverNext;
    RetroButton m_btnClearName;
    RetroButton m_btnMusicPrev;
    RetroButton m_btnMusicNext;
    RetroButton m_btnLangToggle;
    RetroButton m_btnMasterMinus;
    RetroButton m_btnMasterPlus;
    RetroButton m_btnMusicVolMinus;
    RetroButton m_btnMusicVolPlus;

    std::function<void(int)> m_onMusicChanged;
    std::function<void()> m_onVolumeChanged;
    std::function<void(const std::string&)> m_onDriverNameChanged;

    int m_nameBoxX = 0;
    int m_nameBoxY = 0;
    int m_nameBoxW = 280;
    int m_nameBoxH = 34;

    void layoutWidgets();
};

} // namespace UI
