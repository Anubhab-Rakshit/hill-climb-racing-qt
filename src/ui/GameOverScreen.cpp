#include "GameOverScreen.h"
#include "RasterFont.h"
#include "UITheme.h"
#include "UIComponents.h"
#include "LocalizationManager.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace UI {

GameOverScreen::GameOverScreen()
    : m_width(Theme::VIRTUAL_WIDTH)
    , m_height(Theme::VIRTUAL_HEIGHT)
    , m_animTime(0.0f)
    , m_reason("DRIVER DOWN!")
    , m_distance(0.0f)
    , m_coins(0)
    , m_flips(0)
    , m_airTime(0.0f)
    , m_isNewRecord(false)
    , m_btnRetry(0, 0, 180, 46, "RETRY", Theme::GREEN_GAS)
    , m_btnGarage(0, 0, 180, 46, "GARAGE", Theme::GOLD)
    , m_btnMenu(0, 0, 180, 46, "MENU", 0xFF37474F)
{
    m_btnRetry.setKeyHint("R");
    m_btnMenu.setKeyHint("ESC");
    setDimensions(m_width, m_height);
}

void GameOverScreen::setDimensions(int width, int height) {
    m_width = width;
    m_height = height;

    const bool compact = (width <= 760);
    int btnW = compact ? 170 : ((width >= 1200) ? 195 : 180);
    int btnH = compact ? 40 : ((height >= 700) ? 48 : 46);
    int gap = compact ? 12 : ((width >= 1200) ? 20 : 18);
    int totalW = 3 * btnW + 2 * gap;
    int startX = (width - totalW) / 2;
    int boxH = compact ? (height - 24) : ((height >= 700) ? 450 : 410);
    int boxY = (height - boxH) / 2;
    int btnY = boxY + boxH - btnH - 24;

    m_btnRetry.setPosition(startX, btnY);
    m_btnRetry.setSize(btnW, btnH);

    m_btnGarage.setPosition(startX + btnW + gap, btnY);
    m_btnGarage.setSize(btnW, btnH);

    m_btnMenu.setPosition(startX + (btnW + gap) * 2, btnY);
    m_btnMenu.setSize(btnW, btnH);
}

void GameOverScreen::update(float dt) {
    m_animTime += dt;
}

void GameOverScreen::setStats(float distance, int coins, int flips, float airTime, bool isNewRecord) {
    m_distance = distance;
    m_coins = coins;
    m_flips = flips;
    m_airTime = airTime;
    m_isNewRecord = isNewRecord;
    m_matchAnim = MatchAnimMode::NONE;
}

void GameOverScreen::onMouseMove(int px, int py) {
    m_btnRetry.onMouseMove(px, py);
    m_btnGarage.onMouseMove(px, py);
    m_btnMenu.onMouseMove(px, py);
}

bool GameOverScreen::onMouseDown(int px, int py) {
    if (m_btnRetry.onMouseDown(px, py)) return true;
    if (m_btnGarage.onMouseDown(px, py)) return true;
    if (m_btnMenu.onMouseDown(px, py)) return true;
    return false;
}

void GameOverScreen::onMouseUp(int px, int py) {
    m_btnRetry.onMouseUp(px, py);
    m_btnGarage.onMouseUp(px, py);
    m_btnMenu.onMouseUp(px, py);
}

