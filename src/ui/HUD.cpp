#include "HUD.h"
#include "RasterFont.h"
#include "UITheme.h"
#include "UIComponents.h"
#include "LocalizationManager.h"
#include <cmath>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <QPainter>
#include <QLinearGradient>
#include <QPen>

namespace UI {

HUD::HUD()
    : m_width(Theme::VIRTUAL_WIDTH)
    , m_height(Theme::VIRTUAL_HEIGHT)
    , m_animTime(0.0f)
    , m_fuelBar(16, 12, 210, 36)
    , m_speedometer(418, 478, 48, 0.0f, 140.0f, "SPEED", "KM/H", 0.75f)
    , m_tachometer(542, 478, 48, 0.0f, 8000.0f, "RPM", "x1000", 0.80f)
    , m_brakePedal(24, 445, 115, 80, "BRAKE", Theme::RED_BRAKE)
    , m_reversePedal(148, 445, 115, 80, "REVERSE", 0xFFFF6D00)
    , m_gasPedal(821, 445, 115, 80, "GAS", Theme::GREEN_GAS)
    , m_boostPedal(821, 385, 115, 54, "BOOST", 0xFF00E5FF)
    , m_tiltLeftButton(24, 385, 115, 54, "TILT L", 0xFF64B5F6)
    , m_tiltRightButton(148, 385, 115, 54, "TILT R", 0xFF64B5F6)
    , m_pauseButton(902, 12, 42, 36, "||", 0xFF2A3644)
    , m_distance(0.0f)
    , m_recordDistance(500.0f)
    , m_coins(0)
    , m_clearedCheckpoints(0)
    , m_totalCheckpoints(5)
    , m_nextCheckpointName("THE FOOTHILLS")
    , m_nextCheckpointDist(250.0f)
{
    m_brakePedal.setKeyHint("[S]");
    m_reversePedal.setKeyHint("[S]");
    m_gasPedal.setKeyHint("[W]");
    m_boostPedal.setKeyHint("SHIFT");
    m_tiltLeftButton.setKeyHint("[A]");
    m_tiltRightButton.setKeyHint("[D]");
    m_pauseButton.setKeyHint("ESC");
    setDimensions(m_width, m_height);
}

void HUD::setDimensions(int width, int height) {
    m_width = width;
    m_height = height;

    if (compactMode()) {
        m_fuelBar.setPosition(12, 10);
        m_fuelBar.setSize(190, 34);
        m_speedometer.setRadius(40);
        m_tachometer.setRadius(40);
        m_speedometer.setCenter(m_width / 2 - 52, m_height - 58);
        m_tachometer.setCenter(m_width / 2 + 52, m_height - 58);

        m_brakePedal.setPosition(12, m_height - 72);
        m_brakePedal.setSize(96, 64);
        m_reversePedal.setPosition(116, m_height - 72);
        m_reversePedal.setSize(96, 64);
        m_gasPedal.setPosition(m_width - 108, m_height - 72);
        m_gasPedal.setSize(96, 64);
        m_boostPedal.setPosition(m_width - 108, m_height - 130);
        m_boostPedal.setSize(96, 54);
        m_tiltLeftButton.setPosition(12, m_height - 130);
        m_tiltLeftButton.setSize(96, 54);
        m_tiltRightButton.setPosition(116, m_height - 130);
        m_tiltRightButton.setSize(96, 54);
        m_pauseButton.setPosition(m_width - 16 - 42, 12);
        m_pauseButton.setSize(42, 36);
        return;
    }

    m_speedometer.setRadius(48);
    m_tachometer.setRadius(48);
    m_fuelBar.setPosition(16, 12);
    m_speedometer.setCenter(m_width / 2 - 62, m_height - 62);
    m_tachometer.setCenter(m_width / 2 + 62, m_height - 62);

    m_brakePedal.setPosition(24, m_height - 95);
    m_brakePedal.setSize(115, 80);
    m_reversePedal.setPosition(148, m_height - 95);
    m_reversePedal.setSize(115, 80);
    m_gasPedal.setPosition(m_width - 139, m_height - 95);
    m_gasPedal.setSize(115, 80);
    m_boostPedal.setPosition(m_width - 139, m_height - 156);
    m_boostPedal.setSize(115, 54);
    m_tiltLeftButton.setPosition(24, m_height - 156);
    m_tiltLeftButton.setSize(115, 54);
    m_tiltRightButton.setPosition(148, m_height - 156);
    m_tiltRightButton.setSize(115, 54);
    m_pauseButton.setPosition(m_width - 16 - 42, 12);
    m_pauseButton.setSize(42, 36);
}

void HUD::setBrakeVirtualPressed(bool pressed) {
    m_brakePedal.setPressed(pressed);
}

void HUD::setReverseVirtualPressed(bool pressed) {
    m_reversePedal.setPressed(pressed);
}

void HUD::setGasVirtualPressed(bool pressed) {
    m_gasPedal.setPressed(pressed);
}

void HUD::setBoostVirtualPressed(bool pressed) {
    m_boostPedal.setPressed(pressed);
}

void HUD::setTiltVirtualPressed(bool left, bool right) {
    m_tiltLeftButton.setPressed(left);
    m_tiltRightButton.setPressed(right);
}

void HUD::addFloatingText(const std::string& text, float x, float y, uint32_t color) {
    FloatingText ft;
    ft.text = text;
    ft.x = x;
    ft.y = y;
    ft.life = 0.0f;
    ft.maxLife = 1.0f;
    ft.color = color;
    m_floatingTexts.push_back(ft);
}

void HUD::onMouseMove(int px, int py) {
    m_brakePedal.onMouseMove(px, py);
    m_reversePedal.onMouseMove(px, py);
    m_gasPedal.onMouseMove(px, py);
    m_boostPedal.onMouseMove(px, py);
    m_tiltLeftButton.onMouseMove(px, py);
    m_tiltRightButton.onMouseMove(px, py);
    m_pauseButton.onMouseMove(px, py);
}

bool HUD::onMouseDown(int px, int py) {
    if (m_pauseButton.onMouseDown(px, py)) return true;
    if (m_boostPedal.onMouseDown(px, py)) return true;
    if (m_tiltLeftButton.onMouseDown(px, py)) return true;
    if (m_tiltRightButton.onMouseDown(px, py)) return true;
    if (m_brakePedal.onMouseDown(px, py)) return true;
    if (m_reversePedal.onMouseDown(px, py)) return true;
    if (m_gasPedal.onMouseDown(px, py)) return true;
    return false;
}

void HUD::onMouseUp(int px, int py) {
    m_pauseButton.onMouseUp(px, py);
    m_brakePedal.onMouseUp(px, py);
    m_reversePedal.onMouseUp(px, py);
    m_gasPedal.onMouseUp(px, py);
    m_boostPedal.onMouseUp(px, py);
    m_tiltLeftButton.onMouseUp(px, py);
    m_tiltRightButton.onMouseUp(px, py);
}

void HUD::update(float dt) {
    m_animTime += dt;
    m_fuelBar.update(dt);
    m_speedometer.update(dt);
    m_tachometer.update(dt);
    m_stuntBanner.update(dt);

    // Update floating score texts
    for (size_t i = 0; i < m_floatingTexts.size(); ) {
        m_floatingTexts[i].life += dt;
        m_floatingTexts[i].y -= 38.0f * dt;
        if (m_floatingTexts[i].life >= m_floatingTexts[i].maxLife) {
            m_floatingTexts[i] = m_floatingTexts.back();
            m_floatingTexts.pop_back();
        } else {
            ++i;
        }
    }
}

static void drawArcadeRacingPedal(Graphics::Framebuffer& fb,
                                  int px, int py, int pw, int ph,
                                  const std::string& label,
                                  const std::string& keyHint,
                                  uint32_t themeCol,
                                  bool pressed,
                                  bool hovered,
                                  int pedalType) {
    if (pw <= 0 || ph <= 0) return;

    auto toQCol = [](uint32_t argb) {
        return QColor(static_cast<int>((argb >> 16) & 0xFF),
                      static_cast<int>((argb >> 8) & 0xFF),
                      static_cast<int>(argb & 0xFF),
                      static_cast<int>((argb >> 24) & 0xFF));
    };

    const int dy = pressed ? 3 : 0;
    const int x = px;
    const int y = py + dy;
    const QColor accent = toQCol(themeCol);
    const qreal radius = 10.0;

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        const QRectF body(x, y, pw, ph - dy * 0.4);

        // 1. Elevated drop shadow
        if (!pressed) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(4, 7, 13, 145));
            p.drawRoundedRect(body.translated(1.5, 3.0), radius, radius);
        }

        // 2. Active/hover neon halo
        if (pressed || hovered) {
            QColor glow = accent;
            glow.setAlpha(pressed ? 160 : 95);
            p.setPen(QPen(glow, pressed ? 3.0 : 2.0));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(body.adjusted(-1.5, -1.5, 1.5, 1.5), radius + 1.5, radius + 1.5);
        }

        // 3. Brushed titanium rounded pedal body
        QLinearGradient plateGrad(body.topLeft(), body.bottomLeft());
        if (pressed) {
            plateGrad.setColorAt(0.0, QColor(24, 34, 46, 245));
            plateGrad.setColorAt(1.0, QColor(36, 50, 66, 248));
        } else {
            plateGrad.setColorAt(0.0, hovered ? QColor(56, 74, 96, 245) : QColor(44, 58, 76, 242));
            plateGrad.setColorAt(1.0, QColor(20, 28, 38, 248));
        }
        p.setBrush(plateGrad);
        p.setPen(QPen(QColor(8, 12, 20, 240), 1.6));
        p.drawRoundedRect(body, radius, radius);

        // 4. Crisp glowing inner accent frame
        QColor rimCol = accent;
        rimCol.setAlpha(pressed ? 255 : 210);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(rimCol, 1.6));
        p.drawRoundedRect(body.adjusted(3.0, 3.0, -3.0, -3.0), radius - 2.5, radius - 2.5);

        // 5. Smooth rounded grip tread accents
        p.setPen(Qt::NoPen);
        if (pedalType == 0 || pedalType == 1) {
            QColor ribCol = (pedalType == 1) ? QColor(255, 135, 30, pressed ? 210 : 120)
                                             : QColor(12, 18, 26, 185);
            p.setBrush(ribCol);
            p.drawRoundedRect(QRectF(x + 14, y + ph - 18 - dy * 0.4, pw - 28, 4.0), 2.0, 2.0);
            p.drawRoundedRect(QRectF(x + 22, y + ph - 11 - dy * 0.4, pw - 44, 3.0), 1.5, 1.5);
        } else {
            QColor ribCol = QColor(12, 18, 26, 170);
            p.setBrush(ribCol);
            p.drawRoundedRect(QRectF(x + 11, y + 14, 4.0, ph - 28 - dy * 0.4), 2.0, 2.0);
            p.drawRoundedRect(QRectF(x + pw - 15, y + 14, 4.0, ph - 28 - dy * 0.4), 2.0, 2.0);
        }

        // 6. Clean rounded keycap badge in top-right corner
        if (!keyHint.empty()) {
            int kw = std::max(22, Graphics::RasterFont::getTextWidth(keyHint, 1) + 8);
            int kh = 13;
            int kx = x + pw - kw - 7;
            int ky = y + 6;
            p.setBrush(QColor(8, 13, 22, 232));
            p.setPen(QPen(accent, 1.1));
            p.drawRoundedRect(QRectF(kx, ky, kw, kh), 4.0, 4.0);
        }
    }

    int cx = x + pw / 2;
    int cy = y + (ph - Graphics::RasterFont::getTextHeight(2)) / 2 + 2;
    Graphics::RasterFont::drawStringCentered(fb, cx + 1, cy + 1, label, 0xCC05080E, 2);
    uint32_t textCol = hovered ? 0xFFFFFFFF : (pressed ? themeCol : 0xFFF2F6FA);
    Graphics::RasterFont::drawStringCentered(fb, cx, cy, label, textCol, 2);

    if (!keyHint.empty()) {
        int kw = std::max(22, Graphics::RasterFont::getTextWidth(keyHint, 1) + 8);
        int kx = x + pw - kw - 7;
        int ky = y + 6;
        Graphics::RasterFont::drawStringCentered(fb, kx + kw / 2, ky + 3, keyHint, UI::Theme::TEXT_WHITE, 1);
    }
}

