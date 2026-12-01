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
#include <QFont>
#include <QFontMetrics>

namespace UI {

namespace {

QFont makeArcadeFont(int pixelSize, bool bold = true, bool italic = false) {
    QFont f("DejaVu Sans");
    f.setStyleHint(QFont::SansSerif);
    f.setPixelSize(pixelSize);
    f.setBold(bold);
    f.setItalic(italic);
    return f;
}

QPainterPath makeChamferedRect(const QRectF& r, qreal c) {
    QPainterPath path;
    path.moveTo(r.left() + c, r.top());
    path.lineTo(r.right() - c, r.top());
    path.lineTo(r.right(), r.top() + c);
    path.lineTo(r.right(), r.bottom() - c);
    path.lineTo(r.right() - c, r.bottom());
    path.lineTo(r.left() + c, r.bottom());
    path.lineTo(r.left(), r.bottom() - c);
    path.lineTo(r.left(), r.top() + c);
    path.closeSubpath();
    return path;
}

void drawVectorCheckeredFlag(QPainter& p, qreal x, qreal y, qreal w, qreal h, bool waveRight = true) {
    p.save();
    p.setPen(QPen(QColor(220, 232, 245), 1.6, Qt::SolidLine, Qt::RoundCap));
    if (waveRight) {
        p.drawLine(QPointF(x, y), QPointF(x - 2.0, y + h + 4.0));
    } else {
        p.drawLine(QPointF(x + w, y), QPointF(x + w + 2.0, y + h + 4.0));
    }

    const int cols = 4;
    const int rows = 3;
    const qreal cw = w / cols;
    const qreal ch = h / rows;
    p.setPen(Qt::NoPen);
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            bool isWhite = ((r + c) % 2 == 0);
            qreal wave = std::sin((c / static_cast<qreal>(cols)) * 3.14159) * 1.4;
            qreal slant = (waveRight ? -0.18 : 0.18) * r * ch;
            QPolygonF cell;
            qreal x0 = x + c * cw + slant;
            qreal y0 = y + r * ch + wave;
            cell << QPointF(x0, y0)
                 << QPointF(x0 + cw + 0.3, y0)
                 << QPointF(x0 + cw + 0.3 + (waveRight ? -0.18 : 0.18) * ch, y0 + ch + 0.3)
                 << QPointF(x0 + (waveRight ? -0.18 : 0.18) * ch, y0 + ch + 0.3);
            p.setBrush(isWhite ? QColor(245, 248, 252) : QColor(18, 24, 34));
            p.drawPolygon(cell);
        }
    }
    p.restore();
}

void drawSlantedStatBar(QPainter& p, qreal x, qreal y, qreal w, qreal h,
                        int level, int maxLevel, const QColor& activeTop, const QColor& activeBot) {
    const int segs = 7;
    const qreal gap = 2.5;
    const qreal slant = 3.2;
    const qreal segW = (w - slant - (segs - 1) * gap) / segs;
    int filled = 0;
    if (level > 0 && maxLevel > 0) {
        filled = std::clamp(static_cast<int>(std::round(static_cast<float>(level) * segs / static_cast<float>(maxLevel))), 1, segs);
    }

    for (int i = 0; i < segs; ++i) {
        qreal sx = x + i * (segW + gap);
        QPolygonF quad;
        quad << QPointF(sx + slant, y)
             << QPointF(sx + slant + segW, y)
             << QPointF(sx + segW, y + h)
             << QPointF(sx, y + h);

        if (i < filled) {
            QLinearGradient g(sx, y, sx, y + h);
            g.setColorAt(0.0, activeTop);
            g.setColorAt(1.0, activeBot);
            p.setBrush(g);
            p.setPen(QPen(activeTop.lighter(130), 0.7));
            p.drawPolygon(quad);
        } else {
            p.setBrush(QColor(38, 50, 66, 220));
            p.setPen(QPen(QColor(68, 86, 108, 160), 0.7));
            p.drawPolygon(quad);
        }
    }
}

} // namespace

MainMenuScreen::MainMenuScreen()
    : m_width(Theme::VIRTUAL_WIDTH)
    , m_height(Theme::VIRTUAL_HEIGHT)
    , m_animTime(0.0f)
    , m_btnSolo(540, 138, 330, 38, "SOLO", Theme::GREEN_GAS)
    , m_btnMultiplayer(540, 182, 330, 38, "MULTIPLAYER", 0xFFFF5722)
    , m_btnUnlimited(540, 226, 330, 38, "UNLIMITED", Theme::CYAN_UPGRADE)
    , m_btnRamayana(540, 270, 330, 38, "RAMAYANA EVENT", 0xFFE65100)
    , m_btnAccount(14, 54, 88, 26, "PROFILE", 0xFF7C4DFF)
    , m_btnAchievements(108, 54, 88, 26, "AWARDS", 0xFF00E5FF)
    , m_btnSettings(202, 54, 92, 26, "SETTINGS", Theme::GOLD)
    , m_btnQuit(868, 52, 78, 26, "QUIT", 0xFF2A3A4E)
    , m_btnPrevVeh(110, 280, 36, 36, "<", 0xFF263238)
    , m_btnNextVeh(390, 280, 36, 36, ">", 0xFF263238)
{
    m_btnSolo.setKeyHint("ENTER");
    m_btnMultiplayer.setKeyHint("M");
    m_btnUnlimited.setKeyHint("U");
    m_btnRamayana.setKeyHint("L");
    m_btnAccount.setKeyHint("P");
    m_btnAchievements.setKeyHint("A");
    m_btnSettings.setKeyHint("O");
    m_btnQuit.setKeyHint("ESC");

    auto cycleVeh = [this](int delta) {
        int count = static_cast<int>(Physics::VehicleType::COUNT);
        m_previewVehicleIdx = (m_previewVehicleIdx + delta + count) % count;
        if (m_onPreviewChanged) m_onPreviewChanged(m_previewVehicleIdx);
    };
    m_btnPrevVeh.setOnClick([cycleVeh]() { cycleVeh(-1); });
    m_btnNextVeh.setOnClick([cycleVeh]() { cycleVeh(1); });

    setDimensions(m_width, m_height);
}

void MainMenuScreen::setPreviewVehicleIndex(int idx) {
    int count = static_cast<int>(Physics::VehicleType::COUNT);
    if (count > 0) {
        m_previewVehicleIdx = ((idx % count) + count) % count;
    }
}

