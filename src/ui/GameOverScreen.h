#pragma once

#include "Framebuffer.h"
#include "RetroButton.h"
#include <string>
#include <vector>
#include <functional>

namespace UI {

/**
 * @brief Game Over Screen displaying crash reason, distance reached, coins, stunts, and retry.
 */
class GameOverScreen {
public:
    enum class MatchAnimMode { NONE, WINNER, LOSER, DRAW };

    GameOverScreen();

    void setDimensions(int width, int height);

    void setCrashReason(const std::string& reason) { m_reason = reason; }
    void setStats(float distance, int coins, int flips, float airTime, bool isNewRecord);
    void setMatchAnimMode(MatchAnimMode mode) { m_matchAnim = mode; }
    void clearUnlockedAchievements() { m_unlockedAchievements.clear(); }
    void addUnlockedAchievement(const std::string& title) { m_unlockedAchievements.push_back(title); }

    void setOnRetry(std::function<void()> cb) { m_btnRetry.setOnClick(cb); }
    void setOnGarage(std::function<void()> cb) { m_btnGarage.setOnClick(cb); }
    void setOnMenu(std::function<void()> cb) { m_btnMenu.setOnClick(cb); }
    void setButtonSound(std::function<void()> cb) {
        m_btnRetry.setOnSound(cb);
        m_btnGarage.setOnSound(cb);
        m_btnMenu.setOnSound(cb);
    }

    void onMouseMove(int px, int py);
    bool onMouseDown(int px, int py);
    void onMouseUp(int px, int py);

    void update(float dt);
    void render(Graphics::Framebuffer& fb);

private:
    int m_width;
    int m_height;
    float m_animTime;
    std::string m_reason;
    float m_distance;
    int m_coins;
    int m_flips;
    float m_airTime;
    bool m_isNewRecord;
    MatchAnimMode m_matchAnim = MatchAnimMode::NONE;
    std::vector<std::string> m_unlockedAchievements;

    RetroButton m_btnRetry;
    RetroButton m_btnGarage;
    RetroButton m_btnMenu;
};

} // namespace UI
