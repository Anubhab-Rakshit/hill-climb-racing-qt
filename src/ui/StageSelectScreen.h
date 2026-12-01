#pragma once

#include "Framebuffer.h"
#include "RetroButton.h"
#include "ProfileManager.h"
#include "TerrainConfig.h"
#include <string>
#include <functional>
#include <vector>
#include <algorithm>

namespace UI {

/**
 * @brief Stage & Biome Selection Screen for Unlimited Mode.
 * Supports browsing the 6 core biomes with rich scenic previews, checkpoint completion badges,
 * active card selection highlight, and dual unlock paths (via progression or coin economy).
 */
class StageSelectScreen {
public:
    StageSelectScreen();

    void setDimensions(int width, int height);

    void setOnBack(std::function<void()> cb) { m_btnBack.setOnClick(cb); }
    void setOnSelectStage(std::function<void(const std::string& stageId, int level)> cb) { m_onSelectStage = cb; }
    void setMultiplayerMode(bool enabled) { m_multiplayerFlow = enabled; }
    void setButtonSound(std::function<void()> cb);

    void onMouseMove(int px, int py);
    bool onMouseDown(int px, int py, Core::ProfileManager& profile);
    void onMouseUp(int px, int py);

    void update(float dt);
    void render(Graphics::Framebuffer& fb, const Core::ProfileManager& profile);

    int currentPage() const { return m_page; }
    void setPage(int p) { m_page = std::clamp(p, 0, 1); }
    int selectedLevel() const { return m_selectedLevel; }
    void setSelectedLevel(int level) { m_selectedLevel = std::clamp(level, 1, 5); }
    int selectedStageIndex() const { return m_selectedStageIdx; }
    void setSelectedStageIndex(int idx) { m_selectedStageIdx = std::clamp(idx, 0, 5); }

    // Layout geometry accessors (used by UILayoutRegression)
    int cardX(int col) const;
    int cardY() const { return m_cardY; }
    int cardWidth() const { return m_cardW; }
    int cardHeight() const { return m_cardH; }
    const RetroButton& stageButton(int idx) const { return m_btnStageAction[std::clamp(idx, 0, 5)]; }

private:
    int m_width;
    int m_height;
    float m_animTime;
    int m_page; // 0 = stages 0..2, 1 = stages 3..5
    int m_selectedStageIdx = 0; // Default highlighted card (Countryside)
    int m_hoveredCardCol = -1;
    bool m_multiplayerFlow = false;

    // Cached responsive card metrics
    int m_cardW = 344;
    int m_cardH = 536;
    int m_cardGap = 28;
    int m_cardStartX = 96;
    int m_cardY = 122;

    RetroButton m_btnBack;
    RetroButton m_btnPrevPage;
    RetroButton m_btnNextPage;
    int m_selectedLevel = 0;

    // 6 Stage Select Buttons
    RetroButton m_btnStageAction[6];

    std::function<void(const std::string& stageId, int level)> m_onSelectStage;

    void drawBackdrop(Graphics::Framebuffer& fb);
    void drawStageThumbnail(Graphics::Framebuffer& fb, int x, int y, int w, int h, int stageIdx);
    void renderMobile(Graphics::Framebuffer& fb, const Core::ProfileManager& profile);
};

} // namespace UI