void HUD::render(Graphics::Framebuffer& fb) {
    // 1. Top Left: Fuel Gauge Pod
    m_fuelBar.render(fb);

    // 1b. NOS Nitro Boost Reservoir Pod (Directly below Fuel Bar)
    {
        int nosX = 16;
        int nosY = 48;
        int nosW = 168;
        int nosH = 22;

        uint32_t borderCol = m_isBoosting ? 0xFFFFFFFF : 0xFF00E5FF;
        uint32_t bgCol = m_isBoosting ? 0xEE092036 : 0xDD090E18;
        UIComponents::drawArcadePanel(fb, nosX, nosY, nosW, nosH, bgCol, Theme::CARD_BORDER, borderCol, 1, false, true);

        // Label
        Graphics::RasterFont::drawString(fb, nosX + 8, nosY + 6, "NOS", 0xFF00E5FF, 1);

        // Segmented LED meter
        int meterX = nosX + 38;
        int meterY = nosY + 5;
        int meterW = nosW - 84;
        int meterH = nosH - 10;
        fb.fillRect(meterX, meterY, meterW, meterH, 0xFF101924);

        int totalSegments = 10;
        int activeSegments = static_cast<int>(std::round((m_nitro / 100.0f) * totalSegments));
        int segW = (meterW - (totalSegments - 1) * 2) / totalSegments;

        for (int s = 0; s < totalSegments; ++s) {
            int sx = meterX + s * (segW + 2);
            if (s < activeSegments) {
                uint32_t segCol = m_isBoosting ? 0xFFFFFFFF : (s > 7 ? 0xFF00E5FF : 0xFF00B0FF);
                fb.fillRect(sx, meterY + 1, segW, meterH - 2, segCol);
            } else {
                fb.fillRect(sx, meterY + 1, segW, meterH - 2, 0xFF1C2836);
            }
        }

        // Percentage Text
        std::string nitroStr = std::to_string(static_cast<int>(m_nitro)) + "%";
        Graphics::RasterFont::drawString(fb, nosX + nosW - 40, nosY + 6, nitroStr, Theme::TEXT_WHITE, 1);
    }

    // 2. Top Center: Unified Rally Stage Telemetry & Odometer Module
    const bool compact = compactMode();
    int distCardW = distanceCardWidth();
    int distCardH = distanceCardHeight();
    int distCardX = distanceCardX();
    int distCardY = distanceCardY();

    UIComponents::drawArcadePanel(fb, distCardX, distCardY, distCardW, distCardH, 0xEE090E18, Theme::CARD_BORDER, Theme::GOLD, 2, true, true);

    int distInt = static_cast<int>(m_distance);
    char distBuf[32];
    std::snprintf(distBuf, sizeof(distBuf), "%05dm", distInt);

    Graphics::RasterFont::drawString(fb, distCardX + 12, distCardY + 6, "DIST", Theme::TEXT_MUTED, 1);
    Graphics::RasterFont::drawString(fb, distCardX + 46, distCardY + 5, distBuf, Theme::TEXT_WHITE, 2);

    int spdInt = static_cast<int>(m_speedometer.currentValue());
    char spdBuf[32];
    std::snprintf(spdBuf, sizeof(spdBuf), "%3d KM/H", spdInt);
    int spdX = distCardX + (compact ? 170 : (distCardW >= 380 ? 165 : 138));
    Graphics::RasterFont::drawString(fb, spdX, distCardY + 7, spdBuf, Theme::CYAN_UPGRADE, 1);

    if (!compact) {
        int recInt = static_cast<int>(m_recordDistance);
        char recBuf[32];
        std::snprintf(recBuf, sizeof(recBuf), "REC %04dm", recInt);
        int recX = distCardX + (distCardW >= 380 ? 275 : 224);
        Graphics::RasterFont::drawString(fb, recX, distCardY + 7, recBuf, Theme::GOLD, 1);
    }

    // Mini Rally Stage Progress Track Line
    int trackX = distCardX + 12;
    int trackY = distCardY + 25;
    int trackW = distCardW - 36;
    fb.fillRect(trackX, trackY, trackW, 4, 0xFF192534);

    float trackProg = std::clamp(m_distance / 1750.0f, 0.0f, 1.0f);
    int fillW = static_cast<int>(trackProg * trackW);
    if (fillW > 0) {
        fb.fillRect(trackX, trackY, fillW, 4, Theme::CYAN_UPGRADE);
        fb.fillRect(trackX, trackY, fillW, 1, 0x88FFFFFF);
    }

    // 5 Checkpoint Pips along the track line
    const float cpDists[5] = {250.0f, 550.0f, 900.0f, 1300.0f, 1750.0f};
    for (int cp = 0; cp < 5; ++cp) {
        int cpPx = trackX + static_cast<int>((cpDists[cp] / 1750.0f) * trackW);
        uint32_t col = (m_clearedCheckpoints > cp) ? Theme::GOLD : 0xFF546E7A;
        fb.fillRect(cpPx - 1, trackY - 2, 3, 8, col);
    }
    // Indicator pip for car position
    fb.fillRect(trackX + fillW - 2, trackY - 3, 5, 10, Theme::GREEN_GAS);

    // Checkered Finish Line Flag Icon at end of track
    UIComponents::drawCheckeredFlag(fb, trackX + trackW + 4, trackY - 6, 12);

    // Integrated Subtitle Ribbon at bottom of telemetry card
    int tagY = distCardY + 34;
    if (!m_nextCheckpointName.empty() && m_distance < 1750.0f) {
        int remain = static_cast<int>(m_nextCheckpointDist - m_distance);
        std::string cpTag = "CP " + std::to_string(m_clearedCheckpoints + 1) + "/5: " +
                            std::to_string(std::max(0, remain)) + "m TO " + m_nextCheckpointName;
        Graphics::RasterFont::drawStringCentered(fb, distCardX + distCardW / 2, tagY + 2, cpTag, Theme::CYAN_UPGRADE, 1);
    } else if (m_clearedCheckpoints >= 5) {
        Graphics::RasterFont::drawStringCentered(fb, distCardX + distCardW / 2, tagY + 2, "* STAGE CLEARED - ENDLESS RUN *", Theme::GOLD, 1);
    }

    // 3. Top Right: Master Currency Pill
    int coinBoxW = 145;
    int coinBoxH = 36;
    int pauseW = 42;
    int pauseH = 36;
    int coinBoxX = m_width - 16 - pauseW - 8 - coinBoxW;
    int coinBoxY = 12;
    UIComponents::drawCoinBadge(fb, coinBoxX, coinBoxY, coinBoxW, coinBoxH, m_coins, m_animTime);

    // 4. Pause Button (perfectly aligned with coin pill)
    m_pauseButton.setPosition(m_width - 16 - pauseW, 12);
    m_pauseButton.setSize(pauseW, pauseH);
    m_pauseButton.render(fb, 2);

    // 5. Floating Text FX (Popups for collected coins and fuel)
    for (const auto& ft : m_floatingTexts) {
        int fx = static_cast<int>(ft.x);
        int fy = static_cast<int>(ft.y);
        Graphics::RasterFont::drawStringCentered(fb, fx + 1, fy + 1, ft.text, 0xFF05080E, 2);
        Graphics::RasterFont::drawStringCentered(fb, fx, fy, ft.text, ft.color, 2);
    }

    // 6. Bottom Center: Sculpted Cockpit Dual-Gauge Binnacle Contour
    // Low-profile carbon connector bridge between the two round instrument dials
    int bridgeW = 40;
    int bridgeH = 18;
    int bridgeX = m_width / 2 - bridgeW / 2;
    int bridgeY = (compact ? m_height - 58 : m_height - 62) - bridgeH / 2;
    fb.fillRect(bridgeX, bridgeY, bridgeW, bridgeH, 0xDD080E18);
    fb.fillRect(bridgeX, bridgeY, bridgeW, 2, 0xFF2A3A4E);
    fb.fillRect(bridgeX, bridgeY + bridgeH - 2, bridgeW, 2, 0xFF0B1422);

    m_speedometer.render(fb);
    m_tachometer.render(fb);

    // 7. Bottom Corners: Authentic Arcade Racing Pedals with Metallic Grip Textures & LED Halos
    bool isBn = Core::LocalizationManager::instance().isBengali();
    std::string brakeText = isBn ? "THAMO" : "BRAKE";
    std::string revText = isBn ? "PECHHONE" : "REVERSE";
    std::string gasText = isBn ? "CHALAO" : "GAS";

    drawArcadeRacingPedal(fb, m_brakePedal.x(), m_brakePedal.y(), m_brakePedal.width(), m_brakePedal.height(),
                          brakeText, compact ? "" : "[S]", Theme::RED_BRAKE,
                          m_brakePedal.isPressed(), m_brakePedal.isHovered(), 0);

    drawArcadeRacingPedal(fb, m_reversePedal.x(), m_reversePedal.y(), m_reversePedal.width(), m_reversePedal.height(),
                         revText, compact ? "" : "[S]", 0xFFFF6D00,
                         m_reversePedal.isPressed(), m_reversePedal.isHovered(), 1);

    drawArcadeRacingPedal(fb, m_gasPedal.x(), m_gasPedal.y(), m_gasPedal.width(), m_gasPedal.height(),
                          gasText, compact ? "" : "[W]", Theme::GREEN_GAS,
                          m_gasPedal.isPressed(), m_gasPedal.isHovered(), 2);

    // Boost Pedal (Mounted directly above the Gas Pedal)
    drawArcadeRacingPedal(fb, m_boostPedal.x(), m_boostPedal.y(), m_boostPedal.width(), m_boostPedal.height(),
                          "BOOST", compact ? "" : "SHIFT", 0xFF00E5FF,
                          m_boostPedal.isPressed() || m_isBoosting, m_boostPedal.isHovered(), 2);

    drawArcadeRacingPedal(fb, m_tiltLeftButton.x(), m_tiltLeftButton.y(), m_tiltLeftButton.width(), m_tiltLeftButton.height(),
                          "TILT L", compact ? "" : "[A]", 0xFF64B5F6,
                          m_tiltLeftButton.isPressed(), m_tiltLeftButton.isHovered(), 0);

    drawArcadeRacingPedal(fb, m_tiltRightButton.x(), m_tiltRightButton.y(), m_tiltRightButton.width(), m_tiltRightButton.height(),
                          "TILT R", compact ? "" : "[D]", 0xFF64B5F6,
                          m_tiltRightButton.isPressed(), m_tiltRightButton.isHovered(), 1);

    // 7b. In-Run Active Bounty Challenge Card (Top Right, underneath Coins/Pause)

    if (!m_bountyTitle.empty()) {
        int bW = compact ? 190 : 210;
        int bH = 34;
        int bX = m_width - 16 - bW;
        int bY = compact ? 126 : 54;

        UIComponents::drawArcadePanel(fb, bX, bY, bW, bH, 0xEE090E18, Theme::CARD_BORDER, Theme::GOLD, 1, false, true);
        Graphics::RasterFont::drawString(fb, bX + 8, bY + 4, "[BOUNTY]", Theme::GOLD, 1);
        std::string rewStr = "+" + std::to_string(m_bountyReward) + "C";
        Graphics::RasterFont::drawString(fb, bX + bW - Graphics::RasterFont::getTextWidth(rewStr, 1) - 8, bY + 4, rewStr, Theme::GOLD, 1);
        std::string fullDesc = m_bountyTitle + " (" + m_bountyProgress + ")";
        Graphics::RasterFont::drawString(fb, bX + 8, bY + 18, fullDesc, Theme::TEXT_WHITE, 1);
    }

    // 7c. Real-Time Surface Grip Badge (Placed above or below central telemetry)
    if (!m_surfaceName.empty()) {
        std::string surfBadge = "[SURFACE: " + m_surfaceName + "]";
        int sW = Graphics::RasterFont::getTextWidth(surfBadge, 1) + 16;
        int sX = (m_width - sW) / 2;
        int sY = distCardY + distCardH + (compact ? 2 : 4);
        UIComponents::drawArcadePanel(fb, sX, sY, sW, 16, 0xDD090E18, Theme::CARD_BORDER, m_surfaceColor, 0, false, true);
        Graphics::RasterFont::drawStringCentered(fb, m_width / 2, sY + 3, surfBadge, m_surfaceColor, 1);
    }

    // 7d. Dynamic Rollover / Neck-Snap Danger Alert
    if (m_rolloverWarning) {
        int warnW = 260;
        int warnH = 26;
        int warnX = (m_width - warnW) / 2;
        int warnY = distCardY + distCardH + 24;

        // Pulsing urgent amber-red flash
        uint32_t flashBg = ((static_cast<int>(m_animTime * 12.0f) % 2 == 0) ? 0xF0D50000 : 0xF0FF6D00);
        UIComponents::drawArcadePanel(fb, warnX, warnY, warnW, warnH, flashBg, 0xFFFFFFFF, 0xFFFFFFFF, 2, false, true);
        Graphics::RasterFont::drawStringCentered(fb, m_width / 2, warnY + 6, "! ROLLOVER HAZARD !", 0xFFFFFFFF, 2);
    }

    // 8. Stunt Notifications Banner (Top-Center floating)
    m_stuntBanner.render(fb);
}

} // namespace UI
