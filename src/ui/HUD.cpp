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
#include <QPainterPath>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QPen>
#include <QFont>
#include <QFontMetrics>

namespace UI {

HUD::HUD()
    : m_width(Theme::VIRTUAL_WIDTH)
    , m_height(Theme::VIRTUAL_HEIGHT)
    , m_animTime(0.0f)
    , m_fuelBar(16, 12, 210, 36)
    , m_speedometer(422, 486, 48, 0.0f, 180.0f, "SPEED", "KM/H", 0.78f)
    , m_tachometer(538, 486, 48, 0.0f, 8000.0f, "RPM", "x1000", 0.8125f)
    , m_brakePedal(24, 458, 136, 70, "BRAKE", Theme::RED_BRAKE)
    , m_reversePedal(176, 458, 136, 70, "REVERSE", Theme::RED_BRAKE)
    , m_gasPedal(708, 492, 226, 38, "GAS", Theme::GREEN_GAS)
    , m_boostPedal(744, 454, 190, 34, "BOOST", 0xFF00B8FF)
    , m_pauseButton(902, 12, 42, 36, "||", 0xFF2A3644)
    , m_distance(0.0f)
    , m_recordDistance(500.0f)
    , m_coins(0)
    , m_clearedCheckpoints(0)
    , m_totalCheckpoints(5)
    , m_nextCheckpointName("THE FOOTHILLS")
    , m_nextCheckpointDist(250.0f)
{
#ifndef Q_OS_ANDROID
    m_brakePedal.setKeyHint("[A]");
    m_reversePedal.setKeyHint("[S]");
    m_gasPedal.setKeyHint("[D]");
    m_boostPedal.setKeyHint("SHIFT");
    m_pauseButton.setKeyHint("ESC");
#endif
    setDimensions(m_width, m_height);
}

void HUD::setDimensions(int width, int height) {
    m_width = width;
    m_height = height;

    const bool hiRes = (width >= 1200 && height >= 700);
    const int gaugeCenterY = m_height - (hiRes ? 58 : 54);
    const int gaugeOffset = hiRes ? 64 : 58;

    m_fuelBar.setPosition(16, 12);
    m_speedometer.setCenter(m_width / 2 - gaugeOffset, gaugeCenterY);
    m_tachometer.setCenter(m_width / 2 + gaugeOffset, gaugeCenterY);

    const int leftW = hiRes ? 168 : 136;
    const int leftH = hiRes ? 78 : 68;
    const int leftY = m_height - leftH - (hiRes ? 14 : 12);
    const int leftMargin = hiRes ? 30 : 22;
    const int leftGap = hiRes ? 18 : 14;

    m_brakePedal.setPosition(leftMargin, leftY);
    m_brakePedal.setSize(leftW, leftH);

    m_reversePedal.setPosition(leftMargin + leftW + leftGap, leftY);
    m_reversePedal.setSize(leftW, leftH);

    const int rightMargin = hiRes ? 28 : 22;
    const int boostW = hiRes ? 230 : 186;
    const int boostH = hiRes ? 38 : 32;
    const int gasW = hiRes ? 276 : 222;
    const int gasH = hiRes ? 44 : 38;
    const int gasY = m_height - gasH - (hiRes ? 12 : 10);
    const int boostY = gasY - boostH - (hiRes ? 8 : 6);

    m_boostPedal.setPosition(m_width - rightMargin - boostW, boostY);
    m_boostPedal.setSize(boostW, boostH);

    m_gasPedal.setPosition(m_width - rightMargin - gasW, gasY);
    m_gasPedal.setSize(gasW, gasH);

    m_pauseButton.setPosition(m_width - 16 - 40, 12);
    m_pauseButton.setSize(40, 36);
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
    m_pauseButton.onMouseMove(px, py);
}

bool HUD::onMouseDown(int px, int py) {
    if (m_pauseButton.onMouseDown(px, py)) return true;
    if (m_boostPedal.onMouseDown(px, py)) return true;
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

    const qreal dy = pressed ? 2.5 : 0.0;
    const qreal x = px;
    const qreal y = py + dy;
    const qreal w = pw;
    const qreal h = ph - dy * 0.35;
    const QColor accent = toQCol(themeCol);

    QPainter p(&fb.getImage());
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    // Build sculpted pedal silhouette:
    // - Left pedals (BRAKE=0, REVERSE=1): sleek slightly trapezoidal brushed-metal pad
    // - Right pedals (GAS=2, BOOST=3): dynamic forward-slanted parallelogram pad
    QPainterPath body;
    const qreal r = 8.0;
    if (pedalType >= 2) {
        const qreal slant = (pedalType == 2) ? 14.0 : 11.0;
        body.moveTo(x + slant + r, y);
        body.lineTo(x + w - r, y);
        body.quadTo(x + w, y, x + w - 2.0, y + r);
        body.lineTo(x + w - slant + 2.0, y + h - r);
        body.quadTo(x + w - slant, y + h, x + w - slant - r, y + h);
        body.lineTo(x + r, y + h);
        body.quadTo(x, y + h, x + 2.0, y + h - r);
        body.lineTo(x + slant - 2.0, y + r);
        body.quadTo(x + slant, y, x + slant + r, y);
        body.closeSubpath();
    } else {
        const qreal topInset = 5.0;
        body.moveTo(x + topInset + r, y);
        body.lineTo(x + w - topInset - r, y);
        body.quadTo(x + w - topInset, y, x + w - topInset + 1.5, y + r);
        body.lineTo(x + w - 1.5, y + h - r);
        body.quadTo(x + w, y + h, x + w - r, y + h);
        body.lineTo(x + r, y + h);
        body.quadTo(x, y + h, x + 1.5, y + h - r);
        body.lineTo(x + topInset - 1.5, y + r);
        body.quadTo(x + topInset, y, x + topInset + r, y);
        body.closeSubpath();
    }

    // Recessed housing drop shadow
    if (!pressed) {
        p.save();
        p.translate(0.0, 3.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(2, 4, 8, 175));
        p.drawPath(body);
        p.restore();
    }

    // Outer neon rim glow
    {
        QColor outerGlow = accent;
        outerGlow.setAlpha(pressed ? 190 : (hovered ? 120 : 65));
        p.setPen(QPen(outerGlow, pressed ? 4.5 : 3.0));
        p.setBrush(Qt::NoBrush);
        p.drawPath(body);
    }

    // Brushed metallic body gradient
    QLinearGradient plateGrad(x, y, x, y + h);
    if (pedalType == 2) {
        // GAS: deep emerald-green glossy finish
        plateGrad.setColorAt(0.0, pressed ? QColor(20, 128, 66, 250) : (hovered ? QColor(34, 152, 82, 248) : QColor(24, 118, 62, 246)));
        plateGrad.setColorAt(0.55, QColor(12, 66, 36, 250));
        plateGrad.setColorAt(1.0, QColor(8, 44, 24, 252));
    } else if (pedalType == 3) {
        // BOOST: deep sapphire-cyan glossy finish
        plateGrad.setColorAt(0.0, pressed ? QColor(18, 108, 178, 250) : (hovered ? QColor(28, 124, 198, 248) : QColor(18, 92, 156, 246)));
        plateGrad.setColorAt(0.55, QColor(10, 52, 96, 250));
        plateGrad.setColorAt(1.0, QColor(7, 32, 64, 252));
    } else {
        // BRAKE / REVERSE: matte dark brushed gunmetal with subtle red underglow
        plateGrad.setColorAt(0.0, pressed ? QColor(32, 36, 42, 250) : (hovered ? QColor(58, 64, 72, 248) : QColor(44, 49, 56, 248)));
        plateGrad.setColorAt(0.65, QColor(22, 26, 32, 252));
        plateGrad.setColorAt(1.0, QColor(36, 16, 18, 254));
    }
    p.setBrush(plateGrad);
    p.setPen(QPen((pedalType < 2) ? QColor(132, 142, 154, 200) : accent, pressed ? 2.2 : 1.7));
    p.drawPath(body);

    // Vibrant neon bottom/side accent strip for BRAKE & REVERSE (matches mockup red lower U-rim)
    if (pedalType < 2) {
        p.save();
        p.setClipPath(body);
        QPen redRim(QColor(255, 36, 36, pressed ? 255 : 230), pressed ? 3.2 : 2.4, Qt::SolidLine, Qt::RoundCap);
        p.setPen(redRim);
        p.drawLine(QPointF(x + 4.0, y + h - 1.5), QPointF(x + w - 4.0, y + h - 1.5));
        p.drawLine(QPointF(x + 2.0, y + h * 0.52), QPointF(x + 1.5, y + h - 4.0));
        p.drawLine(QPointF(x + w - 2.0, y + h * 0.52), QPointF(x + w - 1.5, y + h - 4.0));
        p.restore();
    }

    // Crisp inner top specular sheen
    p.save();
    p.setClipPath(body);
    p.setPen(QPen(QColor(255, 255, 255, pressed ? 45 : 95), 1.2));
    const qreal topOff = (pedalType >= 2) ? 16.0 : 12.0;
    p.drawLine(QPointF(x + topOff, y + 1.8), QPointF(x + w - topOff, y + 1.8));
    p.restore();

    // Vector icon per pedal type
    const qreal icx = (pedalType >= 2) ? (x + (pedalType == 2 ? w * 0.30 : w * 0.22)) : (x + w * 0.5);
    const qreal icy = (pedalType >= 2) ? (y + h * 0.5) : (y + h * 0.36);

    if (pedalType == 0) {
        // Ventilated metallic brake rotor disc icon
        QRadialGradient rotor(icx - 2.0, icy - 2.0, 12.0);
        rotor.setColorAt(0.0, QColor(235, 240, 246));
        rotor.setColorAt(1.0, QColor(145, 156, 168));
        p.setBrush(rotor);
        p.setPen(QPen(QColor(30, 36, 44), 1.3));
        p.drawEllipse(QPointF(icx, icy), 10.5, 10.5);
        p.setBrush(QColor(24, 28, 34));
        p.drawEllipse(QPointF(icx, icy), 3.4, 3.4);
        p.setPen(Qt::NoPen);
        for (int k = 0; k < 6; ++k) {
            qreal ang = k * 3.14159265 / 3.0;
            p.drawEllipse(QPointF(icx + std::cos(ang) * 6.8, icy + std::sin(ang) * 6.8), 1.15, 1.15);
        }
    } else if (pedalType == 1) {
        // Metallic curved reverse U-turn arrow icon
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(225, 232, 240), 2.8, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(QRectF(icx - 7.5, icy - 6.0, 15.0, 12.5), -90 * 16, 180 * 16);
        p.drawLine(QPointF(icx - 5.0, icy - 6.0), QPointF(icx, icy - 6.0));
        p.drawLine(QPointF(icx - 6.5, icy + 6.5), QPointF(icx, icy + 6.5));
        QPolygonF arrow;
        arrow << QPointF(icx - 10.5, icy - 6.0)
              << QPointF(icx - 4.0, icy - 10.0)
              << QPointF(icx - 4.0, icy - 2.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(225, 232, 240));
        p.drawPolygon(arrow);
    } else if (pedalType == 2) {
        // Bright green gas pump icon
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(135, 250, 178));
        p.drawRoundedRect(QRectF(icx - 6.5, icy - 8.5, 11.5, 16.5), 2.0, 2.0);
        p.drawRect(QRectF(icx - 8.0, icy + 6.5, 14.5, 2.2));
        p.setBrush(QColor(12, 58, 34));
        p.drawRoundedRect(QRectF(icx - 4.2, icy - 6.2, 7.0, 5.2), 1.0, 1.0);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(135, 250, 178), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPainterPath hose;
        hose.moveTo(icx + 5.0, icy - 4.0);
        hose.lineTo(icx + 8.5, icy - 4.0);
        hose.lineTo(icx + 8.5, icy + 3.5);
        hose.lineTo(icx + 10.5, icy + 1.5);
        p.drawPath(hose);
    } else {
        // Bright cyan boost lightning bolt icon
        QPolygonF bolt;
        bolt << QPointF(icx + 2.0, icy - 9.0) << QPointF(icx - 5.5, icy + 1.0)
             << QPointF(icx, icy + 1.0) << QPointF(icx - 2.5, icy + 9.0)
             << QPointF(icx + 5.5, icy - 1.0) << QPointF(icx + 0.5, icy - 1.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(96, 228, 255));
        p.drawPolygon(bolt);
    }

