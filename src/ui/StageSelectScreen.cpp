#include "StageSelectScreen.h"
#include "RasterFont.h"
#include "UITheme.h"
#include "UIComponents.h"
#include "LocalizationManager.h"
#include <cmath>
#include <string>
#include <algorithm>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QPen>

namespace UI {

struct StageCardMeta {
    std::string id;
    std::string name;
    std::string desc;
    std::string gravity;
    int difficultyStars;
    std::string unlockRequirement;
    uint32_t stripeColor;
};

static const StageCardMeta s_stages[9] = {
    {"countryside", "COUNTRYSIDE", "Smooth Rolling Hills", "1.0G (Normal)", 2, "Starter Stage", Theme::GREEN_GAS},
    {"desert", "DESERT DUNES", "Loose Sand & Slip-Faces", "1.0G (Loose)", 3, "Clear Countryside", Theme::GOLD},
    {"arctic", "ARCTIC TUNDRA", "Slippery Glacial Crevasses", "1.0G (Ice)", 4, "Clear Desert", 0xFF00E5FF},
    {"mountain", "MOUNTAIN RIDGE", "Craggy Rocky Escarpments", "1.0G (Rocky)", 4, "Clear Arctic", 0xFF78909C},
    {"moon", "THE MOON", "Floaty Low-G Impact Craters", "0.16G (Lunar)", 5, "Clear Mountain", 0xFFECEFF1},
    {"volcano", "INFERNO PEAKS", "Dense Gravity & Calderas", "1.17G (Heavy)", 5, "Clear The Moon", 0xFFFF3D00},
    {"neon", "NEON HIGHWAY", "Cyberpunk Synthwave Grid", "1.0G (Speed)", 4, "Clear Inferno", 0xFF00E5FF},
    {"super_countryside", "SUPER COUNTRYSIDE", "Roller-Coaster Mega Jumps", "1.0G (Extreme)", 5, "Clear Neon", 0xFF00E676},
    {"seasons", "CHANGING SEASONS", "Dynamic 4-Season Journey", "1.0G (Dynamic)", 5, "Clear Super Country", 0xFFFFB74D}
};

StageSelectScreen::StageSelectScreen()
    : m_width(Theme::VIRTUAL_WIDTH)
    , m_height(Theme::VIRTUAL_HEIGHT)
    , m_animTime(0.0f)
    , m_page(0)
    , m_btnBack(20, 14, 110, 36, "< MENU", 0xFF37474F)
    , m_btnPrevPage(0, 0, 80, 28, "< PREV", 0xFF263238)
    , m_btnNextPage(0, 0, 80, 28, "NEXT >", 0xFF263238)
    , m_btnPrevLevel(0, 0, 70, 28, "LVL <", 0xFF263238)
    , m_btnNextLevel(0, 0, 70, 28, "LVL >", 0xFF263238)
{
    m_btnBack.setKeyHint("ESC");
    for (int i = 0; i < 9; ++i) {
        m_btnStageAction[i] = RetroButton(0, 0, 240, 42, "PLAY", Theme::GREEN_GAS);
        m_btnStageAction[i].setKeyHint("ENTER");
        std::string sId = s_stages[i].id;
        m_btnStageAction[i].setOnClick([this, sId]() {
            if (m_onSelectStage) m_onSelectStage(sId, m_selectedLevel);
        });
    }

    setDimensions(m_width, m_height);
}

void StageSelectScreen::setButtonSound(std::function<void()> cb) {
    m_btnBack.setOnSound(cb);
    m_btnPrevPage.setOnSound(cb);
    m_btnNextPage.setOnSound(cb);
    m_btnPrevLevel.setOnSound(cb);
    m_btnNextLevel.setOnSound(cb);
    for (int i = 0; i < 9; ++i) {
        m_btnStageAction[i].setOnSound(cb);
    }
}

void StageSelectScreen::setDimensions(int width, int height) {
    m_width = width;
    m_height = height;

    m_btnBack.setPosition(20, 14);

    int cx = m_width / 2;
    m_btnPrevPage.setPosition(cx - 130, 54);
    m_btnPrevPage.setSize(75, 26);
    m_btnNextPage.setPosition(cx + 55, 54);
    m_btnNextPage.setSize(75, 26);
    m_btnPrevLevel.setPosition(cx - 235, 54);
    m_btnPrevLevel.setSize(70, 26);
    m_btnNextLevel.setPosition(cx + 165, 54);
    m_btnNextLevel.setSize(70, 26);

    int cardW = (width >= 1200) ? 320 : 270;
    int cardGap = (width >= 1200) ? 30 : 20;
    int totalCardsW = 3 * cardW + 2 * cardGap;
    int startX = (m_width - totalCardsW) / 2;
    int cardY = (height >= 700) ? 108 : 88;
    int cardH = (height >= 700) ? 460 : 405;
    int btnW = cardW - 28;
    int btnH = (height >= 700) ? 42 : 40;
    int btnY = cardY + cardH - btnH - 10;

    for (int i = 0; i < 3; ++i) {
        // Page 0 buttons (0..2)
        int x = startX + i * (cardW + cardGap) + 14;
        m_btnStageAction[i].setPosition(x, btnY);
        m_btnStageAction[i].setSize(btnW, btnH);

        // Page 1 buttons (3..5)
        m_btnStageAction[i + 3].setPosition(x, btnY);
        m_btnStageAction[i + 3].setSize(btnW, btnH);

        // Page 2 buttons (6..8)
        m_btnStageAction[i + 6].setPosition(x, btnY);
        m_btnStageAction[i + 6].setSize(btnW, btnH);
    }
}

void StageSelectScreen::update(float dt) {
    m_animTime += dt;
}

void StageSelectScreen::onMouseMove(int px, int py) {
    m_btnBack.onMouseMove(px, py);
    m_btnPrevPage.onMouseMove(px, py);
    m_btnNextPage.onMouseMove(px, py);
    m_btnPrevLevel.onMouseMove(px, py);
    m_btnNextLevel.onMouseMove(px, py);

    int startIdx = m_page * 3;
    for (int i = startIdx; i < startIdx + 3; ++i) {
        m_btnStageAction[i].onMouseMove(px, py);
    }
}

bool StageSelectScreen::onMouseDown(int px, int py, Core::ProfileManager& profile) {
    if (m_btnBack.onMouseDown(px, py)) return true;
    if (m_btnPrevPage.onMouseDown(px, py)) return true;
    if (m_btnNextPage.onMouseDown(px, py)) return true;
    if (m_btnPrevLevel.onMouseDown(px, py)) return true;
    if (m_btnNextLevel.onMouseDown(px, py)) return true;

    int startIdx = m_page * 3;
    for (int i = startIdx; i < startIdx + 3; ++i) {
        const std::string& sId = s_stages[i].id;
        if (!profile.isStageUnlocked(sId) && m_btnStageAction[i].contains(px, py)) {
            if (profile.unlockStageWithCoins(sId)) {
                m_btnStageAction[i].setText("PLAY");
                m_btnStageAction[i].setBaseColor(Theme::GREEN_GAS);
            }
            return true;
        }
        if (m_btnStageAction[i].onMouseDown(px, py)) return true;
    }

    return false;
}

void StageSelectScreen::onMouseUp(int px, int py) {
    m_btnBack.onMouseUp(px, py);

    if (m_btnPrevPage.isPressed() && m_btnPrevPage.contains(px, py)) {
        m_page = std::max(0, m_page - 1);
    }
    m_btnPrevPage.onMouseUp(px, py);

    if (m_btnNextPage.isPressed() && m_btnNextPage.contains(px, py)) {
        m_page = std::min(2, m_page + 1);
    }
    m_btnNextPage.onMouseUp(px, py);

    if (m_btnPrevLevel.isPressed() && m_btnPrevLevel.contains(px, py)) {
        m_selectedLevel = std::max(1, m_selectedLevel - 1);
    }
    m_btnPrevLevel.onMouseUp(px, py);

    if (m_btnNextLevel.isPressed() && m_btnNextLevel.contains(px, py)) {
        m_selectedLevel = std::min(5, m_selectedLevel + 1);
    }
    m_btnNextLevel.onMouseUp(px, py);

    int startIdx = m_page * 3;
    for (int i = startIdx; i < startIdx + 3; ++i) {
        m_btnStageAction[i].onMouseUp(px, py);
    }
}

void StageSelectScreen::drawStageThumbnail(Graphics::Framebuffer& fb, int x, int y, int w, int h, int stageIdx) {
    auto toQCol = [](uint32_t argb) {
        return QColor(static_cast<int>((argb >> 16) & 0xFF),
                      static_cast<int>((argb >> 8) & 0xFF),
                      static_cast<int>(argb & 0xFF), 255);
    };

    uint32_t skyTop = 0xFF1E88E5, skyBot = 0xFF90CAF9, groundCol = 0xFF43A047, subCol = 0xFF2E7D32;
    float freq = 6.28f, spd = 1.2f, amp = 14.0f, baseFrac = 0.56f;

    if (stageIdx == 1) { skyTop = 0xFFE65100; skyBot = 0xFFFFCC80; groundCol = 0xFFFFB300; subCol = 0xFFBF360C; freq = 8.0f; spd = 0.8f; amp = 16.0f; }
    else if (stageIdx == 2) { skyTop = 0xFF263238; skyBot = 0xFF80DEEA; groundCol = 0xFFE0F7FA; subCol = 0xFF4DD0E1; freq = 7.0f; spd = 0.6f; amp = 15.0f; }
    else if (stageIdx == 3) { skyTop = 0xFF1A232E; skyBot = 0xFF546E7A; groundCol = 0xFF90A4AE; subCol = 0xFF37474F; freq = 11.0f; spd = 0.2f; amp = 20.0f; }
    else if (stageIdx == 4) { skyTop = 0xFF04070E; skyBot = 0xFF1B263B; groundCol = 0xFFB0BEC5; subCol = 0xFF546E7A; freq = 4.5f; spd = 0.0f; amp = 11.0f; baseFrac = 0.62f; }
    else if (stageIdx == 5) { skyTop = 0xFF1F0606; skyBot = 0xFF7F1D1D; groundCol = 0xFFFF3D00; subCol = 0xFF4E1111; freq = 9.5f; spd = 1.0f; amp = 18.0f; }
    else if (stageIdx == 6) { skyTop = 0xFF0D001A; skyBot = 0xFF4A148C; groundCol = 0xFF00E5FF; subCol = 0xFF880E4F; freq = 8.5f; spd = 1.6f; amp = 15.0f; }
    else if (stageIdx == 7) { skyTop = 0xFF01579B; skyBot = 0xFF4FC3F7; groundCol = 0xFF00E676; subCol = 0xFF00897B; freq = 5.5f; spd = 1.1f; amp = 22.0f; }
    else if (stageIdx >= 8) { skyTop = 0xFF263238; skyBot = 0xFF78909C; groundCol = 0xFFFFD54F; subCol = 0xFF5D4037; freq = 7.0f; spd = 0.9f; amp = 15.0f; }

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        const QRectF thumbRect(x, y, w, h);
        QPainterPath clip;
        clip.addRoundedRect(thumbRect, 6.0, 6.0);
        p.setClipPath(clip);

        // Smooth sky gradient
        QLinearGradient skyGrad(x, y, x, y + h);
        skyGrad.setColorAt(0.0, toQCol(skyTop));
        skyGrad.setColorAt(1.0, toQCol(skyBot));
        p.fillRect(thumbRect, skyGrad);

        // Smooth curved hill body + top crest ribbon
        QPainterPath hillPath;
        QPainterPath ridgePath;
        hillPath.moveTo(x, y + h);
        for (int px = 0; px <= w; px += 4) {
            float t = static_cast<float>(px) / static_cast<float>(w);
            qreal hy = y + std::sin(t * freq + m_animTime * spd) * amp + h * baseFrac;
            hillPath.lineTo(x + px, hy);
            if (px == 0) ridgePath.moveTo(x + px, hy);
            else ridgePath.lineTo(x + px, hy);
        }
        hillPath.lineTo(x + w, y + h);
        hillPath.closeSubpath();

        QLinearGradient groundGrad(x, y + h * 0.45, x, y + h);
        groundGrad.setColorAt(0.0, toQCol(subCol));
        groundGrad.setColorAt(1.0, toQCol(subCol).darker(150));
        p.setPen(Qt::NoPen);
        p.setBrush(groundGrad);
        p.drawPath(hillPath);

        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(toQCol(groundCol), 5.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(ridgePath);
    }

    // Special thumbnail decorative elements
    if (stageIdx == 0) {
        // Countryside Clouds
        fb.fillCircle(x + 30, y + 20, 10, 0xFFFFFFFF);
        fb.fillCircle(x + 42, y + 22, 8, 0xFFFFFFFF);
    } else if (stageIdx == 1) {
        // Scorching Sun
        fb.fillCircle(x + 28, y + 24, 10, 0xFFFFD54F);
        fb.fillCircle(x + 28, y + 24, 6, 0xFFFFF9C4);
    } else if (stageIdx == 2) {
        // Falling Arctic Snowflakes
        for (int s = 0; s < 8; ++s) {
            int sx = (s * 31 + static_cast<int>(m_animTime * 20.0f)) % (w - 10);
            int sy = (s * 13 + static_cast<int>(m_animTime * 35.0f)) % (h / 2);
            fb.fillRect(x + sx, y + sy, 2, 2, 0xFFFFFFFF);
        }
    } else if (stageIdx == 3) {
        // Mountain Snowcap ridge line
        for (int sx = 0; sx < w; ++sx) {
            float t = static_cast<float>(sx) / w;
            float hy = std::sin(t * 12.0f) * 22.0f + h * 0.50f;
            if (hy < h * 0.44f) {
                fb.fillRect(x + sx, y + static_cast<int>(hy), 1, 4, 0xFFECEFF1);
            }
        }
    } else if (stageIdx == 4) {
        // Distant Earth in moon sky
        fb.fillCircle(x + w - 28, y + 24, 11, 0xFF1E88E5);
        fb.fillCircle(x + w - 26, y + 22, 5, 0xFF43A047);
        // Twinkling stars
        int starPos[5][2] = {{12, 14}, {34, 25}, {60, 10}, {85, 28}, {110, 15}};
        for (int s = 0; s < 5; ++s) {
            if (static_cast<int>(m_animTime * 4.0f + s) % 3 != 0) {
                fb.setPixelFast(x + starPos[s][0], y + starPos[s][1], 0xFFFFFFFF);
            }
        }
    } else if (stageIdx == 5) {
        // Volcanic ash embers
        for (int s = 0; s < 7; ++s) {
            int ex = (s * 33 + static_cast<int>(m_animTime * 15.0f)) % (w - 10);
            int ey = (h / 2) - ((s * 11 + static_cast<int>(m_animTime * 25.0f)) % (h / 2));
            fb.setPixelFast(x + ex, y + ey, (s % 2 == 0) ? 0xFFFF5722 : 0xFFFFD54F);
        }
    }

    // Outer border with subtle glass shine
    fb.drawRect(x, y, w, h, Theme::CARD_BORDER);
    fb.fillRect(x + 2, y + 2, w - 4, 1, 0x33FFFFFF);
}

void StageSelectScreen::render(Graphics::Framebuffer& fb, const Core::ProfileManager& profile) {
    // 1. Dark Gradient Background
    fb.fillVerticalGradient(0, 0, m_width, m_height, 0xFF080E18, 0xFF121B2A);

    // 2. Header
    m_btnBack.render(fb, 2);

    int cx = m_width / 2;
    int headW = 300;
    UIComponents::drawArcadePanel(fb, cx - headW / 2, 12, headW, 36, 0xEE0B121C, 0xFF37474F, Theme::GOLD, 2, true, true);
    Graphics::RasterFont::drawStringCentered(fb, cx, 22, m_multiplayerFlow ? "SELECT 2P STAGE" : "SELECT STAGE TRACK", Theme::GOLD, 2);

    // Master Currency Pill
    int coinBoxW = 155;
    int coinBoxH = 34;
    int coinBoxX = m_width - coinBoxW - 24;
    int coinBoxY = 14;
    UIComponents::drawCoinBadge(fb, coinBoxX, coinBoxY, coinBoxW, coinBoxH, profile.coins(), m_animTime);

    // Paging Controls
    m_btnPrevPage.setEnabled(m_page > 0);
    m_btnPrevPage.setBaseColor((m_page > 0) ? 0xFF2A394A : 0xFF1E2834);
    m_btnPrevPage.render(fb, 1);

    m_btnNextPage.setEnabled(m_page < 2);
    m_btnNextPage.setBaseColor((m_page < 2) ? 0xFF2A394A : 0xFF1E2834);
    m_btnNextPage.render(fb, 1);

    m_btnPrevLevel.setEnabled(m_selectedLevel > 1);
    m_btnPrevLevel.setBaseColor((m_selectedLevel > 1) ? 0xFF2A394A : 0xFF1E2834);
    m_btnPrevLevel.render(fb, 1);

    m_btnNextLevel.setEnabled(m_selectedLevel < 5);
    m_btnNextLevel.setBaseColor((m_selectedLevel < 5) ? 0xFF2A394A : 0xFF1E2834);
    m_btnNextLevel.render(fb, 1);

    std::string pageStr = "PAGE " + std::to_string(m_page + 1) + " OF 3   LEVEL " +
                          std::to_string(m_selectedLevel) + " / 5";
    Graphics::RasterFont::drawStringCentered(fb, cx, 58, pageStr, Theme::CYAN_UPGRADE, 1);

    // Illuminated Page Navigation Dots
    for (int p = 0; p < 3; ++p) {
        int dotX = cx - 20 + p * 20;
        int dotY = 72;
        uint32_t dotCol = (m_page == p) ? Theme::CYAN_UPGRADE : 0xFF2A3A4E;
        fb.fillCircle(dotX, dotY, (m_page == p) ? 4 : 3, dotCol);
        if (m_page == p) fb.setPixelFast(dotX, dotY, 0xFFFFFFFF);
    }

    int cardW = (m_width >= 1200) ? 320 : 270;
    int cardGap = (m_width >= 1200) ? 30 : 20;
    int totalCardsW = 3 * cardW + 2 * cardGap;
    int startX = (m_width - totalCardsW) / 2;
    int cardY = (m_height >= 700) ? 108 : 88;
    int cardH = (m_height >= 700) ? 460 : 405;
    int thumbH = (m_height >= 700) ? 125 : 105;
    int btnH = (m_height >= 700) ? 42 : 40;

    int startIdx = m_page * 3;
    for (int i = 0; i < 3; ++i) {
        int idx = startIdx + i;
        const auto& stage = s_stages[idx];
        int x = startX + i * (cardW + cardGap);
        int y = cardY;

        // Card Frame
        UIComponents::drawArcadePanel(fb, x, y, cardW, cardH, Theme::CARD_BG, Theme::CARD_BORDER, stage.stripeColor, 4, true, true);

        // Biome Mini-Icon in top-left of card
        UIComponents::drawBiomeIcon(fb, x + 12, y + 10, idx);

        // Title
        std::string locName = Core::LocalizationManager::instance().getStageName(stage.id);
        std::string locDesc = Core::LocalizationManager::instance().getStageTagline(stage.id);
        Graphics::RasterFont::drawString(fb, x + 34, y + 11, locName, Theme::TEXT_WHITE, 2);

        // Thumbnail
        drawStageThumbnail(fb, x + 14, y + 36, cardW - 28, thumbH, idx);

        // Info Chips
        int infoY = y + 36 + thumbH + 10;
        Graphics::RasterFont::drawStringCentered(fb, x + cardW / 2, infoY, locDesc, Theme::TEXT_MUTED, 1);
        Graphics::RasterFont::drawStringCentered(fb, x + cardW / 2, infoY + 18, "GRAVITY: " + stage.gravity, Theme::CYAN_UPGRADE, 1);

        // Difficulty Rating with Pixel Stars
        int starStartX = x + cardW / 2 - (5 * 10) / 2;
        int starY = infoY + 36;
        Graphics::RasterFont::drawString(fb, x + 20, starY - 1, "DIFFICULTY:", Theme::TEXT_MUTED, 1);
        for (int s = 0; s < 5; ++s) {
            UIComponents::drawStar(fb, starStartX + 35 + s * 12, starY + 2, 4, (s < stage.difficultyStars), Theme::GOLD, 0xFF37474F);
        }

        // Checkpoint Progression Display Box
        int cpCleared = profile.getStageCheckpointProgress(stage.id);
        bool completed = profile.isStageCompleted(stage.id);

        int progBoxW = cardW - 28;
        int progBoxH = 46;
        int progBoxX = x + 14;
        int progBoxY = starY + 18;

        UIComponents::drawArcadePanel(fb, progBoxX, progBoxY, progBoxW, progBoxH, 0xFF121B27, 0xFF2A3A4E, 0, 0, false, false);

        if (completed) {
            Graphics::RasterFont::drawStringCentered(fb, x + cardW / 2, progBoxY + 8, "STAGE CLEARED (5/5)", Theme::GREEN_GAS, 1);
            // 5 Glowing Gold Pixel Stars
            int starsStartX = x + cardW / 2 - (5 * 18) / 2 + 8;
            for (int s = 0; s < 5; ++s) {
                UIComponents::drawStar(fb, starsStartX + s * 18, progBoxY + 28, 5, true, Theme::GOLD, 0xFFFFA000);
            }
        } else {
            std::string cpStr = "CHECKPOINTS: " + std::to_string(cpCleared) + " / 5";
            Graphics::RasterFont::drawStringCentered(fb, x + cardW / 2, progBoxY + 8, cpStr, Theme::GOLD, 1);

            // 5 Segmented Illuminated Progress Bars
            UIComponents::drawSegmentedBar(fb, progBoxX + 16, progBoxY + 24, progBoxW - 32, 12, cpCleared, 5,
                                          Theme::GREEN_GAS, 0xFF192534, 0x88FFFFFF);
        }

        // High Score Record Box
        float rec = profile.getRecordDistance(stage.id);
        std::string recStr = "RECORD: " + UIComponents::formatNumber(static_cast<int64_t>(rec)) + "m";
        int recY = progBoxY + 54;
        Graphics::RasterFont::drawStringCentered(fb, x + cardW / 2, recY, recStr, Theme::GOLD, 2);

        // Unlock status & Action Button
        bool unlocked = m_multiplayerFlow || profile.isStageUnlocked(stage.id);
        auto& btn = m_btnStageAction[idx];
        int btnY = y + cardH - btnH - 10;

        if (unlocked) {
            btn.setText(m_multiplayerFlow ? "2P RACE" : "PLAY");
            btn.setBaseColor(Theme::GREEN_GAS);
            btn.setEnabled(true);
        } else {
            int cost = profile.getStageUnlockCost(stage.id);
            bool canAfford = (profile.coins() >= cost);
            btn.setText("UNLOCK $" + UIComponents::formatNumber(cost));
            btn.setBaseColor(canAfford ? Theme::GOLD : 0xFF37474F);
            btn.setEnabled(canAfford);

            // Requirement hint under button
            std::string reqHint = "(" + stage.unlockRequirement + ")";
            Graphics::RasterFont::drawStringCentered(fb, x + cardW / 2, btnY - 14, reqHint, Theme::TEXT_MUTED, 1);
        }

        btn.setPosition(x + 14, btnY);
        btn.setSize(cardW - 28, btnH);
        btn.render(fb, 2);
    }
}

} // namespace UI