void GameOverScreen::render(Graphics::Framebuffer& fb) {
    // 1. Darkened scanline raster overlay
    fb.fillRect(0, 0, m_width, m_height, 0xD0080C14);
    for (int sy = 0; sy < m_height; sy += 3) {
        fb.fillRect(0, sy, m_width, 1, 0x18000000);
    }

    // 2. Centered Summary Modal Card
    int boxW = (m_width <= 760) ? (m_width - 24) : ((m_width >= 1200) ? 680 : 620);
    int boxH = (m_width <= 760) ? (m_height - 24) : ((m_height >= 700) ? 450 : 410);
    int boxX = (m_width - boxW) / 2;
    int boxY = (m_height - boxH) / 2;

    uint32_t stripeCol = (m_matchAnim == MatchAnimMode::WINNER) ? Theme::GOLD :
                         (m_matchAnim == MatchAnimMode::LOSER) ? 0xFF607D8B :
                         (m_reason == "OUT OF FUEL!") ? Theme::GOLD : Theme::RED_BRAKE;
    UIComponents::drawArcadePanel(fb, boxX, boxY, boxW, boxH, Theme::CARD_BG, stripeCol, stripeCol, 4, true, true);

    if (m_matchAnim == MatchAnimMode::WINNER) {
        static const uint32_t kConfettiCols[5] = {0xFFFFD600, 0xFF00E676, 0xFF00E5FF, 0xFFFF4081, 0xFFFFFFFF};
        for (int i = 0; i < 36; ++i) {
            int cxConf = (i * 89 + static_cast<int>(std::sin(m_animTime * 2.2f + i) * 28.0f)) % std::max(1, m_width);
            int cyConf = (i * 47 + static_cast<int>(m_animTime * (70.0f + (i % 5) * 18.0f))) % std::max(1, m_height);
            fb.fillRect(cxConf, cyConf, (i % 2 == 0) ? 7 : 5, 5, kConfettiCols[i % 5]);
        }
        int crownY = boxY - 18 + static_cast<int>(std::sin(m_animTime * 5.0f) * 4.0f);
        UIComponents::drawStar(fb, m_width / 2, crownY, 15, true, Theme::GOLD, 0xFFFFA000);
    } else if (m_matchAnim == MatchAnimMode::LOSER) {
        for (int c = 0; c < 4; ++c) {
            int cloudX = boxX + 95 + c * 145 + static_cast<int>(std::sin(m_animTime + c) * 6.0f);
            fb.fillCircle(cloudX, boxY - 12, 20, 0xCC37474F);
            fb.fillCircle(cloudX - 14, boxY - 8, 14, 0xCC263238);
            fb.fillCircle(cloudX + 14, boxY - 8, 14, 0xCC263238);
        }
        for (int r = 0; r < 28; ++r) {
            int rx = (r * 73 + static_cast<int>(m_animTime * 22.0f)) % std::max(1, m_width);
            int ry = (r * 41 + static_cast<int>(m_animTime * 240.0f)) % std::max(1, m_height);
            fb.drawLine(rx, ry, rx - 4, ry + 11, 0xAA64B5F6);
        }
    }

    // Corner Rivets
    fb.fillCircle(boxX + 8, boxY + 8, 2, Theme::CHROME_MID);
    fb.fillCircle(boxX + boxW - 9, boxY + 8, 2, Theme::CHROME_MID);
    fb.fillCircle(boxX + 8, boxY + boxH - 9, 2, Theme::CHROME_MID);
    fb.fillCircle(boxX + boxW - 9, boxY + boxH - 9, 2, Theme::CHROME_MID);

    int cx = m_width / 2;

    // Header Title (e.g. "DRIVER DOWN!" or "OUT OF FUEL!")
    std::string dispReason = m_reason;
    if (Core::LocalizationManager::instance().isBengali()) {
        if (m_reason.find("FUEL") != std::string::npos) {
            dispReason = "TEL SHESH! GARI BONDHO";
        } else if (m_reason.find("DRIVER") != std::string::npos) {
            dispReason = "GHAR MOTKE GECHE! (CRASH)";
        } else if (m_reason.find("FINISH") != std::string::npos) {
            dispReason = "JAI HIND! FINISH LINE!";
        } else {
            dispReason = "GARI DHOBA! KHELA SHESH";
        }
    }
    Graphics::RasterFont::drawStringCentered(fb, cx + 2, boxY + 20, dispReason, 0xFF05080E, 3);
    Graphics::RasterFont::drawStringCentered(fb, cx, boxY + 18, dispReason, stripeCol, 3);

    // Performance Medal Tier Calculation
    std::string medalTitle = "ROOKIE";
    uint32_t medalCol = Theme::MEDAL_ROOKIE;
    int tier = 0;

    if (m_distance >= 1200.0f) {
        medalTitle = "PLATINUM CHAMPION";
        medalCol = Theme::MEDAL_PLATINUM;
        tier = 4;
    } else if (m_distance >= 600.0f) {
        medalTitle = "GOLD MEDAL";
        medalCol = Theme::MEDAL_GOLD;
        tier = 3;
    } else if (m_distance >= 300.0f) {
        medalTitle = "SILVER MEDAL";
        medalCol = Theme::MEDAL_SILVER;
        tier = 2;
    } else if (m_distance >= 100.0f) {
        medalTitle = "BRONZE MEDAL";
        medalCol = Theme::MEDAL_BRONZE;
        tier = 1;
    }

    // Draw True Pixel-Art Medal Badge + Centered Tier Banner
    int medalCenterY = boxY + 66;
    int medalCenterX = cx - 106;
    UIComponents::drawMedalBadge(fb, medalCenterX, medalCenterY, tier, m_animTime);

    // Medal Tier Banner centered next to badge (Badge: cx-122..cx-90, Banner: cx-78..cx+122)
    int tierW = 200;
    int tierH = 22;
    int tierX = cx - 78;
    int tierY = medalCenterY - 11;
    UIComponents::drawArcadePanel(fb, tierX, tierY, tierW, tierH, 0xEE111A26, medalCol, 0, 0, false, true);
    Graphics::RasterFont::drawStringCentered(fb, tierX + tierW / 2, tierY + 5, medalTitle, medalCol, 1);

    // New Record Banner if beaten
    if (m_isNewRecord) {
        int recW = 260;
        int recH = 22;
        int recX = cx - recW / 2;
        int recY = boxY + 88;
        UIComponents::drawArcadePanel(fb, recX, recY, recW, recH, 0xFFD84315, Theme::GOLD, 0, 0, false, true);
        Graphics::RasterFont::drawStringCentered(fb, cx, recY + 5, "* NEW RECORD DISTANCE! *", Theme::TEXT_WHITE, 1);

        // Celebratory starburst glints flanking the record banner
        for (int s = 0; s < 6; ++s) {
            float sa = s * 1.047f + m_animTime * 3.0f;
            int sx1 = recX - 16 + static_cast<int>(std::cos(sa) * 8.0f);
            int sy1 = recY + 11 + static_cast<int>(std::sin(sa) * 8.0f);
            int sx2 = recX + recW + 16 + static_cast<int>(std::cos(-sa) * 8.0f);
            int sy2 = recY + 11 + static_cast<int>(std::sin(-sa) * 8.0f);
            fb.setPixelFast(sx1, sy1, (s % 2 == 0) ? Theme::GOLD : 0xFFFFFFFF);
            fb.setPixelFast(sx2, sy2, (s % 2 == 0) ? Theme::GOLD : 0xFFFFFFFF);
        }
    }

    // Stats Table Grid
    int tableY = boxY + (m_isNewRecord ? 116 : 106);
    int colLeft = boxX + 60;
    int colRight = boxX + boxW - 60;
    int rowW = colRight - colLeft;
    int rowGap = (m_height >= 700) ? 35 : 32;

    auto drawRow = [&](int y, const std::string& label, const std::string& value, uint32_t valCol, bool altBg) {
        if (altBg) {
            fb.fillRect(colLeft - 8, y - 2, rowW + 16, 26, 0x221E2C3D);
        }
        // Label
        Graphics::RasterFont::drawString(fb, colLeft, y + 2, label, Theme::TEXT_MUTED, 2);
        // Formatted Value
        int valW = Graphics::RasterFont::getTextWidth(value, 2);
        Graphics::RasterFont::drawString(fb, colRight - valW, y + 2, value, valCol, 2);
        // Divider line
        fb.drawLine(colLeft - 8, y + 26, colRight + 8, y + 26, 0xFF1C2738);
    };

    drawRow(tableY, "DISTANCE REACHED", UIComponents::formatNumber(static_cast<int64_t>(m_distance)) + " m", Theme::TEXT_WHITE, false);
    drawRow(tableY + rowGap, "COINS COLLECTED", "+$" + UIComponents::formatNumber(m_coins), Theme::GOLD, true);
    drawRow(tableY + rowGap * 2, "AERIAL FLIPS", UIComponents::formatNumber(m_flips) + " FLIPS", Theme::CYAN_UPGRADE, false);

    std::ostringstream ss;
    ss << std::fixed << std::setprecision(1) << m_airTime << " s";
    drawRow(tableY + rowGap * 3, "TOTAL AIR TIME", ss.str(), Theme::GREEN_GAS, true);

    if (!m_unlockedAchievements.empty()) {
        int achW = boxW - 100;
        int achH = 64;
        int achX = boxX + 50;
        int achY = boxY + (m_height >= 700 ? 276 : 254);
        UIComponents::drawArcadePanel(fb, achX, achY, achW, achH, 0xFF10263A, Theme::GOLD, Theme::GOLD, 2);
        Graphics::RasterFont::drawString(fb, achX + 12, achY + 7, "NEW ACHIEVEMENTS!", Theme::GOLD);

        int shown = std::min(2, static_cast<int>(m_unlockedAchievements.size()));
        for (int i = 0; i < shown; ++i) {
            std::string label = "* " + m_unlockedAchievements[i];
            Graphics::RasterFont::drawString(fb, achX + 12, achY + 22 + i * 14, label, Theme::TEXT_WHITE);
        }
        if (m_unlockedAchievements.size() > static_cast<size_t>(shown)) {
            std::string more = "+ " + std::to_string(m_unlockedAchievements.size() - shown) + " MORE";
            int moreW = Graphics::RasterFont::getTextWidth(more);
            Graphics::RasterFont::drawString(fb, achX + achW - moreW - 12, achY + 36, more, Theme::GOLD);
        }
    }

    // Action Buttons
    float pulseAlpha = (std::sin(m_animTime * 4.0f) * 0.5f + 0.5f);
    uint32_t pulseCol = UI::Theme::blend(0x0000E676, 0x6600E676, pulseAlpha);
    fb.drawRect(m_btnRetry.x() - 1, m_btnRetry.y() - 1, m_btnRetry.width() + 2, m_btnRetry.height() + 2, pulseCol);

    m_btnRetry.render(fb, 2);
    m_btnGarage.render(fb, 2);
    m_btnMenu.render(fb, 2);
}

} // namespace UI