    // Keycap badge in top-right corner (hidden on Android)
    if (!keyHint.empty()) {
        QFont kf("DejaVu Sans");
        kf.setStyleHint(QFont::SansSerif);
        kf.setPixelSize(10);
        kf.setBold(true);
        p.setFont(kf);
        QFontMetrics kfm(kf);
        const QString keyQ = QString::fromStdString(keyHint);
        const qreal kw = std::max<qreal>(26.0, kfm.horizontalAdvance(keyQ) + 12.0);
        const qreal kh = 16.0;
        const qreal kx = x + w - kw - (pedalType >= 2 ? 12.0 : 10.0);
        const qreal ky = y + (pedalType == 3 ? (h - kh) * 0.5 : 6.0);
        QRectF kr(kx, ky, kw, kh);

        p.setBrush(QColor(8, 12, 18, 235));
        p.setPen(QPen(accent, 1.2));
        p.drawRoundedRect(kr, 3.5, 3.5);
        p.setPen(QColor(242, 246, 252));
        p.drawText(kr, Qt::AlignCenter, keyQ);
    }

    // Crisp bold italic label
    QFont lf("DejaVu Sans");
    lf.setStyleHint(QFont::SansSerif);
    lf.setPixelSize((pedalType == 2) ? 18 : ((pedalType == 3) ? 15 : 14));
    lf.setBold(true);
    lf.setItalic(true);
    p.setFont(lf);