void MainMenuScreen::setDimensions(int width, int height) {
    m_width = width;
    m_height = height;

    const bool hiRes = (width >= 1200 && height >= 700);
    const bool compact = (width <= 760);
    int btnW = hiRes ? 420 : 320;
    int btnX = width - btnW - (hiRes ? 30 : 24);
    int startY = hiRes ? 184 : (compact ? 126 : 138);
    int btnH = hiRes ? 48 : 38;
    int gap = hiRes ? 56 : (compact ? 40 : 44);

    m_btnSolo.setPosition(btnX, startY);
    m_btnSolo.setSize(btnW, btnH);

    m_btnMultiplayer.setPosition(btnX, startY + gap);
    m_btnMultiplayer.setSize(btnW, btnH);

    m_btnUnlimited.setPosition(btnX, startY + gap * 2);
    m_btnUnlimited.setSize(btnW, btnH);

    m_btnRamayana.setPosition(btnX, startY + gap * 3);
    m_btnRamayana.setSize(btnW, btnH);

    // Top-left utility pills below Pilot plaque
    int pillX = hiRes ? 20 : 14;
    int utilY = hiRes ? 66 : 54;
    int utilH = hiRes ? 30 : 25;
    int utilGap = hiRes ? 8 : 6;
    int w1 = hiRes ? 114 : 88;
    int w2 = hiRes ? 114 : 88;
    int w3 = hiRes ? 118 : 92;

    m_btnAccount.setPosition(pillX, utilY);
    m_btnAccount.setSize(w1, utilH);
    m_btnAchievements.setPosition(pillX + w1 + utilGap, utilY);
    m_btnAchievements.setSize(w2, utilH);
    m_btnSettings.setPosition(pillX + w1 + w2 + utilGap * 2, utilY);
    m_btnSettings.setSize(w3, utilH);

    // Compact Top-Right Quit pill below Coin plaque
    int quitW = hiRes ? 104 : 80;
    m_btnQuit.setPosition(width - quitW - (hiRes ? 20 : 14), utilY);
    m_btnQuit.setSize(quitW, utilH);

    // Showcase Carousel Arrows flanking the hero car on the left hill
    float hillBaseY = hiRes ? (m_height * 0.62f) : 332.0f;
    int vehX = compact ? 200 : (hiRes ? static_cast<int>(m_width * 0.285f) : 268);
    float hillY = std::sin(vehX * 0.009f + 0.9f) * 18.0f + hillBaseY;
    int arrowSz = hiRes ? 44 : (compact ? 32 : 34);
    int arrowY = static_cast<int>(hillY) - arrowSz - (hiRes ? 18 : (compact ? 34 : 14));
    int spread = hiRes ? 168 : (compact ? 96 : 130);

    m_btnPrevVeh.setPosition(vehX - spread - arrowSz, arrowY);
    m_btnPrevVeh.setSize(arrowSz, arrowSz);
    m_btnNextVeh.setPosition(vehX + spread, arrowY);
    m_btnNextVeh.setSize(arrowSz, arrowSz);

    m_vehHitW = spread * 2 - 12;
    m_vehHitH = hiRes ? 120 : 94;
    m_vehHitX = vehX - m_vehHitW / 2;
    m_vehHitY = static_cast<int>(hillY) - m_vehHitH + 14;

    const int footH = hiRes ? 38 : 30;
    const int footY = m_height - footH;
    const int statusCardH = hiRes ? 86 : 64;
    const int statusCardY = footY - statusCardH - (hiRes ? 14 : 10);
    m_cardHitX = hiRes ? 34 : 22;
    m_cardHitW = std::min(hiRes ? 660 : 500, btnX - m_cardHitX - (hiRes ? 44 : 28));
    m_cardHitY = compact ? 86 : statusCardY;
    m_cardHitH = statusCardH;
}

void MainMenuScreen::onMouseMove(int px, int py) {
    m_btnSolo.onMouseMove(px, py);
    m_btnMultiplayer.onMouseMove(px, py);
    m_btnUnlimited.onMouseMove(px, py);
    m_btnRamayana.onMouseMove(px, py);
    m_btnAccount.onMouseMove(px, py);
    m_btnAchievements.onMouseMove(px, py);
    m_btnSettings.onMouseMove(px, py);
    m_btnQuit.onMouseMove(px, py);
    m_btnPrevVeh.onMouseMove(px, py);
    m_btnNextVeh.onMouseMove(px, py);

    bool inVeh = (px >= m_vehHitX && px <= m_vehHitX + m_vehHitW &&
                  py >= m_vehHitY && py <= m_vehHitY + m_vehHitH);
    bool inCard = (px >= m_cardHitX && px <= m_cardHitX + m_cardHitW &&
                   py >= m_cardHitY && py <= m_cardHitY + m_cardHitH);
    m_showcaseHovered = (inVeh || inCard);
}

bool MainMenuScreen::onMouseDown(int px, int py) {
    if (m_btnSolo.onMouseDown(px, py)) return true;
    if (m_btnMultiplayer.onMouseDown(px, py)) return true;
    if (m_btnUnlimited.onMouseDown(px, py)) return true;
    if (m_btnRamayana.onMouseDown(px, py)) return true;
    if (m_btnAccount.onMouseDown(px, py)) return true;
    if (m_btnAchievements.onMouseDown(px, py)) return true;
    if (m_btnSettings.onMouseDown(px, py)) return true;
    if (m_btnQuit.onMouseDown(px, py)) return true;
    if (m_btnPrevVeh.onMouseDown(px, py)) return true;
    if (m_btnNextVeh.onMouseDown(px, py)) return true;

    bool inVeh = (px >= m_vehHitX && px <= m_vehHitX + m_vehHitW &&
                  py >= m_vehHitY && py <= m_vehHitY + m_vehHitH);
    bool inCard = (px >= m_cardHitX && px <= m_cardHitX + m_cardHitW &&
                   py >= m_cardHitY && py <= m_cardHitY + m_cardHitH);
    if (inVeh || inCard) {
        m_showcasePressed = true;
        return true;
    }
    return false;
}

