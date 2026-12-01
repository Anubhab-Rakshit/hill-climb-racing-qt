#include "MainMenuScreen.h"
#include "AccountManager.h"
#include "LocalizationManager.h"
#include "RasterFont.h"
#include "UITheme.h"
#include "UIComponents.h"
#include "Sprite.h"
#include "VehicleConfig.h"
#include <cmath>
#include <string>
#include <algorithm>
#include <QPainter>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QPainterPath>
#include <QPen>

namespace UI {

MainMenuScreen::MainMenuScreen()
    : m_width(Theme::VIRTUAL_WIDTH)
    , m_height(Theme::VIRTUAL_HEIGHT)
    , m_animTime(0.0f)
    , m_btnStart(540, 95, 340, 40, "START SOLO RACE", Theme::GREEN_GAS)
    , m_btnMultiplayer(540, 140, 340, 40, "LOCAL 2P RACE", 0xFFFF5722)
    , m_btnOnline(540, 185, 340, 40, "ONLINE MULTIPLAYER", 0xFF00BCD4)
    , m_btnGrandPrix(540, 230, 340, 40, "GRAND PRIX CHALLENGE", Theme::GOLD)
    , m_btnGarage(540, 230, 340, 38, "GARAGE & TUNING", 0xFFFFB300)
    , m_btnStages(540, 273, 340, 38, "STAGE SELECT", Theme::CYAN_UPGRADE)
    , m_btnAccount(540, 316, 340, 38, "RACER PROFILE & LEVEL", 0xFF7C4DFF)
    , m_btnAchievements(540, 359, 340, 38, "ACHIEVEMENTS", 0xFF00E5FF)
    , m_btnEvaluator(540, 402, 340, 38, "VIP EVALUATOR MODE", 0xFF00B0FF)
    , m_btnQuit(540, 445, 340, 34, "QUIT GAME", 0xFF2A3A4E)
{
    m_btnStart.setKeyHint("ENTER");
    m_btnMultiplayer.setKeyHint("M");
    m_btnOnline.setKeyHint("N");
    m_btnGrandPrix.setKeyHint("C");
    m_btnGarage.setKeyHint("G");
    m_btnStages.setKeyHint("S");
    m_btnAccount.setKeyHint("P");
    m_btnAchievements.setKeyHint("A");
    m_btnEvaluator.setKeyHint("E");
    m_btnQuit.setKeyHint("ESC");
    setDimensions(m_width, m_height);
}

void MainMenuScreen::setDimensions(int width, int height) {
    m_width = width;
    m_height = height;

    int btnW = (width >= 1200) ? 350 : 320;
    int btnX = width - btnW - (width >= 1200 ? 75 : 60);
    int startY = (height >= 700) ? 104 : 90;
    int btnH = (height >= 700) ? 37 : 30;
    int gap = (height >= 700) ? 41 : 33;

    m_btnStart.setPosition(btnX, startY);
    m_btnStart.setSize(btnW, btnH);

    m_btnMultiplayer.setPosition(btnX, startY + gap);
    m_btnMultiplayer.setSize(btnW, btnH);

    m_btnOnline.setPosition(btnX, startY + gap * 2);
    m_btnOnline.setSize(btnW, btnH);

    m_btnGrandPrix.setPosition(btnX, startY + gap * 3);
    m_btnGrandPrix.setSize(btnW, btnH);

    m_btnGarage.setPosition(btnX, startY + gap * 4);
    m_btnGarage.setSize(btnW, btnH);

    m_btnStages.setPosition(btnX, startY + gap * 5);
    m_btnStages.setSize(btnW, btnH);

    m_btnAccount.setPosition(btnX, startY + gap * 6);
    m_btnAccount.setSize(btnW, btnH);

    m_btnAchievements.setPosition(btnX, startY + gap * 7);
    m_btnAchievements.setSize(btnW, btnH);

    m_btnEvaluator.setPosition(btnX, startY + gap * 8);
    m_btnEvaluator.setSize(btnW, btnH);

    m_btnQuit.setPosition(btnX, startY + gap * 9);
    m_btnQuit.setSize(btnW, (height >= 700) ? 36 : 30);
}

void MainMenuScreen::onMouseMove(int px, int py) {
    m_btnStart.onMouseMove(px, py);
    m_btnMultiplayer.onMouseMove(px, py);
    m_btnOnline.onMouseMove(px, py);
    m_btnGrandPrix.onMouseMove(px, py);
    m_btnGarage.onMouseMove(px, py);
    m_btnStages.onMouseMove(px, py);
    m_btnAccount.onMouseMove(px, py);
    m_btnAchievements.onMouseMove(px, py);
    m_btnEvaluator.onMouseMove(px, py);
    m_btnQuit.onMouseMove(px, py);
}

bool MainMenuScreen::onMouseDown(int px, int py) {
    if (m_btnStart.onMouseDown(px, py)) return true;
    if (m_btnMultiplayer.onMouseDown(px, py)) return true;
    if (m_btnOnline.onMouseDown(px, py)) return true;
    if (m_btnGrandPrix.onMouseDown(px, py)) return true;
    if (m_btnGarage.onMouseDown(px, py)) return true;
    if (m_btnStages.onMouseDown(px, py)) return true;
    if (m_btnAccount.onMouseDown(px, py)) return true;
    if (m_btnAchievements.onMouseDown(px, py)) return true;
    if (m_btnEvaluator.onMouseDown(px, py)) return true;
    if (m_btnQuit.onMouseDown(px, py)) return true;
    return false;
}

void MainMenuScreen::onMouseUp(int px, int py) {
    m_btnStart.onMouseUp(px, py);
    m_btnMultiplayer.onMouseUp(px, py);
    m_btnOnline.onMouseUp(px, py);
    m_btnGrandPrix.onMouseUp(px, py);
    m_btnGarage.onMouseUp(px, py);
    m_btnStages.onMouseUp(px, py);
    m_btnAccount.onMouseUp(px, py);
    m_btnAchievements.onMouseUp(px, py);
    m_btnEvaluator.onMouseUp(px, py);
    m_btnQuit.onMouseUp(px, py);
}

void MainMenuScreen::update(float dt) {
    m_animTime += dt;
}

void MainMenuScreen::render(Graphics::Framebuffer& fb, int totalCoins) {
    Core::ProfileManager dummy;
    dummy.addCoins(totalCoins);
    render(fb, dummy);
}

void MainMenuScreen::render(Graphics::Framebuffer& fb, const Core::ProfileManager& profile) {
    // 1. Radiant Countryside Sky Gradient (Atmospheric daylight)
    fb.fillVerticalGradient(0, 0, m_width, m_height, 0xFF1976D2, 0xFF90CAF9);

    // 2. Smooth Antialiased Atmospheric Sun & Soft Drifting Clouds
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        const qreal sunX = 128.0;
        const qreal sunY = 76.0;
        QRadialGradient sunGlow(sunX, sunY, 78.0);
        sunGlow.setColorAt(0.0, QColor(255, 252, 224, 245));
        sunGlow.setColorAt(0.26, QColor(255, 238, 128, 210));
        sunGlow.setColorAt(0.55, QColor(255, 215, 95, 75));
        sunGlow.setColorAt(1.0, QColor(255, 215, 95, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(sunGlow);
        p.drawEllipse(QPointF(sunX, sunY), 78.0, 78.0);
    }

    auto drawPixelCloud = [&](int cx, int cy, int size) {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(180, 205, 226, 95));
        p.drawEllipse(QPointF(cx, cy + 4), size * 1.15, size * 0.65);
        p.drawEllipse(QPointF(cx + size * 0.85, cy + 6), size * 0.85, size * 0.52);
        p.drawEllipse(QPointF(cx - size * 0.85, cy + 6), size * 0.72, size * 0.48);

        QLinearGradient cGrad(cx, cy - size * 0.7, cx, cy + size * 0.6);
        cGrad.setColorAt(0.0, QColor(255, 255, 255, 235));
        cGrad.setColorAt(1.0, QColor(225, 238, 250, 210));
        p.setBrush(cGrad);
        p.drawEllipse(QPointF(cx, cy), size * 1.1, size * 0.68);
        p.drawEllipse(QPointF(cx + size * 0.8, cy + 3), size * 0.82, size * 0.54);
        p.drawEllipse(QPointF(cx - size * 0.8, cy + 4), size * 0.70, size * 0.48);
    };

    float cloud1X = std::fmod(m_animTime * 12.0f, static_cast<float>(m_width + 200)) - 100.0f;
    float cloud2X = std::fmod(m_animTime * 7.0f + 400.0f, static_cast<float>(m_width + 200)) - 100.0f;
    float cloud3X = std::fmod(m_animTime * 18.0f + 700.0f, static_cast<float>(m_width + 200)) - 100.0f;

    drawPixelCloud(static_cast<int>(cloud1X), 52, 24);
    drawPixelCloud(static_cast<int>(cloud2X), 112, 30);
    drawPixelCloud(static_cast<int>(cloud3X), 32, 18);

    // 4. Parallax Mountain Layers & Scenic Hills
    float peakBaseY = (m_height >= 700) ? (m_height * 0.52f) : 295.0f;
    float foothillBaseY = (m_height >= 700) ? (m_height * 0.62f) : 345.0f;
    float hillBaseY = (m_height >= 700) ? (m_height * 0.72f) : 395.0f;

    // Smooth antialiased multi-layer hills via QPainterPath (zero stair-stepping)
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        auto buildWavePath = [&](auto heightFn) {
            QPainterPath path;
            path.moveTo(0.0, m_height);
            for (int x = 0; x <= m_width; x += 6) {
                path.lineTo(static_cast<qreal>(x), static_cast<qreal>(heightFn(static_cast<float>(x))));
            }
            path.lineTo(m_width, static_cast<qreal>(heightFn(static_cast<float>(m_width))));
            path.lineTo(m_width, m_height);
            path.closeSubpath();
            return path;
        };

        auto buildRidgeStroke = [&](auto heightFn, float yOffset) {
            QPainterPath path;
            path.moveTo(0.0, static_cast<qreal>(heightFn(0.0f) + yOffset));
            for (int x = 6; x <= m_width; x += 6) {
                path.lineTo(static_cast<qreal>(x), static_cast<qreal>(heightFn(static_cast<float>(x)) + yOffset));
            }
            return path;
        };

        // Layer 1: Distant Alpine Peaks with aerial haze gradient
        auto alpineFn = [&](float x) { return std::sin(x * 0.005f + 0.5f) * 45.0f + peakBaseY; };
        QLinearGradient alpineGrad(0, peakBaseY - 45.0f, 0, m_height);
        alpineGrad.setColorAt(0.0, QColor(96, 125, 146));
        alpineGrad.setColorAt(0.45, QColor(69, 90, 100));
        alpineGrad.setColorAt(1.0, QColor(42, 56, 66));
        p.setPen(Qt::NoPen);
        p.setBrush(alpineGrad);
        p.drawPath(buildWavePath(alpineFn));

        // Layer 2: Mid-ground Emerald Foothills
        auto midFn = [&](float x) { return std::sin(x * 0.008f + m_animTime * 0.10f) * 32.0f + foothillBaseY; };
        QLinearGradient midGrad(0, foothillBaseY - 35.0f, 0, m_height);
        midGrad.setColorAt(0.0, QColor(67, 160, 71));
        midGrad.setColorAt(0.35, QColor(46, 125, 50));
        midGrad.setColorAt(1.0, QColor(27, 78, 32));
        p.setBrush(midGrad);
        p.drawPath(buildWavePath(midFn));

        // Layer 3: Foreground Soil + Smooth Lush Grass Ribbon
        auto fgFn = [&](float x) { return std::sin(x * 0.011f + 0.8f) * 26.0f + hillBaseY; };
        QLinearGradient soilGrad(0, hillBaseY - 25.0f, 0, m_height);
        soilGrad.setColorAt(0.0, QColor(121, 85, 72));
        soilGrad.setColorAt(0.55, QColor(93, 64, 55));
        soilGrad.setColorAt(1.0, QColor(58, 38, 32));
        p.setBrush(soilGrad);
        p.drawPath(buildWavePath(fgFn));

        // Soft dark root shadow + lush emerald turf + sunlit crest highlight
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(34, 92, 38), 11.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(buildRidgeStroke(fgFn, 7.0f));
        p.setPen(QPen(QColor(76, 175, 80), 8.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(buildRidgeStroke(fgFn, 3.0f));
        p.setPen(QPen(QColor(165, 214, 167), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(buildRidgeStroke(fgFn, 0.0f));
    }

    // 5. ZONE A (LEFT): Hero Vehicle Showcase on Scenic Plateau
    int vehX = (m_width >= 1200) ? static_cast<int>(m_width * 0.28f) : 265;
    float hillY = std::sin(vehX * 0.011f + 0.8f) * 26.0f + hillBaseY;
    float idleBob = std::sin(m_animTime * 3.5f) * 1.5f;
    int vy = static_cast<int>(hillY - 26 + idleBob);

    // High-tech illuminated showcase runner pad
    int padW = 220;
    int padH = 6;
    int padX = vehX - padW / 2;
    int padY = static_cast<int>(hillY + 6);
    fb.fillRect(padX, padY, padW, padH, 0xEE142232);
    fb.drawRect(padX, padY, padW, padH, 0xFF2A3D54);
    fb.fillRect(padX + 2, padY, padW - 4, 1, Theme::CYAN_UPGRADE);

    // Tire ground contact shadows
    fb.fillCircle(vehX - 35, static_cast<int>(hillY + 4), 16, 0x660B121C);
    fb.fillCircle(vehX + 35, static_cast<int>(hillY + 4), 16, 0x660B121C);

    // Render player's actual customized vehicle (drawLift = false for natural meadow stance)
    Graphics::SpriteRenderer::renderGarageVehicle(fb, vehX, vy, idleBob, profile,
                                                  profile.selectedVehicle(), profile.selectedDriver(),
                                                  /*drawLift=*/false);

    // Tailpipe idle exhaust puffs drifting in wind (combustion engines only)
    if (profile.selectedVehicle() != Physics::VehicleType::ELECTRIC_OFFROADER) {
        float puffTimer = std::fmod(m_animTime * 2.2f, 1.0f);
        int pfx = vehX - 52 - static_cast<int>(puffTimer * 18.0f);
        int pfy = vy + 10 - static_cast<int>(puffTimer * 8.0f);
        int pr = std::clamp(static_cast<int>(puffTimer * 3.5f) + 1, 1, 4);
        uint32_t pA = static_cast<uint32_t>((1.0f - puffTimer) * 60.0f);
        fb.blendPixelFast(pfx, pfy, (pA << 24) | 0x00B0BEC5);
        if (pr > 1) {
            fb.blendPixelFast(pfx + 1, pfy, ((pA / 2) << 24) | 0x00B0BEC5);
            fb.blendPixelFast(pfx, pfy - 1, ((pA / 2) << 24) | 0x00B0BEC5);
        }
    }

    // Telemetry Showcase Card directly beneath vehicle
    int cardW = (m_width >= 1200) ? 410 : 370;
    int cardH = 84;
    int cardX = vehX - cardW / 2;
    int cardY = static_cast<int>(hillY + 14);

    UIComponents::drawArcadePanel(fb, cardX, cardY, cardW, cardH, 0xF00B1422, Theme::CARD_BORDER, Theme::GOLD, 3, true, true);

    // Active Vehicle Title & Tagline
    std::string vName = Core::LocalizationManager::instance().getVehicleName(static_cast<int>(profile.selectedVehicle()));
    std::string vTag = Core::LocalizationManager::instance().getVehicleTagline(static_cast<int>(profile.selectedVehicle()));
    Graphics::RasterFont::drawString(fb, cardX + 14, cardY + 10, vName, Theme::GOLD, 2);
    // [ACTIVE RIG] Pill
    int tagW = 86;
    int tagX = cardX + cardW - tagW - 12;
    UIComponents::drawArcadePanel(fb, tagX, cardY + 8, tagW, 18, 0xFF143820, Theme::GREEN_GAS, 0, 0, false, true);
    Graphics::RasterFont::drawStringCentered(fb, tagX + tagW / 2, cardY + 12, "ACTIVE RIG", Theme::GREEN_GAS, 1);

    Graphics::RasterFont::drawString(fb, cardX + 14, cardY + 30, vTag, Theme::TEXT_MUTED, 1);

    // 3 Performance Spec Chips
    int chipY = cardY + 48;
    int chipGap = 8;
    int chipW = (cardW - 28 - 2 * chipGap) / 3;
    auto drawMiniStat = [&](int x, const std::string& label, int level, uint32_t barCol) {
        fb.fillRect(x, chipY, chipW, 26, 0xEE111A26);
        fb.drawRect(x, chipY, chipW, 26, 0xFF2A3A4E);
        Graphics::RasterFont::drawString(fb, x + 6, chipY + 3, label, Theme::TEXT_MUTED, 1);
        UIComponents::drawSegmentedBar(fb, x + 6, chipY + 15, chipW - 12, 7, level, 15, barCol);
    };

    int engLvl = profile.getUpgradeLevel(profile.selectedVehicle(), Core::ProfileManager::UPGRADE_ENGINE);
    int tireLvl = profile.getUpgradeLevel(profile.selectedVehicle(), Core::ProfileManager::UPGRADE_TIRES);
    int suspLvl = profile.getUpgradeLevel(profile.selectedVehicle(), Core::ProfileManager::UPGRADE_SUSPENSION);

    drawMiniStat(cardX + 14, "ENGINE", engLvl, Theme::GOLD);
    drawMiniStat(cardX + 14 + chipW + chipGap, "TIRES", tireLvl, Theme::CYAN_UPGRADE);
    drawMiniStat(cardX + 14 + (chipW + chipGap) * 2, "SUSPENSION", suspLvl, Theme::GREEN_GAS);

    // 6. ZONE B (RIGHT): Master Navigation Console & Career Ticker

    bool isBn = Core::LocalizationManager::instance().isBengali();
    m_btnStart.setText(isBn ? "KHELA SHURU" : "SOLO RACE");
    m_btnMultiplayer.setText(isBn ? "STHANIYA 2P LORAI" : "LOCAL 2P RACE");
    m_btnOnline.setText(isBn ? "ANLINE LORAI" : "ONLINE MULTIPLAYER");
    m_btnGrandPrix.setText(isBn ? "SERADER CHALLENGE" : "GRAND PRIX CHALLENGE");
    m_btnGarage.setText(isBn ? "GARIR KARKHANA" : "GARAGE & TUNING");
    m_btnStages.setText(isBn ? "POHTH BACHHO" : "STAGE SELECT");
    m_btnAccount.setText(isBn ? "PILOT PROFILE" : "RACER PROFILE & LEVEL");
    m_btnAchievements.setText(isBn ? "SOPHOLTA" : "ACHIEVEMENTS");
    m_btnEvaluator.setText(isBn ? "PROFESSOR BABUR PASS" : "VIP EVALUATOR MODE");
    m_btnQuit.setText(isBn ? "BERIYE JAWA" : "QUIT GAME");

    m_btnStart.render(fb, 2);
    m_btnMultiplayer.render(fb, 2);
    m_btnOnline.render(fb, 2);
    m_btnGrandPrix.render(fb, 2);
    m_btnGarage.render(fb, 2);
    m_btnStages.render(fb, 2);
    m_btnAccount.render(fb, 2);
    m_btnAchievements.render(fb, 2);
    m_btnEvaluator.render(fb, 2);
    m_btnQuit.render(fb, 2);

    // Active Racer Profile Badge (Clean 8px gap above navigation stack, clear of top-right Coin Badge)
    int profBadgeW = 196;
    int profBadgeX = m_btnStart.x();
    int profBadgeY = m_btnStart.y() - 36;
    auto* activeAcc = Core::AccountManager::instance().activeAccount();
    std::string userDisplay = activeAcc ? activeAcc->username : "GuestRacer";
    int userLvl = activeAcc ? activeAcc->level : 1;

    UIComponents::drawArcadePanel(fb, profBadgeX, profBadgeY, profBadgeW, 28, 0xDD0C1524, Theme::CARD_BORDER, Theme::GOLD, 2, false, true);
    fb.fillCircle(profBadgeX + 14, profBadgeY + 14, 5, Theme::GOLD);
    Graphics::RasterFont::drawString(fb, profBadgeX + 26, profBadgeY + 9, userDisplay, Theme::TEXT_WHITE, 1);
    std::string lvlStr = "LVL " + std::to_string(userLvl);
    Graphics::RasterFont::drawString(fb, profBadgeX + profBadgeW - 48, profBadgeY + 9, lvlStr, Theme::GOLD, 1);

    int btnX = m_btnStart.x();
    int tickY = m_btnQuit.y() + m_btnQuit.height() + (m_height >= 700 ? 12 : 8);
    int unlockedCount = 0;
    for (int v = 0; v < static_cast<int>(Physics::VehicleType::COUNT); ++v) {
        if (profile.isVehicleUnlocked(static_cast<Physics::VehicleType>(v))) unlockedCount++;
    }
    UIComponents::drawArcadePanel(fb, btnX, tickY, m_btnStart.width(), 42, 0xDD0D1624, Theme::CARD_BORDER, Theme::GOLD, 2, false, true);
    std::string collStr = "FLEET: " + std::to_string(unlockedCount) + "/10 VEHICLES UNLOCKED";
    Graphics::RasterFont::drawString(fb, btnX + 14, tickY + 8, collStr, Theme::GOLD, 1);

    // Checkpoints cleared
    int cps = profile.getStageCheckpointProgress("countryside");
    std::string cpStr = "PROGRESS: CHECKPOINT " + std::to_string(cps) + "/5 CLEARED";
    Graphics::RasterFont::drawString(fb, btnX + 14, tickY + 24, cpStr, Theme::GREEN_GAS, 1);

    // 7. TOP BAR: Driver Identity + Title Marquee + Master Coin Badge
    // Top-Left: Pilot Profile Pill
    const auto& drvCfg = Physics::VehicleRegistry::getDriver(profile.selectedDriver());
    int pillW = 210;
    int pillH = 34;
    int pillX = 24;
    int pillY = 14;
    UIComponents::drawArcadePanel(fb, pillX, pillY, pillW, pillH, 0xEE0B1422, Theme::CARD_BORDER, drvCfg.themeColor, 2, true, true);
    // Pilot helmet icon pip
    fb.fillCircle(pillX + 18, pillY + 17, 7, drvCfg.themeColor);
    fb.fillCircle(pillX + 18, pillY + 17, 4, 0xFFFFFFFF);
    std::string drvTitle = "PILOT: " + drvCfg.name;
    Graphics::RasterFont::drawString(fb, pillX + 34, pillY + 11, drvTitle, Theme::TEXT_WHITE, 1);

    // Top-Right: Master Currency Badge
    int coinBoxW = 155;
    int coinBoxH = 34;
    int coinBoxX = m_width - coinBoxW - 24;
    int coinBoxY = 14;
    UIComponents::drawCoinBadge(fb, coinBoxX, coinBoxY, coinBoxW, coinBoxH, profile.coins(), m_animTime);

    // Top-Center: Sleek, compact Arcade Title Badge
    int cx = m_width / 2;
    int marqueeW = 310;
    int marqueeH = 38;
    int marqueeX = cx - marqueeW / 2;
    int marqueeY = 12;

    UIComponents::drawArcadePanel(fb, marqueeX, marqueeY, marqueeW, marqueeH, 0xFA080E18, 0xFF37474F, Theme::GOLD, 2, true, true);

    // Chrome Rivets at 4 corners
    fb.fillCircle(marqueeX + 5, marqueeY + 5, 2, Theme::CHROME_MID);
    fb.fillCircle(marqueeX + marqueeW - 6, marqueeY + 5, 2, Theme::CHROME_MID);
    fb.fillCircle(marqueeX + 5, marqueeY + marqueeH - 6, 2, Theme::CHROME_MID);
    fb.fillCircle(marqueeX + marqueeW - 6, marqueeY + marqueeH - 6, 2, Theme::CHROME_MID);

    isBn = Core::LocalizationManager::instance().isBengali();
    std::string mainTitle = isBn ? "PAHARI GARI RACING" : "HILL CLIMB RACING";
    std::string subTitle = isBn ? "* BANGLA EDITION *" : "* RETRO ARCADE MOTORSPORT *";

    // Dual 3D Drop Shadow & Crisp Typography
    Graphics::RasterFont::drawStringCentered(fb, cx + 1, marqueeY + 7, mainTitle, 0xFF05080E, 2);
    Graphics::RasterFont::drawStringCentered(fb, cx, marqueeY + 6, mainTitle, Theme::GOLD, 2);
    Graphics::RasterFont::drawStringCentered(fb, cx, marqueeY + 23, subTitle, Theme::CYAN_UPGRADE, 1);

    // Dynamic diagonal specular gleam across title marquee
    float gleamFrac = std::fmod(m_animTime * 0.70f, 3.2f);
    if (gleamFrac < 1.0f) {
        int gleamX = marqueeX + static_cast<int>(gleamFrac * (marqueeW + 40)) - 20;
        for (int gy = marqueeY + 3; gy < marqueeY + marqueeH - 3; ++gy) {
            int gx = gleamX - (gy - marqueeY) / 2;
            if (gx >= marqueeX + 3 && gx < marqueeX + marqueeW - 3) {
                fb.blendPixelFast(gx, gy, 0x44FFFFFF);
                fb.blendPixelFast(gx + 1, gy, 0x77FFFFFF);
                fb.blendPixelFast(gx + 2, gy, 0x44FFFFFF);
            }
        }
    }

    // 8. Footer Controls Hint Bar with 3D Keycaps
    int footH = 28;
    int footY = m_height - footH;
    fb.fillRect(0, footY, m_width, footH, 0xEE090E18);
    fb.drawLine(0, footY, m_width, footY, 0xFF1E2B3E);

    int totalFooterW = 790;
    int startKx = (m_width - totalFooterW) / 2;
    int ky = footY + 6;

    // ENTER: SOLO
    UIComponents::drawKeycap(fb, startKx, ky, "ENTER");
    Graphics::RasterFont::drawString(fb, startKx + 46, ky + 4, "SOLO", Theme::GREEN_GAS, 1);

    // M: LOCAL 2P RACE
    int mKx = startKx + 95;
    UIComponents::drawKeycap(fb, mKx, ky, "M");
    Graphics::RasterFont::drawString(fb, mKx + 22, ky + 4, "2P", 0xFFFF9100, 1);

    // N: ONLINE MULTIPLAYER
    int nKx = mKx + 70;
    UIComponents::drawKeycap(fb, nKx, ky, "N");
    Graphics::RasterFont::drawString(fb, nKx + 22, ky + 4, "ONLINE", Theme::CYAN_UPGRADE, 1);

    // P1: WASD
    int p1Kx = nKx + 95;
    Graphics::RasterFont::drawString(fb, p1Kx, ky + 4, "P1:", Theme::TEXT_MUTED, 1);
    UIComponents::drawKeycap(fb, p1Kx + 26, ky, "W");
    UIComponents::drawKeycap(fb, p1Kx + 46, ky, "A");
    UIComponents::drawKeycap(fb, p1Kx + 64, ky, "S");
    UIComponents::drawKeycap(fb, p1Kx + 82, ky, "D");

    // P2: ARROWS
    int p2Kx = p1Kx + 115;
    Graphics::RasterFont::drawString(fb, p2Kx, ky + 4, "P2:", Theme::TEXT_MUTED, 1);
    UIComponents::drawKeycap(fb, p2Kx + 26, ky, "UP");
    UIComponents::drawKeycap(fb, p2Kx + 50, ky, "DN");
    UIComponents::drawKeycap(fb, p2Kx + 72, ky, "LT");
    UIComponents::drawKeycap(fb, p2Kx + 94, ky, "RT");

    // G: GARAGE
    int gKx = p2Kx + 130;
    UIComponents::drawKeycap(fb, gKx, ky, "G");
    Graphics::RasterFont::drawString(fb, gKx + 20, ky + 4, "GARAGE", Theme::TEXT_MUTED, 1);

    // S: STAGES
    int sKx = gKx + 90;
    UIComponents::drawKeycap(fb, sKx, ky, "S");
    Graphics::RasterFont::drawString(fb, sKx + 20, ky + 4, "STAGES", Theme::TEXT_MUTED, 1);

    // ESC: QUIT
    int escKx = sKx + 90;
    UIComponents::drawKeycap(fb, escKx, ky, "ESC");
    Graphics::RasterFont::drawString(fb, escKx + 36, ky + 4, "QUIT", Theme::TEXT_MUTED, 1);
}

} // namespace UI