    QString lblQ = QString::fromStdString(label);
    QRectF lblRect;
    if (pedalType >= 2) {
        lblRect = QRectF(icx + 18.0, y, w - (icx - x) - 58.0, h);
    } else {
        lblRect = QRectF(x + 4.0, y + h * 0.58, w - 8.0, h * 0.36);
    }
    p.setPen(QColor(4, 7, 12, 210));
    p.drawText(lblRect.translated(1.0, 1.2), (pedalType >= 2) ? (Qt::AlignLeft | Qt::AlignVCenter) : Qt::AlignCenter, lblQ);
    p.setPen(QColor(244, 248, 252));
    p.drawText(lblRect, (pedalType >= 2) ? (Qt::AlignLeft | Qt::AlignVCenter) : Qt::AlignCenter, lblQ);
}

void HUD::render(Graphics::Framebuffer& fb) {
    // 1. Top Left: Fuel Gauge Pod
    m_fuelBar.render(fb);

    auto makeHudFont = [](int px, bool bold = true, bool italic = false) {
        QFont f("DejaVu Sans");
        f.setStyleHint(QFont::SansSerif);
        f.setPixelSize(px);
        f.setBold(bold);
        f.setItalic(italic);
        return f;
    };

    // 1b. NOS Nitro Boost Reservoir Pod (Cyan armor flanges + lightning + slanted cyan cells)
    {
        const qreal nosX = 16.0;
        const qreal nosY = 52.0;
        const qreal nosW = 210.0;
        const qreal nosH = 26.0;
        const qreal c = 8.0;

        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        QPainterPath frame;
        frame.moveTo(nosX + c, nosY);
        frame.lineTo(nosX + nosW - c, nosY);
        frame.lineTo(nosX + nosW, nosY + nosH * 0.5);
        frame.lineTo(nosX + nosW - c, nosY + nosH);
        frame.lineTo(nosX + c, nosY + nosH);
        frame.lineTo(nosX, nosY + nosH * 0.5);
        frame.closeSubpath();

        p.save();
        p.translate(1.0, 2.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(3, 6, 12, 150));
        p.drawPath(frame);
        p.restore();

        QLinearGradient bg(nosX, nosY, nosX, nosY + nosH);
        bg.setColorAt(0.0, m_isBoosting ? QColor(14, 54, 88, 248) : QColor(24, 36, 50, 245));
        bg.setColorAt(1.0, QColor(9, 14, 22, 250));
        p.setBrush(bg);
        p.setPen(QPen(QColor(0, 170, 235, 200), 1.4));
        p.drawPath(frame);

        // Cyan armored wing flanges on left and right edges
        const QColor nosRim = m_isBoosting ? QColor(175, 245, 255) : QColor(0, 212, 255);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(nosRim, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPainterPath leftWing;
        leftWing.moveTo(nosX + nosW * 0.32, nosY + 0.8);
        leftWing.lineTo(nosX + c, nosY + 0.8);
        leftWing.lineTo(nosX + 0.8, nosY + nosH * 0.5);
        leftWing.lineTo(nosX + c, nosY + nosH - 0.8);
        leftWing.lineTo(nosX + nosW * 0.32, nosY + nosH - 0.8);
        p.drawPath(leftWing);

        QPainterPath rightWing;
        rightWing.moveTo(nosX + nosW * 0.78, nosY + 0.8);
        rightWing.lineTo(nosX + nosW - c, nosY + 0.8);
        rightWing.lineTo(nosX + nosW - 0.8, nosY + nosH * 0.5);
        rightWing.lineTo(nosX + nosW - c, nosY + nosH - 0.8);
        rightWing.lineTo(nosX + nosW * 0.78, nosY + nosH - 0.8);
        p.drawPath(rightWing);

        // Cyan lightning bolt icon
        QPolygonF bolt;
        bolt << QPointF(nosX + 19.0, nosY + 5.0)
             << QPointF(nosX + 12.5, nosY + 14.0)
             << QPointF(nosX + 17.0, nosY + 14.0)
             << QPointF(nosX + 14.5, nosY + 21.0)
             << QPointF(nosX + 22.5, nosY + 11.5)
             << QPointF(nosX + 18.0, nosY + 11.5);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 224, 255));
        p.drawPolygon(bolt);

        // Inline bold italic "NOS" label
        p.setFont(makeHudFont(11, true, true));
        p.setPen(QColor(242, 248, 255));
        p.drawText(QRectF(nosX + 27.0, nosY, 34.0, nosH), Qt::AlignLeft | Qt::AlignVCenter, "NOS");

        // Recessed track with 9 slanted parallelogram cyan LED segments
        const qreal meterX = nosX + 64.0;
        const qreal meterY = nosY + 6.5;
        const qreal meterW = nosW - 109.0;
        const qreal meterH = nosH - 13.0;
        p.setBrush(QColor(9, 14, 22, 240));
        p.setPen(QPen(QColor(36, 74, 102, 200), 1.0));
        p.drawRoundedRect(QRectF(meterX - 2.0, meterY - 1.5, meterW + 4.0, meterH + 3.0), 2.5, 2.5);

        const int totalSegments = 9;
        const int activeSegments = static_cast<int>(std::round((m_nitro / 100.0f) * totalSegments));
        const qreal gap = 2.0;
        const qreal slant = 2.6;
        const qreal segW = (meterW - slant - (totalSegments - 1) * gap) / totalSegments;

        p.setPen(Qt::NoPen);
        for (int s = 0; s < totalSegments; ++s) {
            qreal sx = meterX + s * (segW + gap);
            QPolygonF cell;
            cell << QPointF(sx + slant, meterY)
                 << QPointF(sx + slant + segW, meterY)
                 << QPointF(sx + segW, meterY + meterH)
                 << QPointF(sx, meterY + meterH);
            if (s < activeSegments) {
                QLinearGradient cg(sx, meterY, sx, meterY + meterH);
                cg.setColorAt(0.0, m_isBoosting ? QColor(230, 252, 255) : QColor(80, 236, 255));
                cg.setColorAt(1.0, m_isBoosting ? QColor(90, 220, 255) : QColor(0, 152, 232));
                p.setBrush(cg);
            } else {
                p.setBrush(QColor(22, 34, 48, 220));
            }
            p.drawPolygon(cell);
        }

        // Inline percentage readout
        p.setFont(makeHudFont(11, true, false));
        p.setPen(QColor(244, 248, 252));
        p.drawText(QRectF(meterX + meterW + 4.0, nosY, nosW - (meterX - nosX + meterW) - 10.0, nosH),
                   Qt::AlignRight | Qt::AlignVCenter, QString("%1%").arg(static_cast<int>(std::round(m_nitro))));
    }

    // 2. Top Center: Chamfered Blue/Amber 3-Column Telemetry Pod (DISTANCE | SPEED | RECORD)
    int distCardW = distanceCardWidth();
    int distCardH = distanceCardHeight();
    int distCardX = (m_width - distCardW) / 2;
    int distCardY = distanceCardY();

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal c = 10.0;
        const QRectF r(distCardX, distCardY, distCardW, distCardH);
        QPainterPath frame;
        frame.moveTo(r.left() + c, r.top());
        frame.lineTo(r.right() - c, r.top());
        frame.lineTo(r.right(), r.top() + c);
        frame.lineTo(r.right(), r.bottom() - c);
        frame.lineTo(r.right() - c, r.bottom());
        frame.lineTo(r.left() + c, r.bottom());
        frame.lineTo(r.left(), r.bottom() - c);
        frame.lineTo(r.left(), r.top() + c);
        frame.closeSubpath();

        p.save();
        p.translate(0.0, 2.5);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(3, 6, 12, 165));
        p.drawPath(frame);
        p.restore();

        QLinearGradient bg(r.topLeft(), r.bottomLeft());
        bg.setColorAt(0.0, QColor(24, 34, 48, 246));
        bg.setColorAt(0.55, QColor(13, 19, 29, 248));
        bg.setColorAt(1.0, QColor(8, 12, 20, 252));
        p.setBrush(bg);
        p.setPen(QPen(QColor(115, 146, 178, 225), 1.5));
        p.drawPath(frame);

        // Glowing electric-blue top-corner wing brackets & amber bottom-corner accents
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(0, 155, 255, 240), 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawLine(QPointF(r.left() + c + 12.0, r.top() + 0.8), QPointF(r.left() + c, r.top() + 0.8));
        p.drawLine(QPointF(r.left() + c, r.top() + 0.8), QPointF(r.left() + 0.8, r.top() + c));
        p.drawLine(QPointF(r.right() - c - 12.0, r.top() + 0.8), QPointF(r.right() - c, r.top() + 0.8));
        p.drawLine(QPointF(r.right() - c, r.top() + 0.8), QPointF(r.right() - 0.8, r.top() + c));

        p.setPen(QPen(QColor(255, 166, 16, 240), 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawLine(QPointF(r.left() + 0.8, r.bottom() - c), QPointF(r.left() + c, r.bottom() - 0.8));
        p.drawLine(QPointF(r.left() + c, r.bottom() - 0.8), QPointF(r.left() + c + 12.0, r.bottom() - 0.8));
        p.drawLine(QPointF(r.right() - 0.8, r.bottom() - c), QPointF(r.right() - c, r.bottom() - 0.8));
        p.drawLine(QPointF(r.right() - c, r.bottom() - 0.8), QPointF(r.right() - c - 12.0, r.bottom() - 0.8));

        // Subtle vertical column dividers
        const qreal col1X = distCardX + distCardW * 0.35;
        const qreal col2X = distCardX + distCardW * 0.67;
        p.setPen(QPen(QColor(78, 102, 130, 175), 1.1));
        p.drawLine(QPointF(col1X, distCardY + 6.0), QPointF(col1X, distCardY + distCardH - 6.0));
        p.drawLine(QPointF(col2X, distCardY + 6.0), QPointF(col2X, distCardY + distCardH - 6.0));

        // Icon 1: Blue perspective highway/road icon for DISTANCE
        const qreal rdCx = distCardX + 26.0;
        const qreal rdTop = distCardY + 15.0;
        const qreal rdBot = distCardY + 30.0;
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(26, 168, 255));
        QPolygonF road;
        road << QPointF(rdCx - 4.0, rdTop) << QPointF(rdCx + 4.0, rdTop)
             << QPointF(rdCx + 9.0, rdBot) << QPointF(rdCx - 9.0, rdBot);
        p.drawPolygon(road);
        p.setPen(QPen(QColor(12, 18, 28), 1.6, Qt::DashLine));
        p.drawLine(QPointF(rdCx, rdTop + 1.5), QPointF(rdCx, rdBot - 1.0));

        // Icon 2: Cyan mini speedometer arc icon for SPEED
        const qreal spCx = col1X + 24.0;
        const qreal spCy = distCardY + 26.0;
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(24, 210, 255), 1.8, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(QRectF(spCx - 8.5, spCy - 8.5, 17.0, 17.0), -10 * 16, 200 * 16);
        p.setPen(QPen(QColor(120, 235, 255), 1.7, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(spCx, spCy), QPointF(spCx + 5.0, spCy - 4.5));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(24, 210, 255));
        p.drawEllipse(QPointF(spCx, spCy), 2.0, 2.0);

        // Icon 3: Gold trophy cup icon for RECORD
        const qreal trX = col2X + 22.0;
        const qreal trY = distCardY + 15.5;
        p.setPen(QPen(QColor(255, 198, 24), 1.3));
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(trX - 8.5, trY + 1.0, 4.5, 5.5), 90 * 16, 180 * 16);
        p.drawArc(QRectF(trX + 4.0, trY + 1.0, 4.5, 5.5), -90 * 16, 180 * 16);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 196, 22));
        p.drawRoundedRect(QRectF(trX - 5.2, trY, 10.4, 8.0), 2.2, 2.2);
        p.drawRect(QRectF(trX - 1.6, trY + 8.0, 3.2, 3.2));
        p.drawRoundedRect(QRectF(trX - 4.6, trY + 11.0, 9.2, 2.4), 1.0, 1.0);

        // Column headers (subtle steel-grey italic)
        p.setFont(makeHudFont(9, true, true));
        p.setPen(QColor(168, 184, 202));
        p.drawText(QRectF(distCardX, distCardY + 2.0, col1X - distCardX, 12.0), Qt::AlignCenter, "DISTANCE");
        p.drawText(QRectF(col1X, distCardY + 2.0, col2X - col1X, 12.0), Qt::AlignCenter, "SPEED");
        p.drawText(QRectF(col2X, distCardY + 2.0, (distCardX + distCardW) - col2X, 12.0), Qt::AlignCenter, "RECORD");

        // Column values
        QFont valFont = makeHudFont(14, true, false);
        p.setFont(valFont);

        char distBuf[32];
        std::snprintf(distBuf, sizeof(distBuf), "%05d m", static_cast<int>(m_distance));
        p.setPen(QColor(246, 250, 255));
        p.drawText(QRectF(distCardX + 40.0, distCardY + 14.0, col1X - (distCardX + 44.0), 20.0),
                   Qt::AlignLeft | Qt::AlignVCenter, QString::fromLatin1(distBuf));

        char spdBuf[32];
        std::snprintf(spdBuf, sizeof(spdBuf), "%d KM/H", static_cast<int>(m_speedometer.currentValue()));
        p.setPen(QColor(46, 218, 255));
        p.drawText(QRectF(col1X + 38.0, distCardY + 14.0, col2X - (col1X + 42.0), 20.0),
                   Qt::AlignLeft | Qt::AlignVCenter, QString::fromLatin1(spdBuf));

        char recBuf[32];
        std::snprintf(recBuf, sizeof(recBuf), "%04d m", static_cast<int>(m_recordDistance));
        p.setPen(QColor(255, 198, 24));
        p.drawText(QRectF(col2X + 36.0, distCardY + 14.0, (distCardX + distCardW) - (col2X + 40.0), 20.0),
                   Qt::AlignLeft | Qt::AlignVCenter, QString::fromLatin1(recBuf));
    }

    // 2b. Checkpoint Chevron Ribbon (with target bullseye & glowing cyan double-chevron wings)
    const int cpW = 340;
    const int cpH = 22;
    const int cpX = (m_width - cpW) / 2;
    const int cpY = distCardY + distCardH + 4;
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal c = 11.0;
        const QRectF r(cpX, cpY, cpW, cpH);
        QPainterPath ribbon;
        ribbon.moveTo(r.left() + c, r.top());
        ribbon.lineTo(r.right() - c, r.top());
        ribbon.lineTo(r.right(), r.top() + r.height() * 0.5);
        ribbon.lineTo(r.right() - c, r.bottom());
        ribbon.lineTo(r.left() + c, r.bottom());
        ribbon.lineTo(r.left(), r.top() + r.height() * 0.5);
        ribbon.closeSubpath();

        QLinearGradient bg(r.topLeft(), r.bottomLeft());
        bg.setColorAt(0.0, QColor(14, 34, 54, 242));
        bg.setColorAt(1.0, QColor(7, 16, 28, 248));
        p.setBrush(bg);
        p.setPen(QPen(QColor(0, 198, 255, 235), 1.5));
        p.drawPath(ribbon);

        // Filled translucent cyan double chevron wings at left & right ends
        p.setPen(QPen(QColor(0, 224, 255, 220), 1.2));
        p.setBrush(QColor(0, 155, 225, 95));
        for (int k = 0; k < 2; ++k) {
            qreal lx = cpX + 4.0 + k * 9.0;
            QPolygonF lChev;
            lChev << QPointF(lx + 7.0, cpY + 2.5) << QPointF(lx + 11.5, cpY + 2.5)
                  << QPointF(lx + 4.5, cpY + cpH * 0.5) << QPointF(lx + 11.5, cpY + cpH - 2.5)
                  << QPointF(lx + 7.0, cpY + cpH - 2.5) << QPointF(lx, cpY + cpH * 0.5);
            p.drawPolygon(lChev);

            qreal rx = cpX + cpW - 4.0 - k * 9.0;
            QPolygonF rChev;
            rChev << QPointF(rx - 7.0, cpY + 2.5) << QPointF(rx - 11.5, cpY + 2.5)
                  << QPointF(rx - 4.5, cpY + cpH * 0.5) << QPointF(rx - 11.5, cpY + cpH - 2.5)
                  << QPointF(rx - 7.0, cpY + cpH - 2.5) << QPointF(rx, cpY + cpH * 0.5);
            p.drawPolygon(rChev);
        }

        // Target bullseye + dart arrow icon
        QString cpPrefix;
        QString cpRest;
        if (!m_nextCheckpointName.empty() && m_distance < 1750.0f) {
            int remain = std::max(0, static_cast<int>(m_nextCheckpointDist - m_distance));
            cpPrefix = QString("CP %1/%2: ").arg(m_clearedCheckpoints + 1).arg(std::max(1, m_totalCheckpoints));
            cpRest = QString("%1m TO %2").arg(remain).arg(QString::fromStdString(m_nextCheckpointName));
        } else if (m_clearedCheckpoints >= 5) {
            cpPrefix = "STAGE CLEARED: ";
            cpRest = "ENDLESS RUN";
        }

        QFont cpFont = makeHudFont(11, true, true);
        p.setFont(cpFont);
        QFontMetrics fm(cpFont);
        const qreal wPre = fm.horizontalAdvance(cpPrefix);
        const qreal wRest = fm.horizontalAdvance(cpRest);
        const qreal iconSpace = 18.0;
        const qreal startX = m_width * 0.5 - (iconSpace + wPre + wRest) * 0.5;

        const qreal tx = startX + 6.0;
        const qreal ty = cpY + cpH * 0.5;
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(0, 224, 255), 1.6));
        p.drawEllipse(QPointF(tx, ty), 5.6, 5.6);
        p.drawEllipse(QPointF(tx, ty), 2.4, 2.4);
        p.drawLine(QPointF(tx + 1.5, ty - 1.5), QPointF(tx + 7.0, ty - 6.5));

        p.setPen(QColor(0, 224, 255));
        p.drawText(QRectF(startX + iconSpace, cpY, wPre + 4.0, cpH), Qt::AlignLeft | Qt::AlignVCenter, cpPrefix);
        p.setPen(QColor(246, 250, 255));
        p.drawText(QRectF(startX + iconSpace + wPre, cpY, wRest + 8.0, cpH), Qt::AlignLeft | Qt::AlignVCenter, cpRest);
    }

    // 2c. Surface Grip Pill (bright green/surface double-chevron brackets + grass icon)
    if (!m_surfaceName.empty()) {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        QFont sFont = makeHudFont(10, true, true);
        p.setFont(sFont);
        QFontMetrics fm(sFont);
        const QString sPre = "SURFACE: ";
        const QString sVal = QString::fromStdString(m_surfaceName).toUpper();
        const qreal wPre = fm.horizontalAdvance(sPre);
        const qreal wVal = fm.horizontalAdvance(sVal);
        const qreal sW = std::max<qreal>(148.0, wPre + wVal + 54.0);
        const qreal sH = 19.0;
        const qreal sX = (m_width - sW) * 0.5;
        const qreal sY = cpY + cpH + 3.0;
        const qreal c = 9.0;

        QColor sc((m_surfaceColor >> 16) & 0xFF, (m_surfaceColor >> 8) & 0xFF, m_surfaceColor & 0xFF);
        if (sc.red() > 230 && sc.green() > 230 && sc.blue() > 230) {
            sc = QColor(124, 238, 24);
        }

        QPainterPath pill;
        pill.moveTo(sX + c, sY);
        pill.lineTo(sX + sW - c, sY);
        pill.lineTo(sX + sW, sY + sH * 0.5);
        pill.lineTo(sX + sW - c, sY + sH);
        pill.lineTo(sX + c, sY + sH);
        pill.lineTo(sX, sY + sH * 0.5);
        pill.closeSubpath();

        p.setBrush(QColor(13, 19, 27, 242));
        p.setPen(QPen(sc, 1.8));
        p.drawPath(pill);

        // Inner chevron end brackets
        p.setPen(QPen(sc.lighter(120), 1.5, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(sX + c + 3.0, sY + 2.5), QPointF(sX + 5.0, sY + sH * 0.5));
        p.drawLine(QPointF(sX + 5.0, sY + sH * 0.5), QPointF(sX + c + 3.0, sY + sH - 2.5));
        p.drawLine(QPointF(sX + sW - c - 3.0, sY + 2.5), QPointF(sX + sW - 5.0, sY + sH * 0.5));
        p.drawLine(QPointF(sX + sW - 5.0, sY + sH * 0.5), QPointF(sX + sW - c - 3.0, sY + sH - 2.5));

        const qreal contentStart = m_width * 0.5 - (16.0 + wPre + wVal) * 0.5;
        // Surface grass tuft vector icon
        p.setPen(Qt::NoPen);
        p.setBrush(sc);
        QPolygonF tuft;
        tuft << QPointF(contentStart, sY + sH - 3.5)
             << QPointF(contentStart + 2.0, sY + 4.5)
             << QPointF(contentStart + 4.5, sY + sH - 6.0)
             << QPointF(contentStart + 6.5, sY + 3.5)
             << QPointF(contentStart + 8.5, sY + sH - 6.0)
             << QPointF(contentStart + 10.5, sY + 5.0)
             << QPointF(contentStart + 12.0, sY + sH - 3.5);
        p.drawPolygon(tuft);

        p.setPen(QColor(242, 248, 255));
        p.drawText(QRectF(contentStart + 16.0, sY, wPre + 4.0, sH), Qt::AlignLeft | Qt::AlignVCenter, sPre);
        p.setPen(sc);
        p.drawText(QRectF(contentStart + 16.0 + wPre, sY, wVal + 6.0, sH), Qt::AlignLeft | Qt::AlignVCenter, sVal);
    }

    // 3. Top Right: Gold-Rimmed Coin Pill with Green '+' Corner Badge
    int coinBoxW = 148;
    int coinBoxH = 36;
    int pauseW = 40;
    int pauseH = 36;
    int coinBoxX = m_width - 16 - pauseW - 8 - coinBoxW;
    int coinBoxY = 12;
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const QRectF r(coinBoxX, coinBoxY, coinBoxW, coinBoxH);
        p.save();
        p.translate(0.0, 2.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(3, 6, 12, 155));
        p.drawRoundedRect(r, coinBoxH * 0.48, coinBoxH * 0.48);
        p.restore();

        QLinearGradient bg(r.topLeft(), r.bottomLeft());
        bg.setColorAt(0.0, QColor(32, 36, 44, 246));
        bg.setColorAt(1.0, QColor(11, 14, 20, 252));
        p.setBrush(bg);
        p.setPen(QPen(QColor(255, 178, 18, 245), 2.0));
        p.drawRoundedRect(r, coinBoxH * 0.48, coinBoxH * 0.48);

        // Embossed gold '$' coin
        const qreal cx0 = coinBoxX + 20.0;
        const qreal cy0 = coinBoxY + coinBoxH * 0.5;
        const qreal cr = 11.5;
        QRadialGradient cg(cx0 - 3.0, cy0 - 3.0, cr * 1.25);
        cg.setColorAt(0.0, QColor(255, 248, 176));
        cg.setColorAt(0.55, QColor(255, 194, 18));
        cg.setColorAt(1.0, QColor(204, 106, 0));
        p.setBrush(cg);
        p.setPen(QPen(QColor(135, 62, 0), 1.4));
        p.drawEllipse(QPointF(cx0, cy0), cr, cr);

        p.setFont(makeHudFont(14, true, false));
        p.setPen(QColor(120, 56, 0));
        p.drawText(QRectF(cx0 - cr, cy0 - cr, cr * 2.0, cr * 2.0), Qt::AlignCenter, "$");

        // Coin count value
        p.setFont(makeHudFont(16, true, false));
        QString coinQ = QString::fromStdString(UIComponents::formatNumber(m_coins));
        QRectF txtR(coinBoxX + 36.0, coinBoxY, coinBoxW - 48.0, coinBoxH);
        p.setPen(QColor(5, 8, 14, 195));
        p.drawText(txtR.translated(1.0, 1.0), Qt::AlignLeft | Qt::AlignVCenter, coinQ);
        p.setPen(QColor(255, 202, 28));
        p.drawText(txtR, Qt::AlignLeft | Qt::AlignVCenter, coinQ);

        // Bright green circular '+' badge on top-right corner
        const qreal px0 = coinBoxX + coinBoxW - 6.0;
        const qreal py0 = coinBoxY + 4.0;
        QRadialGradient pg(px0 - 2.0, py0 - 2.0, 9.0);
        pg.setColorAt(0.0, QColor(148, 255, 68));
        pg.setColorAt(1.0, QColor(42, 186, 22));
        p.setBrush(pg);
        p.setPen(QPen(QColor(18, 42, 16), 1.4));
        p.drawEllipse(QPointF(px0, py0), 7.5, 7.5);
        p.setPen(QPen(QColor(255, 255, 255), 2.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(px0 - 3.2, py0), QPointF(px0 + 3.2, py0));
        p.drawLine(QPointF(px0, py0 - 3.2), QPointF(px0, py0 + 3.2));
    }

    // 4. Rounded-Square Cyan-Rimmed Pause Button
    {
        const int px = m_width - 16 - pauseW;
        const int py = 12;
        m_pauseButton.setPosition(px, py);
        m_pauseButton.setSize(pauseW, pauseH);

        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        const qreal dy = m_pauseButton.isPressed() ? 2.0 : 0.0;
        const QRectF r(px, py + dy, pauseW, pauseH - dy * 0.4);

        QLinearGradient bg(r.topLeft(), r.bottomLeft());
        bg.setColorAt(0.0, m_pauseButton.isHovered() ? QColor(34, 58, 84, 248) : QColor(22, 34, 48, 246));
        bg.setColorAt(1.0, QColor(9, 14, 22, 252));
        p.setBrush(bg);
        p.setPen(QPen(m_pauseButton.isPressed() ? QColor(165, 245, 255) : QColor(0, 190, 255, 240), 2.0));
        p.drawRoundedRect(r, 9.0, 9.0);

        // Twin vertical white pause bars
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(246, 250, 255));
        const qreal cx = r.center().x();
        const qreal cy = r.center().y();
        p.drawRoundedRect(QRectF(cx - 5.8, cy - 7.0, 4.2, 14.0), 1.4, 1.4);
        p.drawRoundedRect(QRectF(cx + 1.6, cy - 7.0, 4.2, 14.0), 1.4, 1.4);
    }

    // 5. Floating Text FX (Popups for collected coins and fuel)
    for (const auto& ft : m_floatingTexts) {
        int fx = static_cast<int>(ft.x);
        int fy = static_cast<int>(ft.y);
        Graphics::RasterFont::drawStringCentered(fb, fx + 1, fy + 1, ft.text, 0xFF05080E, 2);
        Graphics::RasterFont::drawStringCentered(fb, fx, fy, ft.text, ft.color, 2);
    }

    // 6. Bottom Tactical Bolted Carbon-Fiber Dashboard Console & Twin-Gauge Binnacle
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        const bool hiRes = (m_width >= 1200 && m_height >= 700);
        const qreal wingTop = m_height - (hiRes ? 104.0 : 92.0);
        const qreal archTop = m_height - (hiRes ? 116.0 : 108.0);
        const qreal cx = m_width * 0.5;
        const qreal archHalfW = hiRes ? 142.0 : 128.0;

        // Sculpted full-width console silhouette with raised twin-gauge binnacle center
        QPainterPath console;
        console.moveTo(0.0, m_height);
        console.lineTo(0.0, wingTop + 8.0);
        console.lineTo(14.0, wingTop);
        console.lineTo(cx - archHalfW - 22.0, wingTop);
        console.lineTo(cx - archHalfW, archTop);
        console.lineTo(cx + archHalfW, archTop);
        console.lineTo(cx + archHalfW + 22.0, wingTop);
        console.lineTo(m_width - 14.0, wingTop);
        console.lineTo(m_width, wingTop + 8.0);
        console.lineTo(m_width, m_height);
        console.closeSubpath();

        // Subtle drop shadow above top edge
        p.save();
        p.translate(0.0, -3.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(2, 4, 8, 120));
        p.drawPath(console);
        p.restore();

        // Dark gunmetal brushed console base
        QLinearGradient cGrad(0.0, archTop, 0.0, m_height);
        cGrad.setColorAt(0.0, QColor(42, 47, 54, 248));
        cGrad.setColorAt(0.25, QColor(24, 28, 34, 252));
        cGrad.setColorAt(1.0, QColor(12, 15, 20, 255));
        p.setBrush(cGrad);
        p.setPen(QPen(QColor(84, 94, 108, 225), 1.6));
        p.drawPath(console);

        // Subtle carbon-fiber diagonal micro-weave clipped to console
        p.save();
        p.setClipPath(console);
        p.setPen(QPen(QColor(255, 255, 255, 10), 1.0));
        for (int x0 = -m_height; x0 < m_width + m_height; x0 += 8) {
            p.drawLine(QPointF(x0, wingTop - 16.0), QPointF(x0 + 120.0, m_height));
        }

        // Recessed inner pedal bay framing lines
        p.setPen(QPen(QColor(10, 12, 16, 190), 1.5));
        p.drawLine(QPointF(16.0, wingTop + 6.0), QPointF(cx - archHalfW - 18.0, wingTop + 6.0));
        p.drawLine(QPointF(cx + archHalfW + 18.0, wingTop + 6.0), QPointF(m_width - 16.0, wingTop + 6.0));

        // Glowing crimson-red tactical trim strips flanking the binnacle & under the twin-gauge bridge
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 34, 38, 215));
        p.drawRoundedRect(QRectF(cx - archHalfW - 54.0, wingTop + 14.0, 38.0, 2.6), 1.3, 1.3);
        p.drawRoundedRect(QRectF(cx + archHalfW + 16.0, wingTop + 14.0, 38.0, 2.6), 1.3, 1.3);
        p.drawRoundedRect(QRectF(cx - 18.0, archTop + 7.0, 36.0, 2.4), 1.2, 1.2);
        p.drawRoundedRect(QRectF(cx - 28.0, m_height - 10.0, 56.0, 3.0), 1.5, 1.5);
        p.restore();

        // Metallic Phillips-head bolts at console corners & gauge binnacle base
        auto drawBolt = [&](qreal bx, qreal by) {
            QRadialGradient bg(bx - 1.2, by - 1.2, 5.0);
            bg.setColorAt(0.0, QColor(186, 196, 208));
            bg.setColorAt(0.65, QColor(82, 90, 100));
            bg.setColorAt(1.0, QColor(28, 32, 38));
            p.setBrush(bg);
            p.setPen(QPen(QColor(10, 12, 16), 1.0));
            p.drawEllipse(QPointF(bx, by), 4.0, 4.0);
            p.setPen(QPen(QColor(22, 26, 32), 1.1));
            p.drawLine(QPointF(bx - 2.0, by), QPointF(bx + 2.0, by));
            p.drawLine(QPointF(bx, by - 2.0), QPointF(bx, by + 2.0));
        };

        drawBolt(10.0, wingTop + 14.0);
        drawBolt(10.0, m_height - 10.0);
        drawBolt(m_width - 10.0, wingTop + 14.0);
        drawBolt(m_width - 10.0, m_height - 10.0);
        drawBolt(cx - archHalfW - 4.0, m_height - 12.0);
        drawBolt(cx + archHalfW + 4.0, m_height - 12.0);
    }

    m_speedometer.render(fb);
    m_tachometer.render(fb);

    // 7. Bottom Corners: Tactical Slanted Pedals with Vector Icons & Neon Rims
    bool isBn = Core::LocalizationManager::instance().isBengali();
    std::string brakeText = isBn ? "THAMO" : "BRAKE";
    std::string revText = isBn ? "PECHHONE" : "REVERSE";
    std::string gasText = isBn ? "CHALAO" : "GAS";

    drawArcadeRacingPedal(fb, m_brakePedal.x(), m_brakePedal.y(), m_brakePedal.width(), m_brakePedal.height(),
                         brakeText, m_brakePedal.keyHint(), Theme::RED_BRAKE,
                         m_brakePedal.isPressed(), m_brakePedal.isHovered(), 0);

    drawArcadeRacingPedal(fb, m_reversePedal.x(), m_reversePedal.y(), m_reversePedal.width(), m_reversePedal.height(),
                         revText, m_reversePedal.keyHint(), Theme::RED_BRAKE,
                         m_reversePedal.isPressed(), m_reversePedal.isHovered(), 1);

    drawArcadeRacingPedal(fb, m_gasPedal.x(), m_gasPedal.y(), m_gasPedal.width(), m_gasPedal.height(),
                         gasText, m_gasPedal.keyHint(), Theme::GREEN_GAS,
                         m_gasPedal.isPressed(), m_gasPedal.isHovered(), 2);

    drawArcadeRacingPedal(fb, m_boostPedal.x(), m_boostPedal.y(), m_boostPedal.width(), m_boostPedal.height(),
                         "BOOST", m_boostPedal.keyHint(), 0xFF00B0FF,
                         m_boostPedal.isPressed() || m_isBoosting, m_boostPedal.isHovered(), 3);

    // 7b. In-Run Active Bounty Challenge Card (Integrated gold trapezoid header tab + star + reward)
    if (!m_bountyTitle.empty()) {
        const qreal bW = 198.0;
        const qreal bH = 42.0;
        const qreal bX = m_width - 16.0 - bW;
        const qreal bY = 56.0;

        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal c = 7.0;
        const qreal tabW = 74.0;
        const qreal tabRaise = 6.0;
        QPainterPath card;
        card.moveTo(bX + c, bY - tabRaise);
        card.lineTo(bX + tabW, bY - tabRaise);
        card.lineTo(bX + tabW + 8.0, bY);
        card.lineTo(bX + bW - c, bY);
        card.lineTo(bX + bW, bY + c);
        card.lineTo(bX + bW, bY + bH - c);
        card.lineTo(bX + bW - c, bY + bH);
        card.lineTo(bX + c, bY + bH);
        card.lineTo(bX, bY + bH - c);
        card.lineTo(bX, bY - tabRaise + c);
        card.closeSubpath();

        p.save();
        p.translate(0.0, 2.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(3, 6, 12, 155));
        p.drawPath(card);
        p.restore();

        QLinearGradient bg(bX, bY - tabRaise, bX, bY + bH);
        bg.setColorAt(0.0, QColor(28, 36, 48, 246));
        bg.setColorAt(1.0, QColor(11, 15, 22, 250));
        p.setBrush(bg);
        p.setPen(QPen(QColor(132, 148, 168, 225), 1.5));
        p.drawPath(card);

        // Gold top-left tab accent border & subtle bottom-center gold trim
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(255, 194, 24, 240), 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPainterPath tabRim;
        tabRim.moveTo(bX + 0.8, bY + 2.0);
        tabRim.lineTo(bX + 0.8, bY - tabRaise + c);
        tabRim.lineTo(bX + c, bY - tabRaise + 0.8);
        tabRim.lineTo(bX + tabW, bY - tabRaise + 0.8);
        tabRim.lineTo(bX + tabW + 8.0, bY + 0.8);
        p.drawPath(tabRim);
        p.drawLine(QPointF(bX + 26.0, bY + bH - 0.8), QPointF(bX + bW - 26.0, bY + bH - 0.8));

        // Header "BOUNTY" and "+300C"
        p.setFont(makeHudFont(10, true, true));
        p.setPen(QColor(255, 198, 28));
        p.drawText(QRectF(bX + 8.0, bY - tabRaise + 1.0, tabW - 4.0, 16.0), Qt::AlignLeft | Qt::AlignVCenter, "BOUNTY");

        p.setFont(makeHudFont(11, true, false));
        p.setPen(QColor(255, 198, 28));
        p.drawText(QRectF(bX + tabW + 10.0, bY + 1.0, bW - tabW - 18.0, 15.0),
                   Qt::AlignRight | Qt::AlignVCenter, QString("+%1C").arg(m_bountyReward));

        // Glossy gold 5-point star icon
        const qreal sx = bX + 18.0;
        const qreal sy = bY + 27.0;
        QPolygonF star;
        for (int k = 0; k < 10; ++k) {
            qreal rad = (k % 2 == 0) ? 7.0 : 3.1;
            qreal ang = -1.57079632679 + k * 0.62831853071;
            star << QPointF(sx + std::cos(ang) * rad, sy + std::sin(ang) * rad);
        }
        p.setPen(QPen(QColor(150, 82, 0), 0.9));
        p.setBrush(QColor(255, 202, 24));
        p.drawPolygon(star);

        // Bounty description & progress
        p.setFont(makeHudFont(10, true, false));
        p.setPen(QColor(244, 248, 252));
        QString fullDesc = QString::fromStdString(m_bountyTitle + " (" + m_bountyProgress + ")");
        p.drawText(QRectF(bX + 30.0, bY + 17.0, bW - 38.0, 20.0), Qt::AlignLeft | Qt::AlignVCenter, fullDesc);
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