void MainMenuScreen::onMouseUp(int px, int py) {
    m_btnSolo.onMouseUp(px, py);
    m_btnMultiplayer.onMouseUp(px, py);
    m_btnUnlimited.onMouseUp(px, py);
    m_btnRamayana.onMouseUp(px, py);
    m_btnAccount.onMouseUp(px, py);
    m_btnAchievements.onMouseUp(px, py);
    m_btnSettings.onMouseUp(px, py);
    m_btnQuit.onMouseUp(px, py);
    m_btnPrevVeh.onMouseUp(px, py);
    m_btnNextVeh.onMouseUp(px, py);

    if (m_showcasePressed) {
        m_showcasePressed = false;
        bool inVeh = (px >= m_vehHitX && px <= m_vehHitX + m_vehHitW &&
                      py >= m_vehHitY && py <= m_vehHitY + m_vehHitH);
        bool inCard = (px >= m_cardHitX && px <= m_cardHitX + m_cardHitW &&
                       py >= m_cardHitY && py <= m_cardHitY + m_cardHitH);
        if ((inVeh || inCard) && m_onOpenGarage) {
            m_onOpenGarage(m_previewVehicleIdx);
        }
    }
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
    const bool hiRes = (m_width >= 1200 && m_height >= 700);
    const bool compact = (m_width <= 760);

    // 1. Radiant Countryside Sky Gradient (Atmospheric daylight)
    fb.fillVerticalGradient(0, 0, m_width, m_height, 0xFF1565C0, 0xFF81D4FA);

    // 2. Smooth Antialiased Atmospheric Sun & Soft Drifting Clouds
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        const qreal sunX = hiRes ? 150.0 : 112.0;
        const qreal sunY = hiRes ? 132.0 : 96.0;
        const qreal sunR = hiRes ? 76.0 : 58.0;
        QRadialGradient sunGlow(sunX, sunY, sunR);
        sunGlow.setColorAt(0.0, QColor(255, 253, 215, 250));
        sunGlow.setColorAt(0.28, QColor(255, 238, 128, 220));
        sunGlow.setColorAt(0.55, QColor(255, 218, 105, 85));
        sunGlow.setColorAt(1.0, QColor(255, 218, 105, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(sunGlow);
        p.drawEllipse(QPointF(sunX, sunY), sunR, sunR);
    }

    auto drawPixelCloud = [&](int cx, int cy, int size) {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(175, 204, 228, 95));
        p.drawEllipse(QPointF(cx, cy + 4), size * 1.15, size * 0.60);
        p.drawEllipse(QPointF(cx + size * 0.85, cy + 6), size * 0.85, size * 0.48);
        p.drawEllipse(QPointF(cx - size * 0.85, cy + 6), size * 0.72, size * 0.44);

        QLinearGradient cGrad(cx, cy - size * 0.7, cx, cy + size * 0.6);
        cGrad.setColorAt(0.0, QColor(255, 255, 255, 240));
        cGrad.setColorAt(1.0, QColor(225, 240, 252, 215));
        p.setBrush(cGrad);
        p.drawEllipse(QPointF(cx, cy), size * 1.1, size * 0.64);
        p.drawEllipse(QPointF(cx + size * 0.8, cy + 3), size * 0.82, size * 0.50);
        p.drawEllipse(QPointF(cx - size * 0.8, cy + 4), size * 0.70, size * 0.44);
    };

    float cloud1X = std::fmod(m_animTime * 10.0f + 410.0f, static_cast<float>(m_width + 200)) - 100.0f;
    float cloud2X = std::fmod(m_animTime * 6.0f + 950.0f, static_cast<float>(m_width + 200)) - 100.0f;
    float cloud3X = std::fmod(m_animTime * 14.0f + 60.0f, static_cast<float>(m_width + 200)) - 100.0f;

    drawPixelCloud(static_cast<int>(cloud1X), hiRes ? 158 : 118, hiRes ? 28 : 22);
    drawPixelCloud(static_cast<int>(cloud2X), hiRes ? 92 : 70, hiRes ? 20 : 15);
    drawPixelCloud(static_cast<int>(cloud3X), hiRes ? 255 : 192, hiRes ? 22 : 16);

    // 4. Parallax Mountain Layers & Scenic Rolling Hills
    float peakBaseY = hiRes ? (m_height * 0.46f) : 250.0f;
    float foothillBaseY = hiRes ? (m_height * 0.54f) : 292.0f;
    float hillBaseY = hiRes ? (m_height * 0.62f) : 332.0f;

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

        // Layer 1: Distant Blue-Slate Alpine Ridge
        auto alpineFn = [&](float x) { return std::sin(x * 0.0045f + 0.5f) * 38.0f + peakBaseY; };
        QLinearGradient alpineGrad(0, peakBaseY - 40.0f, 0, m_height);
        alpineGrad.setColorAt(0.0, QColor(92, 130, 168));
        alpineGrad.setColorAt(0.45, QColor(68, 98, 128));
        alpineGrad.setColorAt(1.0, QColor(42, 60, 78));
        p.setPen(Qt::NoPen);
        p.setBrush(alpineGrad);
        p.drawPath(buildWavePath(alpineFn));

        // Layer 2: Sunlit Emerald Foothills
        auto midFn = [&](float x) { return std::sin(x * 0.007f + m_animTime * 0.08f) * 28.0f + foothillBaseY; };
        QLinearGradient midGrad(0, foothillBaseY - 30.0f, 0, m_height);
        midGrad.setColorAt(0.0, QColor(112, 198, 62));
        midGrad.setColorAt(0.40, QColor(64, 152, 52));
        midGrad.setColorAt(1.0, QColor(34, 92, 34));
        p.setBrush(midGrad);
        p.drawPath(buildWavePath(midFn));

        // Layer 3: Rich Foreground Dirt & Turf Crest
        auto fgFn = [&](float x) { return std::sin(x * 0.009f + 0.9f) * 18.0f + hillBaseY; };
        QLinearGradient soilGrad(0, hillBaseY - 20.0f, 0, m_height);
        soilGrad.setColorAt(0.0, QColor(138, 86, 52));
        soilGrad.setColorAt(0.45, QColor(102, 62, 38));
        soilGrad.setColorAt(1.0, QColor(66, 39, 24));
        p.setBrush(soilGrad);
        p.drawPath(buildWavePath(fgFn));

        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(46, 98, 30), 11.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(buildRidgeStroke(fgFn, 6.0f));
        p.setPen(QPen(QColor(110, 192, 54), 7.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(buildRidgeStroke(fgFn, 2.5f));
        p.setPen(QPen(QColor(186, 232, 112), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(buildRidgeStroke(fgFn, -0.5f));
    }

    // 5. ZONE A (LEFT): Hero Vehicle Showcase on Natural Hill Crest
    int vehX = compact ? 200 : (hiRes ? static_cast<int>(m_width * 0.285f) : 268);
    float hillY = std::sin(vehX * 0.009f + 0.9f) * 18.0f + hillBaseY;
    float idleBob = std::sin(m_animTime * 3.2f) * 1.4f;
    int vy = static_cast<int>(hillY - 25 + idleBob);

    // Soft tire ground contact shadows
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(22, 14, 8, 125));
        p.drawEllipse(QPointF(vehX, hillY + 4), 72.0, 9.0);
    }

    const auto previewVehicle = static_cast<Physics::VehicleType>(
        std::clamp(m_previewVehicleIdx, 0, static_cast<int>(Physics::VehicleType::COUNT) - 1));
    const bool previewUnlocked = profile.isVehicleUnlocked(previewVehicle);
    const bool previewActive = (previewVehicle == profile.selectedVehicle());

    Graphics::SpriteRenderer::renderGarageVehicle(fb, vehX, vy, idleBob, profile,
                                                  previewVehicle, profile.selectedDriver(),
                                                  /*drawLift=*/false);

    // Subtle idle exhaust puffs (combustion engines only)
    if (previewVehicle != Physics::VehicleType::ELECTRIC_OFFROADER) {
        float puffTimer = std::fmod(m_animTime * 2.2f, 1.0f);
        int pfx = vehX - 52 - static_cast<int>(puffTimer * 18.0f);
        int pfy = vy + 10 - static_cast<int>(puffTimer * 8.0f);
        uint32_t pA = static_cast<uint32_t>((1.0f - puffTimer) * 58.0f);
        fb.blendPixelFast(pfx, pfy, (pA << 24) | 0x00CFD8DC);
        fb.blendPixelFast(pfx + 1, pfy, ((pA / 2) << 24) | 0x00CFD8DC);
    }

    // 6. ZONE B (RIGHT): 3-Option Navigation Console & LVL Tab
    bool isBn = Core::LocalizationManager::instance().isBengali();
    m_btnSolo.setText(isBn ? "EKLA KHELO" : "SOLO");
    m_btnMultiplayer.setText(isBn ? "BANDHU DER SHATHE" : "MULTIPLAYER");
    m_btnUnlimited.setText(isBn ? "ASHIM POTH" : "UNLIMITED");
    m_btnAccount.setText(isBn ? "PROFILE" : "PROFILE");
    m_btnAchievements.setText(isBn ? "SOPHOLTA" : "AWARDS");
    m_btnSettings.setText(isBn ? "SETTINGS" : "SETTINGS");
    m_btnQuit.setText(isBn ? "BERIYE JAWA" : "QUIT");

    const int conX = m_btnSolo.x();
    const int conY = m_btnSolo.y() - 6;
    const int conW = m_btnSolo.width();
    const int conH = (m_btnRamayana.y() + m_btnRamayana.height()) - conY + 6;

    auto* activeAcc = Core::AccountManager::instance().activeAccount();
    int userLvl = activeAcc ? activeAcc->level : 1;

    RetroButton* navBtns[4] = {
        &m_btnSolo, &m_btnMultiplayer, &m_btnUnlimited, &m_btnRamayana
    };

    // Determine bottom card vertical alignment for the right fleet/progress card
    const int footH = hiRes ? 38 : 30;
    const int footY = m_height - footH;
    const int statusCardH = hiRes ? 86 : 64;
    const int statusCardY = footY - statusCardH - (hiRes ? 14 : 10);

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        // --- Vehicle Carousel Arrows (< / >) ---
        auto drawCarouselArrow = [&](const RetroButton& btn, bool rightArrow) {
            const qreal pressDy = btn.isPressed() ? 1.5 : 0.0;
            const QRectF ar(btn.x(), btn.y() + pressDy, btn.width(), btn.height());
            QLinearGradient bg(ar.topLeft(), ar.bottomLeft());
            bg.setColorAt(0.0, btn.isHovered() ? QColor(54, 78, 108, 240) : QColor(28, 42, 60, 225));
            bg.setColorAt(1.0, btn.isHovered() ? QColor(32, 48, 70, 245) : QColor(14, 22, 34, 235));
            p.setBrush(bg);
            p.setPen(QPen(btn.isHovered() ? QColor(255, 184, 32, 240) : QColor(124, 152, 184, 210), 1.6));
            p.drawRoundedRect(ar, 8.0, 8.0);

            const qreal acx = ar.center().x();
            const qreal acy = ar.center().y();
            const qreal s = hiRes ? 8.0 : 6.0;
            QPolygonF tri;
            if (rightArrow) {
                tri << QPointF(acx - s * 0.45, acy - s * 0.85)
                    << QPointF(acx + s * 0.65, acy)
                    << QPointF(acx - s * 0.45, acy + s * 0.85);
            } else {
                tri << QPointF(acx + s * 0.45, acy - s * 0.85)
                    << QPointF(acx - s * 0.65, acy)
                    << QPointF(acx + s * 0.45, acy + s * 0.85);
            }
            p.setPen(Qt::NoPen);
            p.setBrush(btn.isHovered() ? QColor(255, 206, 64) : QColor(232, 242, 252));
            p.drawPolygon(tri);
        };
        drawCarouselArrow(m_btnPrevVeh, false);
        drawCarouselArrow(m_btnNextVeh, true);

        // --- Top-Left Utility Pills (PROFILE, AWARDS, SETTINGS) & Top-Right QUIT Pill ---
        auto drawUtilPill = [&](const RetroButton& btn, const QColor& accentCol, int iconKind) {
            const qreal pressDy = btn.isPressed() ? 1.0 : 0.0;
            const QRectF r(btn.x(), btn.y() + pressDy, btn.width(), btn.height());
            QLinearGradient bg(r.topLeft(), r.bottomLeft());
            bg.setColorAt(0.0, btn.isHovered() ? QColor(44, 62, 86, 242) : QColor(24, 36, 52, 228));
            bg.setColorAt(1.0, btn.isHovered() ? QColor(22, 34, 48, 248) : QColor(12, 19, 30, 238));
            p.setBrush(bg);
            p.setPen(QPen(btn.isHovered() ? accentCol : QColor(96, 122, 152, 200), 1.4));
            p.drawRoundedRect(r, 6.0, 6.0);

            const qreal icx = r.left() + (hiRes ? 15.0 : 12.0);
            const qreal icy = r.center().y();
            p.save();
            p.setPen(QPen(accentCol, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            if (iconKind == 0) {
                p.setBrush(accentCol);
                p.setPen(Qt::NoPen);
                p.drawEllipse(QPointF(icx, icy - 2.2), 2.5, 2.5);
                p.drawChord(QRectF(icx - 4.8, icy + 0.4, 9.6, 7.6), 0, 180 * 16);
            } else if (iconKind == 1) {
                p.drawEllipse(QPointF(icx, icy - 1.2), 3.6, 3.6);
                p.drawLine(QPointF(icx - 1.8, icy + 2.2), QPointF(icx - 2.8, icy + 5.2));
                p.drawLine(QPointF(icx + 1.8, icy + 2.2), QPointF(icx + 2.8, icy + 5.2));
            } else if (iconKind == 2) {
                p.drawEllipse(QPointF(icx, icy), 3.4, 3.4);
                p.drawLine(QPointF(icx - 5.2, icy), QPointF(icx - 3.6, icy));
                p.drawLine(QPointF(icx + 3.6, icy), QPointF(icx + 5.2, icy));
                p.drawLine(QPointF(icx, icy - 5.2), QPointF(icx, icy - 3.6));
                p.drawLine(QPointF(icx, icy + 3.6), QPointF(icx, icy + 5.2));
            } else {
                p.drawArc(QRectF(icx - 4.0, icy - 4.0, 8.0, 8.0), 125 * 16, 290 * 16);
                p.drawLine(QPointF(icx, icy - 5.0), QPointF(icx, icy - 0.5));
            }
            p.restore();

            p.setFont(makeArcadeFont(hiRes ? 11 : 9, true, false));
            p.setPen(QColor(238, 245, 252));
            QRectF tr(r.left() + (hiRes ? 26.0 : 21.0), r.top(), r.width() - (hiRes ? 30.0 : 24.0), r.height());
            p.drawText(tr, Qt::AlignLeft | Qt::AlignVCenter, QString::fromStdString(btn.text()));
        };
        drawUtilPill(m_btnAccount, QColor(148, 128, 255), 0);
        drawUtilPill(m_btnAchievements, QColor(0, 229, 255), 1);
        drawUtilPill(m_btnSettings, QColor(255, 198, 36), 2);
        drawUtilPill(m_btnQuit, QColor(255, 112, 102), 3);

        // --- Vehicle Showcase Card (click opens Garage) ---
        const int cardX = m_cardHitX;
        const int cardW = m_cardHitW;
        const int cardH = m_cardHitH;
        const int cardY = m_cardHitY;
        const QRectF cardRect(cardX, cardY, cardW, cardH);

        // Drop shadow
        p.save();
        p.translate(0.0, 3.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(4, 8, 14, 150));
        p.drawPath(makeChamferedRect(cardRect, 9.0));
        p.restore();

        // Dark titanium gradient body + amber-orange metallic border (brightens on showcase hover)
        QPainterPath cardFrame = makeChamferedRect(cardRect, 9.0);
        QLinearGradient cardBg(cardRect.topLeft(), cardRect.bottomLeft());
        cardBg.setColorAt(0.0, m_showcaseHovered ? QColor(34, 52, 74, 248) : QColor(24, 37, 54, 242));
        cardBg.setColorAt(0.55, QColor(15, 24, 36, 246));
        cardBg.setColorAt(1.0, QColor(10, 16, 26, 250));
        p.setBrush(cardBg);
        p.setPen(QPen(m_showcaseHovered ? QColor(255, 206, 64, 255) : QColor(242, 152, 24, 235), m_showcaseHovered ? 2.2 : 1.8));
        p.drawPath(cardFrame);

        // Subtle inner rim highlight
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(110, 156, 200, 75), 1.0));
        p.drawPath(makeChamferedRect(cardRect.adjusted(2.0, 2.0, -2.0, -2.0), 7.5));

        // Slanted divider between vehicle info and performance stat bars
        const qreal divTopX = cardX + cardW * 0.43;
        const qreal divBotX = cardX + cardW * 0.39;
        p.setPen(QPen(QColor(58, 86, 118, 175), 1.4));
        p.drawLine(QPointF(divTopX, cardY + 7), QPointF(divBotX, cardY + cardH - 7));

        // Vehicle Name (bold italic amber-gold) & Tagline
        const std::string vName = Core::LocalizationManager::instance().getVehicleName(static_cast<int>(previewVehicle));
        const std::string vTag = Core::LocalizationManager::instance().getVehicleTagline(static_cast<int>(previewVehicle));
        const qreal textLeft = cardX + (hiRes ? 22.0 : 16.0);
        const qreal textW = (divBotX - textLeft) - 10.0;

        QFont nameFont = makeArcadeFont(hiRes ? 20 : 15, true, true);
        while (nameFont.pixelSize() > 11 && QFontMetrics(nameFont).horizontalAdvance(QString::fromStdString(vName)) > textW) {
            nameFont.setPixelSize(nameFont.pixelSize() - 1);
        }
        p.setFont(nameFont);
        QRectF nameRect(textLeft, cardY + (hiRes ? 9.0 : 6.0), textW, hiRes ? 26.0 : 20.0);
        p.setPen(QColor(5, 8, 14, 210));
        p.drawText(nameRect.translated(1.5, 1.5), Qt::AlignLeft | Qt::AlignVCenter, QString::fromStdString(vName));
        p.setPen(QColor(255, 178, 28));
        p.drawText(nameRect, Qt::AlignLeft | Qt::AlignVCenter, QString::fromStdString(vName));

        QFont tagFont = makeArcadeFont(hiRes ? 11 : 9, false, false);
        p.setFont(tagFont);
        QRectF tagRect(textLeft, cardY + (hiRes ? 36.0 : 26.0), textW, cardH - (hiRes ? 42.0 : 30.0));
        p.setPen(QColor(198, 212, 228));
        p.drawText(tagRect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, QString::fromStdString(vTag));

        // Status pill in upper-right corner of card (`ACTIVE RIG` / `GARAGE` / `LOCKED $COST`)
        const qreal badgeW = hiRes ? 116.0 : 94.0;
        const qreal badgeH = hiRes ? 20.0 : 16.0;
        const QRectF badgeRect(cardX + cardW - badgeW - (hiRes ? 16.0 : 12.0), cardY + (hiRes ? 8.0 : 5.0), badgeW, badgeH);
        QColor badgeBorder = previewUnlocked ? (previewActive ? QColor(74, 222, 128) : QColor(56, 214, 255)) : QColor(255, 179, 28);
        QColor badgeFill = previewUnlocked ? QColor(12, 48, 32, 225) : QColor(54, 28, 12, 225);
        p.setBrush(badgeFill);
        p.setPen(QPen(badgeBorder, 1.3));
        p.drawRoundedRect(badgeRect, 4.0, 4.0);
        p.setFont(makeArcadeFont(hiRes ? 10 : 8, true, false));
        p.setPen(badgeBorder);
        QString badgeText = previewUnlocked ? (previewActive ? "ACTIVE RIG" : "GARAGE")
                                            : QString("LOCKED $%1").arg(profile.getVehicleUnlockCost(previewVehicle));
        p.drawText(badgeRect, Qt::AlignCenter, badgeText);

        // 3 Slanted Performance Spec Bars (ENGINE amber, TIRES cyan, SUSPENSION green)
        const qreal barsLeft = divTopX + (hiRes ? 18.0 : 12.0);
        const qreal barsRight = cardX + cardW - (hiRes ? 20.0 : 14.0);
        const qreal barGap = hiRes ? 14.0 : 10.0;
        const qreal barW = (barsRight - barsLeft - 2.0 * barGap) / 3.0;
        const qreal labelY = cardY + (hiRes ? 30.0 : 22.0);
        const qreal barY = cardY + (hiRes ? 50.0 : 38.0);
        const qreal barH = hiRes ? 16.0 : 13.0;

        const int engLvl = profile.getUpgradeLevel(previewVehicle, Core::ProfileManager::UPGRADE_ENGINE);
        const int tireLvl = profile.getUpgradeLevel(previewVehicle, Core::ProfileManager::UPGRADE_TIRES);
        const int suspLvl = profile.getUpgradeLevel(previewVehicle, Core::ProfileManager::UPGRADE_SUSPENSION);

        QFont statFont = makeArcadeFont(hiRes ? 11 : 9, true, true);
        p.setFont(statFont);

        auto drawStatColumn = [&](int idx, const QString& lbl, int lvl, const QColor& cTop, const QColor& cBot) {
            qreal bx = barsLeft + idx * (barW + barGap);
            p.setPen(QColor(235, 244, 252));
            p.drawText(QRectF(bx, labelY, barW, 18.0), Qt::AlignLeft | Qt::AlignVCenter, lbl);
            drawSlantedStatBar(p, bx, barY, barW, barH, lvl, 15, cTop, cBot);
        };

        drawStatColumn(0, "ENGINE", engLvl, QColor(255, 198, 36), QColor(232, 128, 12));
        drawStatColumn(1, "TIRES", tireLvl, QColor(56, 226, 255), QColor(0, 156, 218));
        drawStatColumn(2, "SUSPENSION", suspLvl, QColor(118, 238, 64), QColor(42, 168, 36));

        // --- Right Navigation Console + Overlapping LVL Tab ---
        const qreal tabW = hiRes ? 94.0 : 76.0;
        const qreal tabH = hiRes ? 25.0 : 20.0;
        const QRectF lvlTab(conX + conW - tabW - 8.0, conY - tabH + 2.0, tabW, tabH);
        QPainterPath tabPath;
        tabPath.moveTo(lvlTab.left() + 10.0, lvlTab.top());
        tabPath.lineTo(lvlTab.right() - 8.0, lvlTab.top());
        tabPath.lineTo(lvlTab.right(), lvlTab.top() + 8.0);
        tabPath.lineTo(lvlTab.right(), lvlTab.bottom());
        tabPath.lineTo(lvlTab.left(), lvlTab.bottom());
        tabPath.closeSubpath();

        QLinearGradient tabBg(lvlTab.topLeft(), lvlTab.bottomLeft());
        tabBg.setColorAt(0.0, QColor(34, 48, 66, 248));
        tabBg.setColorAt(1.0, QColor(16, 24, 36, 250));
        p.setBrush(tabBg);
        p.setPen(QPen(QColor(246, 154, 24, 235), 1.6));
        p.drawPath(tabPath);

        p.setFont(makeArcadeFont(hiRes ? 13 : 10, true, false));
        p.setPen(QColor(255, 196, 48));
        p.drawText(lvlTab.adjusted(4, 0, -2, -1), Qt::AlignCenter, QString("LVL %1").arg(userLvl));

        // Console shadow + metallic rounded container
        const QRectF cr(conX, conY, conW, conH);
        p.save();
        p.translate(0.0, 3.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(4, 8, 16, 160));
        p.drawRoundedRect(cr, 9.0, 9.0);
        p.restore();

        QLinearGradient cbg(cr.topLeft(), cr.bottomLeft());
        cbg.setColorAt(0.0, QColor(30, 44, 62, 244));
        cbg.setColorAt(0.5, QColor(20, 31, 46, 246));
        cbg.setColorAt(1.0, QColor(13, 21, 33, 250));
        p.setBrush(cbg);
        p.setPen(QPen(QColor(88, 114, 144, 235), 1.8));
        p.drawRoundedRect(cr, 9.0, 9.0);

        // Subtle inner rim
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(150, 185, 220, 60), 1.0));
        p.drawRoundedRect(cr.adjusted(1.5, 1.5, -1.5, -1.5), 7.5, 7.5);

        // Render the 4 navigation mode rows (SOLO, MULTIPLAYER, UNLIMITED, RAMAYANA)
        for (int i = 0; i < 4; ++i) {
            RetroButton* b = navBtns[i];
            const bool isHero = (i == 0);
            const bool hov = b->isHovered();
            const bool prs = b->isPressed();
            const qreal bx = b->x();
            const qreal by = b->y();
            const qreal bw = b->width();
            const qreal bh = b->height();
            const QRectF rr(bx + 3.0, by + 1.0, bw - 6.0, bh - 2.0);

            if (isHero) {
                QLinearGradient g(rr.left(), rr.top(), rr.right(), rr.bottom());
                if (prs) {
                    g.setColorAt(0.0, QColor(18, 132, 46));
                    g.setColorAt(1.0, QColor(10, 86, 30));
                } else if (hov) {
                    g.setColorAt(0.0, QColor(58, 232, 88));
                    g.setColorAt(0.55, QColor(30, 188, 62));
                    g.setColorAt(1.0, QColor(16, 136, 44));
                } else {
                    g.setColorAt(0.0, QColor(42, 214, 72));
                    g.setColorAt(0.55, QColor(22, 168, 52));
                    g.setColorAt(1.0, QColor(12, 118, 38));
                }
                p.setBrush(g);
                p.setPen(QPen(QColor(178, 255, 178), 1.6));
                p.drawRoundedRect(rr, 6.0, 6.0);

                // Subtle diagonal glossy sheen bands across SOLO button
                p.save();
                QPainterPath heroClip;
                heroClip.addRoundedRect(rr, 6.0, 6.0);
                p.setClipPath(heroClip);
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(255, 255, 255, 32));
                QPolygonF sheen;
                sheen << QPointF(bx + bw * 0.62, by) << QPointF(bx + bw * 0.72, by)
                      << QPointF(bx + bw * 0.65, by + bh) << QPointF(bx + bw * 0.55, by + bh);
                p.drawPolygon(sheen);
                p.restore();

                // Orange triangular pointer on outside-left edge
                QPolygonF ptr;
                ptr << QPointF(bx - 10.0, by + bh * 0.5 - 7.0)
                    << QPointF(bx - 1.0, by + bh * 0.5)
                    << QPointF(bx - 10.0, by + bh * 0.5 + 7.0);
                p.setPen(QPen(QColor(255, 230, 160), 1.0));
                p.setBrush(QColor(255, 152, 16));
                p.drawPolygon(ptr);
            } else {
                QLinearGradient hg(rr.topLeft(), rr.bottomLeft());
                if (prs) {
                    hg.setColorAt(0.0, QColor(32, 52, 76, 240));
                    hg.setColorAt(1.0, QColor(20, 34, 52, 245));
                } else if (hov) {
                    hg.setColorAt(0.0, QColor(46, 70, 98, 238));
                    hg.setColorAt(1.0, QColor(28, 44, 66, 242));
                } else {
                    hg.setColorAt(0.0, QColor(28, 42, 60, 210));
                    hg.setColorAt(1.0, QColor(18, 28, 42, 220));
                }
                p.setBrush(hg);
                p.setPen(QPen(hov ? QColor(255, 179, 28, 220) : QColor(72, 98, 128, 170), 1.3));
                p.drawRoundedRect(rr, 6.0, 6.0);
            }

            // Crisp vector icon on left
            const qreal ix = bx + (hiRes ? 30.0 : 24.0);
            const qreal iy = by + bh * 0.5;
            p.save();
            p.setPen(QPen(QColor(238, 246, 255), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            if (i == 0) {
                drawVectorCheckeredFlag(p, ix - 7.0, iy - 6.0, 14.0, 10.0, true);
            } else if (i == 1) {
                // Multiplayer dual silhouettes
                p.setBrush(QColor(232, 240, 250));
                p.setPen(Qt::NoPen);
                p.drawEllipse(QPointF(ix - 3.5, iy - 3.2), 3.0, 3.0);
                p.drawChord(QRectF(ix - 8.5, iy, 10.0, 9.0), 0, 180 * 16);
                p.drawEllipse(QPointF(ix + 4.0, iy - 2.4), 2.5, 2.5);
                p.drawChord(QRectF(ix - 0.5, iy + 0.8, 8.6, 8.2), 0, 180 * 16);
            } else if (i == 2) {
                // Infinity / Endless Twin Peaks
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(56, 226, 255));
                QPolygonF mt;
                mt << QPointF(ix - 8.0, iy + 5.5) << QPointF(ix - 2.0, iy - 5.5)
                   << QPointF(ix + 1.5, iy + 1.2) << QPointF(ix + 4.5, iy - 3.2)
                   << QPointF(ix + 8.5, iy + 5.5);
                p.drawPolygon(mt);
            } else {
                // Ramayana Golden Crown / Bow Emblem
                p.setPen(QPen(QColor(255, 214, 0), 1.8));
                p.setBrush(QColor(255, 160, 0));
                p.drawArc(QRectF(ix - 7.0, iy - 6.0, 14.0, 12.0), -60 * 16, 120 * 16);
                p.drawLine(QPointF(ix - 6.0, iy), QPointF(ix + 7.0, iy));
                p.drawLine(QPointF(ix + 4.0, iy - 3.0), QPointF(ix + 7.5, iy));
                p.drawLine(QPointF(ix + 4.0, iy + 3.0), QPointF(ix + 7.5, iy));
            }
            p.restore();

            // Row title text
            QFont rowFont = makeArcadeFont(isHero ? (hiRes ? 19 : 15) : (hiRes ? 16 : 13), true, false);
            p.setFont(rowFont);
            const qreal textX = bx + (hiRes ? 54.0 : 44.0);
            const QRectF txtRect(textX, by, bw - (hiRes ? 130.0 : 106.0), bh);
            p.setPen(QColor(5, 8, 14, 195));
            p.drawText(txtRect.translated(1.0, 1.0), Qt::AlignLeft | Qt::AlignVCenter, QString::fromStdString(b->text()));
            p.setPen(isHero ? QColor(255, 255, 255) : QColor(234, 242, 252));
            p.drawText(txtRect, Qt::AlignLeft | Qt::AlignVCenter, QString::fromStdString(b->text()));

            // Right-aligned hotkey badge pill
            if (!b->keyHint().empty()) {
                QString keyQ = QString::fromStdString(b->keyHint());
                QFont keyFont = makeArcadeFont(hiRes ? 11 : 9, true, false);
                p.setFont(keyFont);
                QFontMetrics fm(keyFont);
                const qreal kw = std::max<qreal>(hiRes ? 30.0 : 24.0, fm.horizontalAdvance(keyQ) + (hiRes ? 16.0 : 12.0));
                const qreal kh = hiRes ? 22.0 : 18.0;
                const QRectF kr(bx + bw - kw - (hiRes ? 14.0 : 10.0), by + (bh - kh) * 0.5, kw, kh);

                p.setBrush(QColor(12, 19, 30, 235));
                p.setPen(QPen(QColor(246, 168, 36, isHero ? 255 : 215), 1.3));
                p.drawRoundedRect(kr, 4.0, 4.0);

                p.setPen(QColor(244, 248, 252));
                p.drawText(kr, Qt::AlignCenter, keyQ);
            }
        }

        // --- Bottom-Right Fleet & Progress Status Card ---
        int unlockedCount = 0;
        for (int v = 0; v < static_cast<int>(Physics::VehicleType::COUNT); ++v) {
            if (profile.isVehicleUnlocked(static_cast<Physics::VehicleType>(v))) unlockedCount++;
        }
        int cps = profile.getStageCheckpointProgress("countryside");

        const QRectF stRect(conX, statusCardY, conW, statusCardH);
        p.save();
        p.translate(0.0, 3.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(4, 8, 14, 150));
        p.drawPath(makeChamferedRect(stRect, 8.0));
        p.restore();

        QLinearGradient stBg(stRect.topLeft(), stRect.bottomLeft());
        stBg.setColorAt(0.0, QColor(24, 37, 54, 242));
        stBg.setColorAt(1.0, QColor(11, 18, 28, 250));
        p.setBrush(stBg);
        p.setPen(QPen(QColor(242, 152, 24, 235), 1.8));
        p.drawPath(makeChamferedRect(stRect, 8.0));

        // Horizontal divider inside status card
        const qreal midStY = stRect.center().y();
        p.setPen(QPen(QColor(62, 86, 114, 165), 1.0));
        p.drawLine(QPointF(conX + 14.0, midStY), QPointF(conX + conW - 14.0, midStY));

        // Row 1 icon: gold car silhouette
        const qreal r1Y = stRect.top() + stRect.height() * 0.27;
        const qreal icX = conX + (hiRes ? 24.0 : 18.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 188, 24));
        p.drawRoundedRect(QRectF(icX - 8.0, r1Y - 2.0, 18.0, 6.0), 2.0, 2.0);
        QPolygonF cab;
        cab << QPointF(icX - 4.5, r1Y - 2.0) << QPointF(icX - 2.0, r1Y - 6.0)
            << QPointF(icX + 5.0, r1Y - 6.0) << QPointF(icX + 7.5, r1Y - 2.0);
        p.drawPolygon(cab);
        p.setBrush(QColor(18, 24, 34));
        p.drawEllipse(QPointF(icX - 4.0, r1Y + 4.2), 2.6, 2.6);
        p.drawEllipse(QPointF(icX + 6.0, r1Y + 4.2), 2.6, 2.6);

        // Row 2 icon: checkered flag
        const qreal r2Y = stRect.top() + stRect.height() * 0.74;
        drawVectorCheckeredFlag(p, icX - 6.0, r2Y - 6.0, 14.0, 9.0, true);

        // Row 1 & Row 2 two-tone text
        QFont stFont = makeArcadeFont(hiRes ? 13 : 10, true, false);
        p.setFont(stFont);
        QFontMetrics stFm(stFont);
        const qreal stTextX = conX + (hiRes ? 48.0 : 38.0);

        const QString fleetPre = "FLEET: ";
        const QString fleetNum = QString("%1/%2 ").arg(unlockedCount)
                                     .arg(static_cast<int>(Physics::VehicleType::COUNT));
        const QString fleetPost = "VEHICLES UNLOCKED";
        p.setPen(QColor(235, 242, 250));
        p.drawText(QRectF(stTextX, stRect.top(), conW - 54.0, stRect.height() * 0.5), Qt::AlignLeft | Qt::AlignVCenter, fleetPre);
        qreal x1 = stTextX + stFm.horizontalAdvance(fleetPre);
        p.setPen(QColor(255, 192, 32));
        p.drawText(QRectF(x1, stRect.top(), conW - 54.0, stRect.height() * 0.5), Qt::AlignLeft | Qt::AlignVCenter, fleetNum);
        qreal x2 = x1 + stFm.horizontalAdvance(fleetNum);
        p.setPen(QColor(235, 242, 250));
        p.drawText(QRectF(x2, stRect.top(), conW - 54.0, stRect.height() * 0.5), Qt::AlignLeft | Qt::AlignVCenter, fleetPost);

        const QString progPre = "PROGRESS: ";
        const QString progVal = QString("CHECKPOINT %1/5 CLEARED").arg(cps);
        p.setPen(QColor(235, 242, 250));
        p.drawText(QRectF(stTextX, midStY, conW - 54.0, stRect.height() * 0.5), Qt::AlignLeft | Qt::AlignVCenter, progPre);
        qreal xp = stTextX + stFm.horizontalAdvance(progPre);
        p.setPen(QColor(255, 192, 32));
        p.drawText(QRectF(xp, midStY, conW - 54.0, stRect.height() * 0.5), Qt::AlignLeft | Qt::AlignVCenter, progVal);

        // 7. TOP BAR: Slanted Pilot Plaque + Trapezoid Title Marquee + Slanted Coin Plaque
        std::string pilotNameStr = profile.customDriverName();
        if (pilotNameStr.empty() && activeAcc && !activeAcc->username.empty()) {
            pilotNameStr = activeAcc->username;
        }
        if (pilotNameStr.empty()) {
            pilotNameStr = Physics::VehicleRegistry::getDriver(profile.selectedDriver()).name;
        }
        const qreal topY = hiRes ? 14.0 : (compact ? 6.0 : 10.0);
        const qreal pillH = hiRes ? 38.0 : (compact ? 30.0 : 31.0);
        const qreal pillW = hiRes ? 275.0 : (compact ? std::min<qreal>(168.0, m_width * 0.235) : 215.0);
        const qreal pillX = hiRes ? 20.0 : (compact ? 8.0 : 14.0);

        auto drawSlantedTopPlaque = [&](qreal px, qreal py, qreal pw, qreal ph) {
            const qreal sl = 10.0;
            QPainterPath path;
            path.moveTo(px + sl, py);
            path.lineTo(px + pw, py);
            path.lineTo(px + pw - sl, py + ph);
            path.lineTo(px, py + ph);
            path.closeSubpath();

            p.save();
            p.translate(0.0, 2.5);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(4, 8, 16, 130));
            p.drawPath(path);
            p.restore();

            QLinearGradient bg(px, py, px, py + ph);
            bg.setColorAt(0.0, QColor(32, 46, 66, 245));
            bg.setColorAt(1.0, QColor(12, 19, 30, 250));
            p.setBrush(bg);
            p.setPen(QPen(QColor(138, 162, 188, 225), 1.5));
            p.drawPath(path);

            // Bold orange diagonal accent slash along the right edge
            p.save();
            p.setClipPath(path);
            QPolygonF accent;
            accent << QPointF(px + pw - 11.0, py) << QPointF(px + pw, py)
                   << QPointF(px + pw - sl, py + ph) << QPointF(px + pw - sl - 11.0, py + ph);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(248, 138, 16));
            p.drawPolygon(accent);
            p.restore();
        };

        // Left: Pilot Plaque
        drawSlantedTopPlaque(pillX, topY, pillW, pillH);

        // Racing Helmet Vector Icon
        const qreal hx = pillX + (hiRes ? 30.0 : (compact ? 21.0 : 24.0));
        const qreal hy = topY + pillH * 0.5;
        const qreal hr = hiRes ? 11.0 : (compact ? 8.0 : 9.0);
        QRadialGradient helmGrad(hx - 3.0, hy - 3.0, hr * 1.3);
        helmGrad.setColorAt(0.0, QColor(255, 232, 92));
        helmGrad.setColorAt(0.6, QColor(246, 174, 18));
        helmGrad.setColorAt(1.0, QColor(196, 108, 0));
        p.setBrush(helmGrad);
        p.setPen(QPen(QColor(42, 24, 4), 1.2));
        p.drawEllipse(QPointF(hx, hy), hr, hr * 0.92);
        // Dark visor cutout
        p.setBrush(QColor(22, 32, 46));
        p.setPen(Qt::NoPen);
        QPolygonF visor;
        visor << QPointF(hx + 1.0, hy - 3.5) << QPointF(hx + hr, hy - 2.0)
              << QPointF(hx + hr - 1.5, hy + 3.2) << QPointF(hx + 1.5, hy + 2.5);
        p.drawPolygon(visor);

        QFont pilotFont = makeArcadeFont(hiRes ? 14 : (compact ? 9 : 11), true, false);
        QString drvTitle = QString("PILOT: %1").arg(QString::fromStdString(pilotNameStr)).toUpper();
        QRectF pilotRect(pillX + (hiRes ? 50.0 : (compact ? 34.0 : 40.0)), topY,
                         pillW - (hiRes ? 66.0 : (compact ? 42.0 : 54.0)), pillH);
        while (pilotFont.pixelSize() > 8 && QFontMetrics(pilotFont).horizontalAdvance(drvTitle) > pilotRect.width()) {
            pilotFont.setPixelSize(pilotFont.pixelSize() - 1);
        }
        p.setFont(pilotFont);
        p.setPen(QColor(5, 8, 14, 180));
        p.drawText(pilotRect.translated(1.0, 1.0), Qt::AlignLeft | Qt::AlignVCenter, drvTitle);
        p.setPen(QColor(242, 248, 255));
        p.drawText(pilotRect, Qt::AlignLeft | Qt::AlignVCenter, drvTitle);

        // Right: Coin Plaque
        const qreal coinW = hiRes ? 215.0 : (compact ? std::min<qreal>(160.0, m_width * 0.222) : 172.0);
        const qreal coinX = m_width - coinW - (hiRes ? 20.0 : (compact ? 8.0 : 14.0));
        drawSlantedTopPlaque(coinX, topY, coinW, pillH);

        // Gold '$' Coin Icon
        const qreal coinCx = coinX + (hiRes ? 30.0 : (compact ? 21.0 : 24.0));
        const qreal coinCy = topY + pillH * 0.5;
        const qreal coinR = hiRes ? 11.0 : 9.0;
        const qreal spin = std::max<qreal>(0.45, std::abs(std::cos(m_animTime * 2.4f)));
        QRadialGradient cg(coinCx - 3.0, coinCy - 3.0, coinR * 1.2);
        cg.setColorAt(0.0, QColor(255, 248, 178));
        cg.setColorAt(0.55, QColor(255, 192, 20));
        cg.setColorAt(1.0, QColor(204, 108, 0));
        p.setBrush(cg);
        p.setPen(QPen(QColor(120, 56, 0), 1.3));
        p.drawEllipse(QPointF(coinCx, coinCy), coinR * spin, coinR);
        if (spin > 0.55) {
            p.setFont(makeArcadeFont(hiRes ? 13 : 10, true, false));
            p.setPen(QColor(112, 54, 0));
            p.drawText(QRectF(coinCx - coinR, coinCy - coinR, coinR * 2.0, coinR * 2.0), Qt::AlignCenter, "$");
        }

        p.setFont(makeArcadeFont(hiRes ? 18 : (compact ? 12 : 14), true, false));
        QString coinStr = QString::fromStdString(UIComponents::formatNumber(profile.coins()));
        QRectF coinTxtRect(coinX + (hiRes ? 48.0 : (compact ? 33.0 : 38.0)), topY,
                           coinW - (hiRes ? 68.0 : (compact ? 40.0 : 54.0)), pillH);
        p.setPen(QColor(5, 8, 14, 190));
        p.drawText(coinTxtRect.translated(1.0, 1.0), Qt::AlignLeft | Qt::AlignVCenter, coinStr);
        p.setPen(QColor(255, 198, 36));
        p.drawText(coinTxtRect, Qt::AlignLeft | Qt::AlignVCenter, coinStr);

        // Center: Trapezoid Title Marquee Plaque
        const qreal cx = m_width * 0.5;
        const qreal marqW = hiRes ? 490.0
                                  : (compact ? std::max<qreal>(240.0, std::min<qreal>(344.0, m_width - pillW - coinW - 40.0))
                                             : 380.0);
        const qreal marqH = hiRes ? 56.0 : (compact ? 40.0 : 44.0);
        const qreal marqX = cx - marqW * 0.5;
        const qreal marqY = hiRes ? 8.0 : (compact ? 4.0 : 6.0);
        const qreal taper = hiRes ? 18.0 : (compact ? 11.0 : 14.0);

        QPainterPath trap;
        trap.moveTo(marqX, marqY);
        trap.lineTo(marqX + marqW, marqY);
        trap.lineTo(marqX + marqW - taper, marqY + marqH);
        trap.lineTo(marqX + taper, marqY + marqH);
        trap.closeSubpath();

        p.save();
        p.translate(0.0, 3.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(4, 8, 16, 155));
        p.drawPath(trap);
        p.restore();

        QLinearGradient marqBg(marqX, marqY, marqX, marqY + marqH);
        marqBg.setColorAt(0.0, QColor(34, 48, 68, 246));
        marqBg.setColorAt(0.5, QColor(19, 29, 44, 248));
        marqBg.setColorAt(1.0, QColor(11, 17, 27, 252));
        p.setBrush(marqBg);
        p.setPen(QPen(QColor(138, 164, 192, 235), 1.8));
        p.drawPath(trap);

        // Flanking checkered flags inside trapezoid
        drawVectorCheckeredFlag(p, marqX + (hiRes ? 30.0 : (compact ? 16.0 : 22.0)),
                                marqY + (hiRes ? 14.0 : (compact ? 8.0 : 10.0)),
                                hiRes ? 22.0 : (compact ? 14.0 : 17.0),
                                hiRes ? 15.0 : (compact ? 10.0 : 12.0), true);
        drawVectorCheckeredFlag(p, marqX + marqW - (hiRes ? 52.0 : (compact ? 30.0 : 39.0)),
                                marqY + (hiRes ? 14.0 : (compact ? 8.0 : 10.0)),
                                hiRes ? 22.0 : (compact ? 14.0 : 17.0),
                                hiRes ? 15.0 : (compact ? 10.0 : 12.0), false);

        // Two-tone bold italic title: "HILL CLIMB" (white) + "RACING" (gold)
        QFont titleFont = makeArcadeFont(hiRes ? 26 : (compact ? 17 : 20), true, true);
        p.setFont(titleFont);
        QFontMetrics tfm(titleFont);
        const QString part1 = isBn ? "PAHARI GARI " : "HILL CLIMB ";
        const QString part2 = "RACING";
        const qreal w1 = tfm.horizontalAdvance(part1);
        const qreal w2 = tfm.horizontalAdvance(part2);
        const qreal tx0 = cx - (w1 + w2) * 0.5;
        const qreal ty0 = marqY + (hiRes ? 4.0 : (compact ? 1.0 : 2.0));
        const qreal th0 = hiRes ? 32.0 : (compact ? 23.0 : 25.0);

        p.setPen(QColor(4, 8, 14, 220));
        p.drawText(QRectF(tx0 + 2.0, ty0 + 2.0, w1 + 8.0, th0), Qt::AlignLeft | Qt::AlignVCenter, part1);
        p.drawText(QRectF(tx0 + w1 + 2.0, ty0 + 2.0, w2 + 8.0, th0), Qt::AlignLeft | Qt::AlignVCenter, part2);

        p.setPen(QColor(246, 250, 255));
        p.drawText(QRectF(tx0, ty0, w1 + 8.0, th0), Qt::AlignLeft | Qt::AlignVCenter, part1);
        p.setPen(QColor(255, 178, 22));
        p.drawText(QRectF(tx0 + w1, ty0, w2 + 8.0, th0), Qt::AlignLeft | Qt::AlignVCenter, part2);

        // Subtitle with subtle horizontal flanking rules
        QFont subFont = makeArcadeFont(hiRes ? 11 : (compact ? 7 : 9), true, true);
        p.setFont(subFont);
        QFontMetrics sfm(subFont);
        const QString subStr = "RETRO ARCADE MOTORSPORT";
        const qreal sw = sfm.horizontalAdvance(subStr);
        const qreal subY = marqY + (hiRes ? 36.0 : (compact ? 25.0 : 28.0));
        p.setPen(QColor(138, 220, 255));
        p.drawText(QRectF(cx - sw * 0.5 - 6.0, subY, sw + 12.0, 15.0), Qt::AlignCenter, subStr);
        p.setPen(QPen(QColor(110, 168, 210, 175), 1.2));
        p.drawLine(QPointF(cx - sw * 0.5 - 26.0, subY + 7.5), QPointF(cx - sw * 0.5 - 8.0, subY + 7.5));
        p.drawLine(QPointF(cx + sw * 0.5 + 8.0, subY + 7.5), QPointF(cx + sw * 0.5 + 26.0, subY + 7.5));

        // 8. Bottom Footer Controls Hint Bar
        QLinearGradient fbg(0, footY, 0, m_height);
        fbg.setColorAt(0.0, QColor(20, 29, 42, 248));
        fbg.setColorAt(1.0, QColor(10, 15, 24, 255));
        p.setPen(Qt::NoPen);
        p.setBrush(fbg);
        p.drawRect(QRectF(0, footY, m_width, footH));
        p.setPen(QPen(QColor(72, 96, 126, 210), 1.2));
        p.drawLine(QPointF(0, footY), QPointF(m_width, footY));

        struct FooterHint { QString key; QString label; };
        const FooterHint hints[6] = {
            {"ENTER", "SOLO"},
            {"M", "MULTIPLAYER"},
            {"U", "UNLIMITED"},
            {"< / >", "VEHICLE"},
            {"F1", "DEV"},
            {"ESC", "QUIT"}
        };

        QFont fkFont = makeArcadeFont(hiRes ? 11 : 9, true, false);
        QFont flFont = makeArcadeFont(hiRes ? 12 : 10, true, false);
        QFontMetrics fkFm(fkFont);
        QFontMetrics flFm(flFont);
        const qreal itemSep = hiRes ? 34.0 : 22.0;

        qreal totalW = 0.0;
        qreal keyWidths[6];
        qreal lblWidths[6];
        for (int i = 0; i < 6; ++i) {
            keyWidths[i] = std::max<qreal>(hiRes ? 30.0 : 24.0, fkFm.horizontalAdvance(hints[i].key) + (hiRes ? 18.0 : 12.0));
            lblWidths[i] = flFm.horizontalAdvance(hints[i].label);
            totalW += keyWidths[i] + 8.0 + lblWidths[i];
            if (i < 5) totalW += itemSep;
        }

        qreal curX = (m_width - totalW) * 0.5;
        const qreal keyH = hiRes ? 22.0 : 18.0;
        const qreal keyY = footY + (footH - keyH) * 0.5;

        for (int i = 0; i < 6; ++i) {
            QRectF kr(curX, keyY, keyWidths[i], keyH);
            p.setBrush(QColor(16, 24, 36, 240));
            p.setPen(QPen(QColor(168, 186, 206, 210), 1.2));
            p.drawRoundedRect(kr, 4.0, 4.0);

            p.setFont(fkFont);
            p.setPen(QColor(242, 246, 252));
            p.drawText(kr, Qt::AlignCenter, hints[i].key);

            curX += keyWidths[i] + 8.0;
            p.setFont(flFont);
            p.setPen(QColor(255, 192, 28));
            p.drawText(QRectF(curX, footY, lblWidths[i] + 4.0, footH), Qt::AlignLeft | Qt::AlignVCenter, hints[i].label);

            curX += lblWidths[i];
            if (i < 5) {
                qreal divX = curX + itemSep * 0.5;
                p.setPen(QPen(QColor(92, 114, 140, 170), 1.1));
                p.drawLine(QPointF(divX, footY + 7.0), QPointF(divX, m_height - 7.0));
                curX += itemSep;
            }
        }
    }
}

} // namespace UI
