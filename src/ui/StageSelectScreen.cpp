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
#include <QRadialGradient>
#include <QPen>
#include <QFont>
#include <QFontMetrics>
#include <QPolygonF>

namespace UI {

namespace {

struct StageCardMeta {
    std::string id;
    std::string name;
    std::string desc;
    std::string gravityValue;
    std::string gravityTag;
    uint32_t gravityTagColor;
    int difficultyStars;
    std::string unlockRequirement;
    uint32_t stripeColor;
    uint32_t selectGlowColor;
};

static const StageCardMeta s_stages[9] = {
    {"countryside", "COUNTRYSIDE", "Rolling emerald hills & pastoral tranquility", "1.0G", "(Normal)", 0xFF4ADE80, 3, "Starter Stage", Theme::GREEN_GAS, 0xFFFF9800},
    {"desert", "DESERT", "Arid dunes with shifting sands & loose traction", "1.0G", "(Loose)", 0xFFFFB300, 3, "Clear Countryside", Theme::GOLD, 0xFFFF9800},
    {"arctic", "ARCTIC", "Sub-zero ice sheets with minimal tyre grip", "1.0G", "(Ice)", 0xFF38BDF8, 4, "Clear Desert", 0xFF00E5FF, 0xFFFF9800},
    {"mountain", "MOUNTAIN", "Dangerous 45-degree rock faces & cliff drops", "1.0G", "(Rocky)", 0xFF38BDF8, 3, "Clear Arctic", 0xFF78909C, 0xFFFF9800},
    {"moon", "MOON", "Extreme low gravity with mammoth crater jumps", "0.16G", "(Lunar)", 0xFF38BDF8, 4, "Clear Mountain", 0xFFECEFF1, 0xFFFF9800},
    {"volcano", "VOLCANO", "Smoldering basalt peaks and geothermal fissures", "1.17G", "(Heavy)", 0xFFFF5252, 5, "Clear The Moon", 0xFFFF3D00, 0xFFFF9800},
    {"neon", "NEON HIGHWAY", "Synthetic cyber grid with neon light corridors", "1.0G", "(Speed)", 0xFF38BDF8, 4, "Clear Inferno", 0xFF00E5FF, 0xFFF542FF},
    {"super_countryside", "SUPER COUNTRYSIDE", "Extreme rollercoaster hills pushing suspension limits", "1.0G", "(Extreme)", 0xFF4ADE80, 4, "Clear Neon", 0xFF00E676, 0xFFFF9800},
    {"seasons", "CHANGING SEASONS", "Spring thaw, summer heat, autumn fog, winter ice", "1.0G", "(Dynamic)", 0xFFFFB300, 4, "Clear Super Country", 0xFFFFB74D, 0xFFFF9800}
};

QColor toQColor(uint32_t argb) {
    return QColor(static_cast<int>((argb >> 16) & 0xFF),
                  static_cast<int>((argb >> 8) & 0xFF),
                  static_cast<int>(argb & 0xFF),
                  static_cast<int>((argb >> 24) & 0xFF));
}

QFont makeUiFont(int pxSize, bool bold = true, bool italic = false) {
    QFont f("DejaVu Sans");
    f.setStyleHint(QFont::SansSerif);
    f.setPixelSize(pxSize);
    f.setBold(bold);
    f.setItalic(italic);
    return f;
}

void drawCheckeredFlagVector(QPainter& p, qreal x, qreal y, qreal w, qreal h, bool waveRight) {
    p.save();
    p.setPen(QPen(QColor(220, 232, 245, 220), 1.5, Qt::SolidLine, Qt::RoundCap));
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
            qreal wave = std::sin((c / static_cast<qreal>(cols)) * 3.14159) * 1.2;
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

void drawHeaderPillButton(QPainter& p, const RetroButton& btn, bool hiRes) {
    const QRectF r(btn.x(), btn.y() + (btn.isPressed() ? 1.5 : 0.0), btn.width(), btn.height());
    const qreal rad = r.height() * 0.45;

    // Shadow
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(3, 6, 12, 165));
    p.drawRoundedRect(r.translated(0.0, 2.5), rad, rad);

    // Metallic dark glass pill
    QLinearGradient bg(r.topLeft(), r.bottomLeft());
    if (btn.isHovered()) {
        bg.setColorAt(0.0, QColor(44, 60, 82, 245));
        bg.setColorAt(1.0, QColor(18, 26, 38, 250));
    } else {
        bg.setColorAt(0.0, QColor(30, 42, 58, 242));
        bg.setColorAt(1.0, QColor(12, 18, 28, 248));
    }
    p.setBrush(bg);
    p.setPen(QPen(btn.isHovered() ? QColor(120, 160, 200, 235) : QColor(84, 108, 136, 200), 1.4));
    p.drawRoundedRect(r, rad, rad);

    // Subtle top sheen
    p.setPen(QPen(QColor(255, 255, 255, 36), 1.0));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(r.adjusted(1.2, 1.2, -1.2, -1.2), rad - 1.0, rad - 1.0);

    // Orange left chevron '<'
    const qreal chevX = r.left() + (hiRes ? 20.0 : 16.0);
    const qreal chevY = r.center().y();
    const qreal cs = hiRes ? 5.5 : 4.2;
    QPainterPath chev;
    chev.moveTo(chevX + cs, chevY - cs);
    chev.lineTo(chevX, chevY);
    chev.lineTo(chevX + cs, chevY + cs);
    p.setPen(QPen(QColor(255, 178, 24), hiRes ? 2.6 : 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPath(chev);

    // Label "MENU"
    p.setFont(makeUiFont(hiRes ? 14 : 11, true, false));
    p.setPen(QColor(242, 247, 252));
    const qreal escW = hiRes ? 36.0 : 28.0;
    const qreal escH = hiRes ? 20.0 : 16.0;
    QRectF txtRect(chevX + cs + 7.0, r.top(), r.width() - (chevX - r.left()) - cs - escW - 18.0, r.height());
    p.drawText(txtRect, Qt::AlignLeft | Qt::AlignVCenter, "MENU");

    // ESC keycap pill
    QRectF keyR(r.right() - escW - (hiRes ? 10.0 : 7.0), r.center().y() - escH * 0.5, escW, escH);
    p.setBrush(QColor(10, 16, 26, 235));
    p.setPen(QPen(QColor(68, 198, 235, 170), 1.1));
    p.drawRoundedRect(keyR, 5.0, 5.0);
    p.setFont(makeUiFont(hiRes ? 10 : 8, true, false));
    p.setPen(QColor(210, 236, 250));
    p.drawText(keyR, Qt::AlignCenter, "ESC");
}

void drawCoinPillWithPlus(QPainter& p, qreal x, qreal y, qreal w, qreal h, int coins, float animTime, bool hiRes) {
    const QRectF r(x, y, w, h);
    const qreal rad = h * 0.45;

    // Drop shadow
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(3, 6, 12, 165));
    p.drawRoundedRect(r.translated(0.0, 2.5), rad, rad);

    // Dark metallic capsule
    QLinearGradient bg(r.topLeft(), r.bottomLeft());
    bg.setColorAt(0.0, QColor(32, 42, 56, 245));
    bg.setColorAt(1.0, QColor(14, 20, 30, 250));
    p.setBrush(bg);
    p.setPen(QPen(QColor(115, 134, 158, 210), 1.4));
    p.drawRoundedRect(r, rad, rad);

    // Spinning gold coin icon on left
    const qreal coinR = hiRes ? 11.5 : 9.0;
    const qreal coinCx = x + (hiRes ? 20.0 : 16.0);
    const qreal coinCy = y + h * 0.5;
    const qreal spin = std::max<qreal>(0.42, std::abs(std::cos(animTime * 2.2f)));

    QRadialGradient cg(coinCx - 3.0, coinCy - 3.0, coinR * 1.25);
    cg.setColorAt(0.0, QColor(255, 248, 185));
    cg.setColorAt(0.55, QColor(255, 192, 22));
    cg.setColorAt(1.0, QColor(208, 108, 0));
    p.setBrush(cg);
    p.setPen(QPen(QColor(130, 60, 0), 1.3));
    p.drawEllipse(QPointF(coinCx, coinCy), coinR * spin, coinR);
    if (spin > 0.55) {
        p.setFont(makeUiFont(hiRes ? 12 : 9, true, false));
        p.setPen(QColor(112, 54, 0));
        p.drawText(QRectF(coinCx - coinR, coinCy - coinR, coinR * 2.0, coinR * 2.0), Qt::AlignCenter, "$");
    }

    // Golden '+' square cap on right
    const qreal plusSize = h - 6.0;
    QRectF plusR(x + w - plusSize - 3.0, y + 3.0, plusSize, plusSize);
    QLinearGradient pg(plusR.topLeft(), plusR.bottomLeft());
    pg.setColorAt(0.0, QColor(255, 204, 52));
    pg.setColorAt(1.0, QColor(232, 130, 12));
    p.setBrush(pg);
    p.setPen(QPen(QColor(255, 232, 145, 200), 1.0));
    p.drawRoundedRect(plusR, 7.0, 7.0);
    p.setPen(QPen(QColor(24, 18, 8), hiRes ? 2.6 : 2.0, Qt::SolidLine, Qt::RoundCap));
    const qreal pcx = plusR.center().x();
    const qreal pcy = plusR.center().y();
    const qreal pr = hiRes ? 5.5 : 4.0;
    p.drawLine(QPointF(pcx - pr, pcy), QPointF(pcx + pr, pcy));
    p.drawLine(QPointF(pcx, pcy - pr), QPointF(pcx, pcy + pr));

    // Coin count
    const QString coinStr = QString::fromStdString(UIComponents::formatNumber(coins));
    QFont cf = makeUiFont(hiRes ? 16 : 13, true, false);
    p.setFont(cf);
    QRectF txtR(coinCx + coinR + 8.0, y, plusR.left() - (coinCx + coinR + 12.0), h);
    p.setPen(QColor(4, 8, 14, 190));
    p.drawText(txtR.translated(1.0, 1.0), Qt::AlignLeft | Qt::AlignVCenter, coinStr);
    p.setPen(QColor(255, 204, 48));
    p.drawText(txtR, Qt::AlignLeft | Qt::AlignVCenter, coinStr);
}

void drawNavPillButton(QPainter& p, const RetroButton& btn, bool hiRes) {
    const QRectF r(btn.x(), btn.y() + (btn.isPressed() ? 1.0 : 0.0), btn.width(), btn.height());
    const qreal rad = r.height() * 0.36;

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(4, 8, 14, 130));
    p.drawRoundedRect(r.translated(0.0, 2.0), rad, rad);

    QLinearGradient bg(r.topLeft(), r.bottomLeft());
    if (!btn.isEnabled()) {
        bg.setColorAt(0.0, QColor(24, 33, 46, 175));
        bg.setColorAt(1.0, QColor(14, 20, 30, 185));
    } else if (btn.isHovered()) {
        bg.setColorAt(0.0, QColor(52, 70, 94, 240));
        bg.setColorAt(1.0, QColor(26, 36, 52, 245));
    } else {
        bg.setColorAt(0.0, QColor(34, 46, 64, 230));
        bg.setColorAt(1.0, QColor(16, 23, 35, 240));
    }
    p.setBrush(bg);
    QColor borderCol = !btn.isEnabled() ? QColor(52, 68, 88, 140)
                     : (btn.isHovered() ? QColor(135, 175, 215, 220) : QColor(88, 112, 140, 190));
    p.setPen(QPen(borderCol, 1.2));
    p.drawRoundedRect(r, rad, rad);

    p.setFont(makeUiFont(hiRes ? 12 : 10, true, false));
    p.setPen(btn.isEnabled() ? QColor(235, 243, 252) : QColor(102, 122, 145));
    p.drawText(r, Qt::AlignCenter, QString::fromStdString(btn.text()));
}

void drawVectorBiomeIcon(QPainter& p, qreal cx, qreal cy, qreal sz, int stageIdx) {
    p.save();
    const qreal r = sz * 0.5;
    switch (stageIdx) {
        case 0: { // Countryside: Pine / Oak tree
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(130, 82, 46));
            p.drawRect(QRectF(cx - r * 0.18, cy + r * 0.2, r * 0.36, r * 0.65));
            QPolygonF crown;
            crown << QPointF(cx, cy - r * 0.9)
                  << QPointF(cx + r * 0.78, cy + r * 0.32)
                  << QPointF(cx - r * 0.78, cy + r * 0.32);
            p.setBrush(QColor(74, 212, 102));
            p.drawPolygon(crown);
            p.setBrush(QColor(46, 168, 76));
            p.drawEllipse(QPointF(cx, cy - r * 0.05), r * 0.56, r * 0.44);
            break;
        }
        case 1: { // Desert: Saguaro Cactus
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(64, 206, 98));
            p.drawRoundedRect(QRectF(cx - r * 0.22, cy - r * 0.82, r * 0.44, r * 1.64), r * 0.2, r * 0.2);
            p.drawRoundedRect(QRectF(cx - r * 0.74, cy - r * 0.35, r * 0.32, r * 0.65), r * 0.14, r * 0.14);
            p.drawRect(QRectF(cx - r * 0.58, cy + r * 0.06, r * 0.42, r * 0.24));
            p.drawRoundedRect(QRectF(cx + r * 0.42, cy - r * 0.52, r * 0.32, r * 0.65), r * 0.14, r * 0.14);
            p.drawRect(QRectF(cx + r * 0.16, cy - r * 0.10, r * 0.42, r * 0.24));
            break;
        }
        case 2: { // Arctic: Crisp Snowflake
            p.setPen(QPen(QColor(148, 228, 255), 1.9, Qt::SolidLine, Qt::RoundCap));
            for (int a = 0; a < 3; ++a) {
                qreal ang = a * 1.04719755;
                qreal dx = std::cos(ang) * r * 0.82;
                qreal dy = std::sin(ang) * r * 0.82;
                p.drawLine(QPointF(cx - dx, cy - dy), QPointF(cx + dx, cy + dy));
            }
            p.setBrush(QColor(224, 248, 255));
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(cx, cy), r * 0.22, r * 0.22);
            break;
        }
        case 3: { // Mountain: Snowcapped Peak
            QPolygonF peak;
            peak << QPointF(cx, cy - r * 0.85) << QPointF(cx + r * 0.88, cy + r * 0.78) << QPointF(cx - r * 0.88, cy + r * 0.78);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(120, 144, 156));
            p.drawPolygon(peak);
            QPolygonF cap;
            cap << QPointF(cx, cy - r * 0.85) << QPointF(cx + r * 0.36, cy - r * 0.18) << QPointF(cx, cy - r * 0.30) << QPointF(cx - r * 0.36, cy - r * 0.18);
            p.setBrush(QColor(240, 246, 252));
            p.drawPolygon(cap);
            break;
        }
        case 4: { // Moon: Cratered Moon
            p.setPen(QPen(QColor(220, 232, 244), 1.2));
            p.setBrush(QColor(176, 190, 197));
            p.drawEllipse(QPointF(cx, cy), r * 0.78, r * 0.78);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(110, 126, 138));
            p.drawEllipse(QPointF(cx - r * 0.24, cy - r * 0.18), r * 0.18, r * 0.18);
            p.drawEllipse(QPointF(cx + r * 0.26, cy + r * 0.20), r * 0.24, r * 0.24);
            break;
        }
        case 5: { // Volcano: Erupting Caldera
            QPolygonF vol;
            vol << QPointF(cx - r * 0.30, cy - r * 0.30) << QPointF(cx + r * 0.30, cy - r * 0.30)
                << QPointF(cx + r * 0.86, cy + r * 0.78) << QPointF(cx - r * 0.86, cy + r * 0.78);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(92, 64, 58));
            p.drawPolygon(vol);
            p.setBrush(QColor(255, 87, 34));
            p.drawEllipse(QPointF(cx, cy - r * 0.42), r * 0.32, r * 0.24);
            p.setBrush(QColor(255, 213, 79));
            p.drawEllipse(QPointF(cx, cy - r * 0.68), r * 0.16, r * 0.16);
            break;
        }
        case 6: { // Neon Highway: Synthwave Grid Diamond
            p.setPen(QPen(QColor(0, 229, 255), 1.8));
            p.setBrush(QColor(106, 27, 154, 180));
            QPolygonF d;
            d << QPointF(cx, cy - r * 0.82) << QPointF(cx + r * 0.82, cy)
              << QPointF(cx, cy + r * 0.82) << QPointF(cx - r * 0.82, cy);
            p.drawPolygon(d);
            break;
        }
        case 7: { // Super Countryside: Twin Peaks + Star
            QPolygonF p1;
            p1 << QPointF(cx - r * 0.85, cy + r * 0.75) << QPointF(cx - r * 0.25, cy - r * 0.55)
               << QPointF(cx + r * 0.25, cy + r * 0.20) << QPointF(cx + r * 0.55, cy - r * 0.78)
               << QPointF(cx + r * 0.90, cy + r * 0.75);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0, 230, 118));
            p.drawPolygon(p1);
            break;
        }
        default: { // Seasons: 4-Quadrant Leaf
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(129, 199, 132)); p.drawRoundedRect(QRectF(cx - r * 0.75, cy - r * 0.75, r * 0.68, r * 0.68), 2, 2);
            p.setBrush(QColor(255, 213, 79));  p.drawRoundedRect(QRectF(cx + r * 0.07, cy - r * 0.75, r * 0.68, r * 0.68), 2, 2);
            p.setBrush(QColor(255, 112, 67));  p.drawRoundedRect(QRectF(cx - r * 0.75, cy + r * 0.07, r * 0.68, r * 0.68), 2, 2);
            p.setBrush(QColor(224, 247, 250)); p.drawRoundedRect(QRectF(cx + r * 0.07, cy + r * 0.07, r * 0.68, r * 0.68), 2, 2);
            break;
        }
    }
    p.restore();
}

void drawTrophyIcon(QPainter& p, qreal cx, qreal cy, qreal sz) {
    p.save();
    const qreal r = sz * 0.5;
    p.setPen(QPen(QColor(255, 193, 24), 1.4));
    p.setBrush(Qt::NoBrush);
    // Handles
    p.drawArc(QRectF(cx - r * 0.95, cy - r * 0.62, r * 0.55, r * 0.65), 90 * 16, 180 * 16);
    p.drawArc(QRectF(cx + r * 0.40, cy - r * 0.62, r * 0.55, r * 0.65), -90 * 16, 180 * 16);
    // Cup
    QLinearGradient cupGrad(cx, cy - r * 0.8, cx, cy + r * 0.35);
    cupGrad.setColorAt(0.0, QColor(255, 232, 102));
    cupGrad.setColorAt(1.0, QColor(232, 148, 12));
    p.setPen(Qt::NoPen);
    p.setBrush(cupGrad);
    QPolygonF cup;
    cup << QPointF(cx - r * 0.62, cy - r * 0.75)
        << QPointF(cx + r * 0.62, cy - r * 0.75)
        << QPointF(cx + r * 0.42, cy + r * 0.20)
        << QPointF(cx - r * 0.42, cy + r * 0.20);
    p.drawPolygon(cup);
    // Stem & Base
    p.drawRect(QRectF(cx - r * 0.14, cy + r * 0.18, r * 0.28, r * 0.42));
    p.drawRoundedRect(QRectF(cx - r * 0.48, cy + r * 0.56, r * 0.96, r * 0.28), 1.5, 1.5);
    p.restore();
}

void drawPlayActionButton(QPainter& p, const RetroButton& btn, bool unlocked, bool hiRes) {
    const qreal pressDy = (btn.isEnabled() && btn.isPressed()) ? 2.0 : 0.0;
    const QRectF r(btn.x(), btn.y() + pressDy, btn.width(), btn.height());
    const qreal rad = hiRes ? 11.0 : 9.0;

    // Drop shadow
    if (!btn.isPressed()) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(3, 8, 14, 155));
        p.drawRoundedRect(r.translated(0.0, 3.0), rad, rad);
    }

    QLinearGradient bg(r.topLeft(), r.bottomLeft());
    QColor borderCol;
    if (!btn.isEnabled()) {
        bg.setColorAt(0.0, QColor(42, 54, 68, 235));
        bg.setColorAt(1.0, QColor(24, 32, 44, 245));
        borderCol = QColor(72, 90, 110, 180);
    } else if (unlocked) {
        int lift = btn.isHovered() ? 22 : 0;
        bg.setColorAt(0.0, QColor(std::min(255, 78 + lift), std::min(255, 224 + lift), std::min(255, 92 + lift)));
        bg.setColorAt(0.48, QColor(std::min(255, 42 + lift), std::min(255, 194 + lift), std::min(255, 58 + lift)));
        bg.setColorAt(1.0, QColor(22, 138, 38));
        borderCol = QColor(140, 255, 148, 210);
    } else {
        int lift = btn.isHovered() ? 20 : 0;
        bg.setColorAt(0.0, QColor(255, std::min(255, 206 + lift), std::min(255, 52 + lift)));
        bg.setColorAt(0.55, QColor(245, std::min(255, 156 + lift), 16));
        bg.setColorAt(1.0, QColor(204, 108, 6));
        borderCol = QColor(255, 232, 138, 220);
    }
    p.setBrush(bg);
    p.setPen(QPen(borderCol, 1.5));
    p.drawRoundedRect(r, rad, rad);

    // Top glossy highlight band
    if (btn.isEnabled() && !btn.isPressed()) {
        QPainterPath clip;
        clip.addRoundedRect(r.adjusted(1.5, 1.5, -1.5, -1.5), rad - 1.5, rad - 1.5);
        p.save();
        p.setClipPath(clip);
        QLinearGradient gloss(r.topLeft(), QPointF(r.left(), r.top() + r.height() * 0.48));
        gloss.setColorAt(0.0, QColor(255, 255, 255, 82));
        gloss.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(gloss);
        p.drawRect(QRectF(r.left(), r.top(), r.width(), r.height() * 0.48));
        p.restore();
    }

    // Keycap badge [ENTER] on right for unlocked buttons
    qreal keyReserved = 0.0;
    if (unlocked && !btn.keyHint().empty()) {
        const qreal kw = hiRes ? 50.0 : 40.0;
        const qreal kh = hiRes ? 22.0 : 18.0;
        QRectF kr(r.right() - kw - (hiRes ? 12.0 : 8.0), r.center().y() - kh * 0.5, kw, kh);
        p.setBrush(QColor(8, 16, 26, 232));
        p.setPen(QPen(QColor(40, 210, 245, 210), 1.3));
        p.drawRoundedRect(kr, 5.0, 5.0);
        p.setFont(makeUiFont(hiRes ? 10 : 8, true, false));
        p.setPen(QColor(220, 244, 255));
        p.drawText(kr, Qt::AlignCenter, QString::fromStdString(btn.keyHint()));
        keyReserved = kw + (hiRes ? 12.0 : 8.0);
    }

    // Play triangle icon or padlock + label
    const QString label = QString::fromStdString(btn.text());
    QFont bf = makeUiFont(hiRes ? 17 : 14, true, false);
    QFontMetrics fm(bf);
    int tw = fm.horizontalAdvance(label);
    const qreal iconSz = hiRes ? 13.0 : 10.0;
    const qreal iconGap = hiRes ? 9.0 : 7.0;
    const qreal contentW = iconSz + iconGap + tw;
    const qreal centerX = r.left() + (r.width() - (unlocked ? keyReserved * 0.35 : 0.0)) * 0.5;
    const qreal startX = centerX - contentW * 0.5;
    const qreal cy = r.center().y();

    QColor fg = !btn.isEnabled() ? QColor(126, 146, 168)
              : (unlocked ? QColor(252, 255, 252) : QColor(22, 16, 6));

    if (unlocked) {
        // White play triangle
        QPolygonF tri;
        tri << QPointF(startX, cy - iconSz * 0.52)
            << QPointF(startX + iconSz * 0.88, cy)
            << QPointF(startX, cy + iconSz * 0.52);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(6, 36, 12, 130));
        p.drawPolygon(tri.translated(1.0, 1.5));
        p.setBrush(fg);
        p.drawPolygon(tri);
    } else {
        // Padlock icon
        p.setPen(QPen(fg, 1.8));
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(startX + 1.5, cy - iconSz * 0.62, iconSz - 3.0, iconSz * 0.72), 0, 180 * 16);
        p.setPen(Qt::NoPen);
        p.setBrush(fg);
        p.drawRoundedRect(QRectF(startX, cy - iconSz * 0.15, iconSz, iconSz * 0.68), 2.0, 2.0);
    }

    p.setFont(bf);
    QRectF tr(startX + iconSz + iconGap, r.top(), tw + 10.0, r.height());
    if (unlocked) {
        p.setPen(QColor(5, 38, 12, 160));
        p.drawText(tr.translated(1.0, 1.5), Qt::AlignLeft | Qt::AlignVCenter, label);
    }
    p.setPen(fg);
    p.drawText(tr, Qt::AlignLeft | Qt::AlignVCenter, label);
}

} // namespace

StageSelectScreen::StageSelectScreen()
    : m_width(Theme::VIRTUAL_WIDTH)
    , m_height(Theme::VIRTUAL_HEIGHT)
    , m_animTime(0.0f)
    , m_page(0)
    , m_selectedStageIdx(1)
    , m_hoveredCardCol(-1)
    , m_btnBack(20, 14, 142, 38, "< MENU", 0xFF37474F)
    , m_btnPrevPage(0, 0, 88, 30, "< PREV", 0xFF263238)
    , m_btnNextPage(0, 0, 88, 30, "NEXT >", 0xFF263238)
    , m_btnPrevLevel(0, 0, 78, 30, "LVL <", 0xFF263238)
    , m_btnNextLevel(0, 0, 78, 30, "LVL >", 0xFF263238)
{
    m_btnBack.setKeyHint("ESC");
    for (int i = 0; i < 9; ++i) {
        m_btnStageAction[i] = RetroButton(0, 0, 310, 50, "PLAY", Theme::GREEN_GAS);
        m_btnStageAction[i].setKeyHint("ENTER");
        std::string sId = s_stages[i].id;
        m_btnStageAction[i].setOnClick([this, sId, i]() {
            m_selectedStageIdx = i;
            if (m_onSelectStage) m_onSelectStage(sId, m_selectedLevel);
        });
    }

    setDimensions(m_width, m_height);
}

int StageSelectScreen::cardX(int col) const {
    int clamped = std::clamp(col, 0, 2);
    return m_cardStartX + clamped * (m_cardW + m_cardGap);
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

    const bool hiRes = (width >= 1200 && height >= 700);

    m_btnBack.setPosition(hiRes ? 28 : 16, hiRes ? 16 : 10);
    m_btnBack.setSize(hiRes ? 142 : 114, hiRes ? 38 : 30);

    int cx = m_width / 2;
    int navY = hiRes ? 72 : 54;
    int navH = hiRes ? 30 : 24;
    int centerGap = hiRes ? 256 : 206;
    int pageBtnW = hiRes ? 88 : 72;
    int lvlBtnW = hiRes ? 78 : 64;
    int btnGap = hiRes ? 16 : 10;

    m_btnPrevPage.setPosition(cx - centerGap / 2 - pageBtnW, navY);
    m_btnPrevPage.setSize(pageBtnW, navH);
    m_btnNextPage.setPosition(cx + centerGap / 2, navY);
    m_btnNextPage.setSize(pageBtnW, navH);

    m_btnPrevLevel.setPosition(m_btnPrevPage.x() - btnGap - lvlBtnW, navY);
    m_btnPrevLevel.setSize(lvlBtnW, navH);
    m_btnNextLevel.setPosition(m_btnNextPage.x() + m_btnNextPage.width() + btnGap, navY);
    m_btnNextLevel.setSize(lvlBtnW, navH);

    m_cardW = hiRes ? 344 : 284;
    m_cardGap = hiRes ? 28 : 18;
    int totalCardsW = 3 * m_cardW + 2 * m_cardGap;
    m_cardStartX = (m_width - totalCardsW) / 2;
    m_cardY = hiRes ? 122 : 92;
    m_cardH = hiRes ? 536 : 424;

    int padX = hiRes ? 16 : 12;
    int btnW = m_cardW - padX * 2;
    int btnH = hiRes ? 50 : 42;
    int btnY = m_cardY + m_cardH - btnH - (hiRes ? 18 : 16);

    for (int i = 0; i < 3; ++i) {
        int x = cardX(i) + padX;
        m_btnStageAction[i].setPosition(x, btnY);
        m_btnStageAction[i].setSize(btnW, btnH);

        m_btnStageAction[i + 3].setPosition(x, btnY);
        m_btnStageAction[i + 3].setSize(btnW, btnH);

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

    m_hoveredCardCol = -1;
    for (int i = 0; i < 3; ++i) {
        int x = cardX(i);
        if (px >= x && px < x + m_cardW && py >= m_cardY && py < m_cardY + m_cardH) {
            m_hoveredCardCol = i;
        }
    }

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
    for (int i = 0; i < 3; ++i) {
        int idx = startIdx + i;
        const std::string& sId = s_stages[idx].id;
        if (!m_multiplayerFlow && !profile.isStageUnlocked(sId) && m_btnStageAction[idx].contains(px, py)) {
            m_selectedStageIdx = idx;
            if (profile.unlockStageWithCoins(sId)) {
                m_btnStageAction[idx].setText("PLAY");
                m_btnStageAction[idx].setBaseColor(Theme::GREEN_GAS);
            }
            return true;
        }
        if (m_btnStageAction[idx].onMouseDown(px, py)) {
            m_selectedStageIdx = idx;
            return true;
        }
        // Clicking the card body selects that stage card
        int x = cardX(i);
        if (px >= x && px < x + m_cardW && py >= m_cardY && py < m_cardY + m_cardH) {
            m_selectedStageIdx = idx;
            return true;
        }
    }

    return false;
}

void StageSelectScreen::onMouseUp(int px, int py) {
    m_btnBack.onMouseUp(px, py);

    if (m_btnPrevPage.isPressed() && m_btnPrevPage.contains(px, py)) {
        m_page = std::max(0, m_page - 1);
        m_selectedStageIdx = m_page * 3 + 1;
    }
    m_btnPrevPage.onMouseUp(px, py);

    if (m_btnNextPage.isPressed() && m_btnNextPage.contains(px, py)) {
        m_page = std::min(2, m_page + 1);
        m_selectedStageIdx = m_page * 3 + 1;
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

void StageSelectScreen::drawBackdrop(Graphics::Framebuffer& fb) {
    QPainter p(&fb.getImage());
    p.setRenderHint(QPainter::Antialiasing, true);

    // 1. Deep twilight sky gradient
    QLinearGradient sky(0, 0, 0, m_height);
    sky.setColorAt(0.0, QColor(7, 15, 28));
    sky.setColorAt(0.32, QColor(18, 42, 78));
    sky.setColorAt(0.62, QColor(36, 70, 108));
    sky.setColorAt(0.84, QColor(34, 48, 66));
    sky.setColorAt(1.0, QColor(14, 20, 28));
    p.fillRect(0, 0, m_width, m_height, sky);

    // 2. Subtle warm twilight horizon glow on left and right edges
    QRadialGradient leftGlow(m_width * 0.08, m_height * 0.62, m_width * 0.28);
    leftGlow.setColorAt(0.0, QColor(245, 162, 92, 65));
    leftGlow.setColorAt(1.0, QColor(245, 162, 92, 0));
    p.fillRect(0, 0, m_width, m_height, leftGlow);

    QRadialGradient rightGlow(m_width * 0.92, m_height * 0.64, m_width * 0.28);
    rightGlow.setColorAt(0.0, QColor(245, 168, 96, 60));
    rightGlow.setColorAt(1.0, QColor(245, 168, 96, 0));
    p.fillRect(0, 0, m_width, m_height, rightGlow);

    // 3. Soft twilight stars in upper sky + glowing full moon on Page 2
    p.setPen(Qt::NoPen);
    for (int s = 0; s < 40; ++s) {
        qreal sx = std::fmod(s * 97.3 + 23.0, static_cast<qreal>(m_width));
        qreal sy = std::fmod(s * 53.7 + 14.0, static_cast<qreal>(m_height * 0.42));
        qreal twinkle = 0.55 + 0.45 * std::sin(m_animTime * 1.8f + s * 0.9f);
        p.setBrush(QColor(215, 236, 255, static_cast<int>(145 * twinkle)));
        qreal r = (s % 4 == 0) ? 1.8 : 1.1;
        p.drawEllipse(QPointF(sx, sy), r, r);
    }

    if (m_page == 1) {
        // Moonlit sky glow & cratered full moon on upper-left margin
        const qreal moonX = m_width * 0.044;
        const qreal moonY = m_height * 0.21;
        const qreal moonR = (m_height >= 700) ? 24.0 : 18.0;
        QRadialGradient moonHalo(moonX, moonY, moonR * 3.2);
        moonHalo.setColorAt(0.0, QColor(180, 224, 255, 115));
        moonHalo.setColorAt(0.45, QColor(120, 182, 240, 40));
        moonHalo.setColorAt(1.0, QColor(80, 140, 210, 0));
        p.setBrush(moonHalo);
        p.drawEllipse(QPointF(moonX, moonY), moonR * 3.2, moonR * 3.2);

        QRadialGradient moonBody(moonX - moonR * 0.25, moonY - moonR * 0.25, moonR * 1.15);
        moonBody.setColorAt(0.0, QColor(246, 252, 255));
        moonBody.setColorAt(0.65, QColor(202, 224, 244));
        moonBody.setColorAt(1.0, QColor(148, 178, 210));
        p.setBrush(moonBody);
        p.drawEllipse(QPointF(moonX, moonY), moonR, moonR);

        p.setBrush(QColor(135, 166, 198, 95));
        p.drawEllipse(QPointF(moonX - moonR * 0.28, moonY - moonR * 0.14), moonR * 0.24, moonR * 0.20);
        p.drawEllipse(QPointF(moonX + moonR * 0.24, moonY + moonR * 0.22), moonR * 0.30, moonR * 0.24);
        p.drawEllipse(QPointF(moonX + moonR * 0.16, moonY - moonR * 0.34), moonR * 0.14, moonR * 0.12);
    } else if (m_page == 2) {
        // Subtle synthwave violet atmosphere on Page 3
        QRadialGradient neonGlow(m_width * 0.22, m_height * 0.50, m_width * 0.42);
        neonGlow.setColorAt(0.0, QColor(186, 48, 242, 48));
        neonGlow.setColorAt(1.0, QColor(186, 48, 242, 0));
        p.fillRect(0, 0, m_width, m_height, neonGlow);
    }

    // 4. Distant mountain silhouettes framing the left and right edges
    QPainterPath farMtn;
    farMtn.moveTo(0, m_height);
    farMtn.lineTo(0, m_height * 0.46);
    farMtn.lineTo(m_width * 0.12, m_height * 0.38);
    farMtn.lineTo(m_width * 0.24, m_height * 0.52);
    farMtn.lineTo(m_width * 0.42, m_height * 0.58);
    farMtn.lineTo(m_width * 0.62, m_height * 0.55);
    farMtn.lineTo(m_width * 0.80, m_height * 0.44);
    farMtn.lineTo(m_width * 0.91, m_height * 0.35);
    farMtn.lineTo(m_width, m_height * 0.44);
    farMtn.lineTo(m_width, m_height);
    farMtn.closeSubpath();

    QLinearGradient mtnGrad(0, m_height * 0.35, 0, m_height);
    mtnGrad.setColorAt(0.0, QColor(34, 52, 78, 220));
    mtnGrad.setColorAt(1.0, QColor(14, 22, 34, 245));
    p.setBrush(mtnGrad);
    p.drawPath(farMtn);

    // 5. Pine tree silhouettes on far left and far right margins
    auto drawPine = [&](qreal tx, qreal baseY, qreal h) {
        p.setBrush(QColor(11, 20, 30, 235));
        for (int tier = 0; tier < 3; ++tier) {
            qreal ty = baseY - h * (0.35 + tier * 0.28);
            qreal tw = h * (0.30 - tier * 0.06);
            QPolygonF tri;
            tri << QPointF(tx, ty - h * 0.32) << QPointF(tx + tw, ty + h * 0.14) << QPointF(tx - tw, ty + h * 0.14);
            p.drawPolygon(tri);
        }
    };
    drawPine(m_width * 0.03, m_height * 0.90, m_height * 0.30);
    drawPine(m_width * 0.07, m_height * 0.93, m_height * 0.24);
    drawPine(m_width * 0.93, m_height * 0.92, m_height * 0.25);
    drawPine(m_width * 0.97, m_height * 0.89, m_height * 0.33);

    // 6. Dark rocky foreground floor strip
    QLinearGradient fg(0, m_height * 0.82, 0, m_height);
    fg.setColorAt(0.0, QColor(18, 26, 36, 0));
    fg.setColorAt(0.55, QColor(14, 20, 28, 215));
    fg.setColorAt(1.0, QColor(8, 12, 18, 250));
    p.fillRect(0, static_cast<int>(m_height * 0.82), m_width, m_height, fg);

    // 7. Subtle top header vignette band so title & buttons stay crisp
    QLinearGradient topVig(0, 0, 0, m_height * 0.20);
    topVig.setColorAt(0.0, QColor(4, 8, 16, 205));
    topVig.setColorAt(1.0, QColor(4, 8, 16, 0));
    p.fillRect(0, 0, m_width, static_cast<int>(m_height * 0.20), topVig);
}

void StageSelectScreen::drawStageThumbnail(Graphics::Framebuffer& fb, int x, int y, int w, int h, int stageIdx) {
    QPainter p(&fb.getImage());
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r(x, y, w, h);
    QPainterPath clip;
    clip.addRoundedRect(r, 8.0, 8.0);
    p.setClipPath(clip);

    if (stageIdx == 0) {
        // COUNTRYSIDE: Vivid sky, soft clouds, sunlit rolling emerald hills, stylized oak tree
        QLinearGradient sky(x, y, x, y + h);
        sky.setColorAt(0.0, QColor(28, 142, 232));
        sky.setColorAt(0.58, QColor(118, 204, 250));
        sky.setColorAt(1.0, QColor(196, 238, 255));
        p.fillRect(r, sky);

        // Soft clouds
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 210));
        p.drawEllipse(QPointF(x + w * 0.20, y + h * 0.22), w * 0.11, h * 0.10);
        p.drawEllipse(QPointF(x + w * 0.28, y + h * 0.24), w * 0.08, h * 0.08);
        p.drawEllipse(QPointF(x + w * 0.72, y + h * 0.28), w * 0.10, h * 0.09);

        // Distant blue-green hill
        QPainterPath farHill;
        farHill.moveTo(x, y + h);
        farHill.lineTo(x, y + h * 0.62);
        farHill.cubicTo(x + w * 0.30, y + h * 0.44, x + w * 0.62, y + h * 0.72, x + w, y + h * 0.46);
        farHill.lineTo(x + w, y + h);
        farHill.closeSubpath();
        p.setBrush(QColor(72, 168, 92));
        p.drawPath(farHill);

        // Mid sunlit emerald hill
        QPainterPath midHill;
        midHill.moveTo(x, y + h);
        midHill.lineTo(x, y + h * 0.68);
        midHill.cubicTo(x + w * 0.28, y + h * 0.56, x + w * 0.64, y + h * 0.80, x + w, y + h * 0.52);
        midHill.lineTo(x + w, y + h);
        midHill.closeSubpath();
        QLinearGradient mg(x, y + h * 0.5, x, y + h);
        mg.setColorAt(0.0, QColor(138, 214, 58));
        mg.setColorAt(1.0, QColor(42, 134, 42));
        p.setBrush(mg);
        p.drawPath(midHill);

        // Foreground lush curve
        QPainterPath fgHill;
        fgHill.moveTo(x, y + h);
        fgHill.lineTo(x, y + h * 0.76);
        fgHill.cubicTo(x + w * 0.36, y + h * 0.68, x + w * 0.70, y + h * 0.88, x + w, y + h * 0.74);
        fgHill.lineTo(x + w, y + h);
        fgHill.closeSubpath();
        p.setBrush(QColor(34, 114, 38));
        p.drawPath(fgHill);

        // Iconic leafy oak tree on left hill
        qreal tx = x + w * 0.20;
        qreal ty = y + h * 0.68;
        p.setBrush(QColor(102, 64, 38));
        p.drawRect(QRectF(tx - 3.5, ty - h * 0.22, 7.0, h * 0.26));
        p.setBrush(QColor(46, 148, 44));
        p.drawEllipse(QPointF(tx, ty - h * 0.28), h * 0.19, h * 0.16);
        p.setBrush(QColor(126, 208, 56));
        p.drawEllipse(QPointF(tx - 4.0, ty - h * 0.33), h * 0.13, h * 0.11);
    } else if (stageIdx == 1) {
        // DESERT: Warm sunset sky, glowing sun, layered golden dunes, distant red-rock mesa
        QLinearGradient sky(x, y, x, y + h);
        sky.setColorAt(0.0, QColor(214, 92, 24));
        sky.setColorAt(0.55, QColor(250, 166, 62));
        sky.setColorAt(1.0, QColor(255, 214, 118));
        p.fillRect(r, sky);

        // Glowing desert sun
        qreal sunX = x + w * 0.30;
        qreal sunY = y + h * 0.34;
        QRadialGradient sg(sunX, sunY, h * 0.28);
        sg.setColorAt(0.0, QColor(255, 252, 205, 255));
        sg.setColorAt(0.45, QColor(255, 224, 118, 175));
        sg.setColorAt(1.0, QColor(255, 180, 60, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(sg);
        p.drawEllipse(QPointF(sunX, sunY), h * 0.28, h * 0.28);
        p.setBrush(QColor(255, 244, 176));
        p.drawEllipse(QPointF(sunX, sunY), h * 0.11, h * 0.11);

        // Distant red-rock mesa / butte on right
        QPolygonF mesa;
        mesa << QPointF(x + w * 0.64, y + h * 0.72)
             << QPointF(x + w * 0.70, y + h * 0.36)
             << QPointF(x + w * 0.84, y + h * 0.36)
             << QPointF(x + w * 0.89, y + h * 0.52)
             << QPointF(x + w * 0.96, y + h * 0.72);
        p.setBrush(QColor(178, 76, 30));
        p.drawPolygon(mesa);

        // Layered dunes
        QPainterPath dune1;
        dune1.moveTo(x, y + h);
        dune1.lineTo(x, y + h * 0.64);
        dune1.cubicTo(x + w * 0.25, y + h * 0.48, x + w * 0.56, y + h * 0.68, x + w, y + h * 0.58);
        dune1.lineTo(x + w, y + h);
        dune1.closeSubpath();
        p.setBrush(QColor(236, 134, 34));
        p.drawPath(dune1);

        QPainterPath dune2;
        dune2.moveTo(x, y + h);
        dune2.lineTo(x, y + h * 0.82);
        dune2.cubicTo(x + w * 0.32, y + h * 0.62, x + w * 0.65, y + h * 0.86, x + w, y + h * 0.70);
        dune2.lineTo(x + w, y + h);
        dune2.closeSubpath();
        QLinearGradient dg(x, y + h * 0.65, x, y + h);
        dg.setColorAt(0.0, QColor(198, 86, 18));
        dg.setColorAt(1.0, QColor(128, 44, 12));
        p.setBrush(dg);
        p.drawPath(dune2);
    } else if (stageIdx == 2) {
        // ARCTIC: Deep polar night sky, glowing aurora borealis ribbons, crisp faceted snow peaks
        QLinearGradient sky(x, y, x, y + h);
        sky.setColorAt(0.0, QColor(10, 24, 54));
        sky.setColorAt(0.55, QColor(20, 62, 108));
        sky.setColorAt(1.0, QColor(62, 148, 198));
        p.fillRect(r, sky);

        // Aurora borealis ribbons
        QPainterPath aurora;
        aurora.moveTo(x + w * 0.36, y + h * 0.45);
        aurora.cubicTo(x + w * 0.54, y + h * 0.08, x + w * 0.72, y + h * 0.32, x + w * 0.98, y + h * 0.08);
        aurora.lineTo(x + w, y + h * 0.38);
        aurora.cubicTo(x + w * 0.74, y + h * 0.52, x + w * 0.55, y + h * 0.26, x + w * 0.36, y + h * 0.60);
        aurora.closeSubpath();
        QLinearGradient ag(x + w * 0.4, y, x + w * 0.9, y + h * 0.5);
        ag.setColorAt(0.0, QColor(42, 245, 178, 165));
        ag.setColorAt(0.55, QColor(56, 216, 255, 145));
        ag.setColorAt(1.0, QColor(124, 92, 255, 90));
        p.setPen(Qt::NoPen);
        p.setBrush(ag);
        p.drawPath(aurora);

        // Snow-covered faceted mountain peak
        QPolygonF mtnLight;
        mtnLight << QPointF(x + w * 0.04, y + h * 0.82)
                 << QPointF(x + w * 0.36, y + h * 0.22)
                 << QPointF(x + w * 0.50, y + h * 0.82);
        p.setBrush(QColor(232, 246, 255));
        p.drawPolygon(mtnLight);

        QPolygonF mtnShadow;
        mtnShadow << QPointF(x + w * 0.36, y + h * 0.22)
                  << QPointF(x + w * 0.74, y + h * 0.82)
                  << QPointF(x + w * 0.46, y + h * 0.82);
        p.setBrush(QColor(92, 152, 198));
        p.drawPolygon(mtnShadow);

        // Icy glacial foreground
        QPainterPath ice;
        ice.moveTo(x, y + h);
        ice.lineTo(x, y + h * 0.76);
        ice.cubicTo(x + w * 0.32, y + h * 0.68, x + w * 0.68, y + h * 0.82, x + w, y + h * 0.72);
        ice.lineTo(x + w, y + h);
        ice.closeSubpath();
        QLinearGradient ig(x, y + h * 0.70, x, y + h);
        ig.setColorAt(0.0, QColor(168, 226, 248));
        ig.setColorAt(1.0, QColor(68, 148, 192));
        p.setBrush(ig);
        p.drawPath(ice);
    } else if (stageIdx == 3) {
        // MOUNTAIN: Bright alpine sky, soft clouds, dramatic snow-capped mountain peak & pine forests
        QLinearGradient sky(x, y, x, y + h);
        sky.setColorAt(0.0, QColor(24, 114, 212));
        sky.setColorAt(0.55, QColor(98, 182, 246));
        sky.setColorAt(1.0, QColor(196, 232, 255));
        p.fillRect(r, sky);

        // Soft alpine clouds
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 200));
        p.drawEllipse(QPointF(x + w * 0.78, y + h * 0.22), w * 0.10, h * 0.08);
        p.drawEllipse(QPointF(x + w * 0.86, y + h * 0.24), w * 0.08, h * 0.07);
        p.drawEllipse(QPointF(x + w * 0.14, y + h * 0.20), w * 0.09, h * 0.07);

        // Main faceted snow-capped alpine peak
        QPolygonF mtnSun;
        mtnSun << QPointF(x + w * 0.02, y + h * 0.85)
               << QPointF(x + w * 0.42, y + h * 0.12)
               << QPointF(x + w * 0.56, y + h * 0.85);
        p.setBrush(QColor(238, 248, 255));
        p.drawPolygon(mtnSun);

        QPolygonF mtnShade;
        mtnShade << QPointF(x + w * 0.42, y + h * 0.12)
                 << QPointF(x + w * 0.82, y + h * 0.85)
                 << QPointF(x + w * 0.50, y + h * 0.85);
        p.setBrush(QColor(72, 126, 178));
        p.drawPolygon(mtnShade);

        // Secondary right peak
        QPolygonF mtnRight;
        mtnRight << QPointF(x + w * 0.62, y + h * 0.88)
                 << QPointF(x + w * 0.88, y + h * 0.34)
                 << QPointF(x + w * 1.04, y + h * 0.88);
        p.setBrush(QColor(112, 162, 206));
        p.drawPolygon(mtnRight);

        // Foreground rocky snow-dusted slopes
        QPainterPath slope;
        slope.moveTo(x, y + h);
        slope.lineTo(x, y + h * 0.64);
        slope.cubicTo(x + w * 0.30, y + h * 0.56, x + w * 0.65, y + h * 0.84, x + w, y + h * 0.68);
        slope.lineTo(x + w, y + h);
        slope.closeSubpath();
        QLinearGradient slg(x, y + h * 0.58, x, y + h);
        slg.setColorAt(0.0, QColor(148, 198, 232));
        slg.setColorAt(1.0, QColor(42, 74, 108));
        p.setBrush(slg);
        p.drawPath(slope);

        // Snow-dusted pine trees framing left and right ridges
        auto drawAlpinePine = [&](qreal px, qreal py, qreal ph) {
            p.setBrush(QColor(22, 62, 74));
            for (int t = 0; t < 3; ++t) {
                qreal ty = py - ph * (0.28 + t * 0.26);
                qreal tw = ph * (0.34 - t * 0.07);
                QPolygonF tri;
                tri << QPointF(px, ty - ph * 0.32) << QPointF(px + tw, ty + ph * 0.12) << QPointF(px - tw, ty + ph * 0.12);
                p.drawPolygon(tri);
            }
            p.setBrush(QColor(232, 246, 255, 200));
            QPolygonF cap;
            cap << QPointF(px, py - ph * 0.86) << QPointF(px + ph * 0.14, py - ph * 0.62) << QPointF(px - ph * 0.14, py - ph * 0.62);
            p.drawPolygon(cap);
        };
        drawAlpinePine(x + w * 0.10, y + h * 0.82, h * 0.38);
        drawAlpinePine(x + w * 0.18, y + h * 0.85, h * 0.48);
        drawAlpinePine(x + w * 0.26, y + h * 0.88, h * 0.32);
        drawAlpinePine(x + w * 0.88, y + h * 0.84, h * 0.42);
        drawAlpinePine(x + w * 0.95, y + h * 0.82, h * 0.34);
    } else if (stageIdx == 4) {
        // MOON: Deep starry space, glowing Earth globe in top-right, cratered lunar ridges
        QLinearGradient sky(x, y, x, y + h);
        sky.setColorAt(0.0, QColor(4, 8, 20));
        sky.setColorAt(0.60, QColor(11, 22, 44));
        sky.setColorAt(1.0, QColor(24, 42, 70));
        p.fillRect(r, sky);

        // Twinkling starfield
        p.setPen(Qt::NoPen);
        for (int s = 0; s < 24; ++s) {
            qreal sx = x + std::fmod(s * 41.7 + 11.0, static_cast<qreal>(w - 8));
            qreal sy = y + std::fmod(s * 23.3 + 7.0, static_cast<qreal>(h * 0.56));
            p.setBrush(QColor(232, 244, 255, (s % 3 == 0) ? 230 : 140));
            p.drawEllipse(QPointF(sx, sy), (s % 5 == 0) ? 1.5 : 0.9, (s % 5 == 0) ? 1.5 : 0.9);
        }

        // Glowing Earth globe in top-right sky
        qreal ex = x + w * 0.84;
        qreal ey = y + h * 0.28;
        qreal er = h * 0.19;
        QRadialGradient eHalo(ex, ey, er * 1.55);
        eHalo.setColorAt(0.0, QColor(56, 182, 255, 130));
        eHalo.setColorAt(1.0, QColor(56, 182, 255, 0));
        p.setBrush(eHalo);
        p.drawEllipse(QPointF(ex, ey), er * 1.55, er * 1.55);

        QRadialGradient eGrad(ex - er * 0.25, ey - er * 0.25, er * 1.15);
        eGrad.setColorAt(0.0, QColor(92, 206, 255));
        eGrad.setColorAt(0.55, QColor(28, 120, 218));
        eGrad.setColorAt(1.0, QColor(12, 48, 118));
        p.setBrush(eGrad);
        p.drawEllipse(QPointF(ex, ey), er, er);
        // Green continents
        p.setBrush(QColor(74, 212, 112, 215));
        p.drawEllipse(QPointF(ex - er * 0.25, ey - er * 0.18), er * 0.42, er * 0.28);
        p.drawEllipse(QPointF(ex + er * 0.26, ey + er * 0.22), er * 0.34, er * 0.24);

        // Distant craggy lunar horizon
        QPainterPath farMoon;
        farMoon.moveTo(x, y + h);
        farMoon.lineTo(x, y + h * 0.64);
        farMoon.lineTo(x + w * 0.18, y + h * 0.50);
        farMoon.lineTo(x + w * 0.38, y + h * 0.66);
        farMoon.lineTo(x + w * 0.64, y + h * 0.58);
        farMoon.lineTo(x + w * 0.85, y + h * 0.54);
        farMoon.lineTo(x + w, y + h * 0.62);
        farMoon.lineTo(x + w, y + h);
        farMoon.closeSubpath();
        p.setBrush(QColor(118, 134, 154));
        p.drawPath(farMoon);

        // Foreground sunlit lunar regolith surface
        QPainterPath fgMoon;
        fgMoon.moveTo(x, y + h);
        fgMoon.lineTo(x, y + h * 0.72);
        fgMoon.cubicTo(x + w * 0.32, y + h * 0.62, x + w * 0.68, y + h * 0.78, x + w, y + h * 0.68);
        fgMoon.lineTo(x + w, y + h);
        fgMoon.closeSubpath();
        QLinearGradient mg(x, y + h * 0.62, x, y + h);
        mg.setColorAt(0.0, QColor(196, 208, 222));
        mg.setColorAt(0.45, QColor(138, 152, 170));
        mg.setColorAt(1.0, QColor(74, 86, 102));
        p.setBrush(mg);
        p.drawPath(fgMoon);

        // Impact craters with bright rims & dark bowls
        auto drawCrater = [&](qreal cx0, qreal cy0, qreal rx, qreal ry) {
            p.setPen(QPen(QColor(224, 234, 246, 185), 1.4));
            p.setBrush(QColor(46, 56, 70));
            p.drawEllipse(QPointF(cx0, cy0), rx, ry);
        };
        drawCrater(x + w * 0.20, y + h * 0.84, w * 0.085, h * 0.055);
        drawCrater(x + w * 0.54, y + h * 0.88, w * 0.105, h * 0.060);
        drawCrater(x + w * 0.82, y + h * 0.79, w * 0.065, h * 0.042);
    } else if (stageIdx == 5) {
        // VOLCANO: Fiery smoky sky, erupting basalt cone, glowing crater & molten lava rivers
        QLinearGradient sky(x, y, x, y + h);
        sky.setColorAt(0.0, QColor(44, 10, 10));
        sky.setColorAt(0.45, QColor(138, 30, 14));
        sky.setColorAt(1.0, QColor(228, 76, 20));
        p.fillRect(r, sky);

        // Rising ash & smoke plume from caldera
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(68, 26, 22, 180));
        p.drawEllipse(QPointF(x + w * 0.68, y + h * 0.24), w * 0.12, h * 0.14);
        p.drawEllipse(QPointF(x + w * 0.76, y + h * 0.14), w * 0.15, h * 0.15);
        p.drawEllipse(QPointF(x + w * 0.88, y + h * 0.08), w * 0.16, h * 0.14);

        // Left jagged volcanic ridge
        QPolygonF leftPeak;
        leftPeak << QPointF(x, y + h * 0.84)
                 << QPointF(x + w * 0.18, y + h * 0.48)
                 << QPointF(x + w * 0.36, y + h * 0.68)
                 << QPointF(x + w * 0.44, y + h * 0.84);
        p.setBrush(QColor(54, 22, 18));
        p.drawPolygon(leftPeak);

        // Main basalt volcano cone
        QPolygonF volcano;
        volcano << QPointF(x + w * 0.32, y + h * 0.84)
                << QPointF(x + w * 0.62, y + h * 0.34)
                << QPointF(x + w * 0.72, y + h * 0.34)
                << QPointF(x + w * 1.02, y + h * 0.84);
        QLinearGradient vg(x + w * 0.67, y + h * 0.34, x + w * 0.67, y + h * 0.88);
        vg.setColorAt(0.0, QColor(78, 28, 22));
        vg.setColorAt(1.0, QColor(26, 12, 14));
        p.setBrush(vg);
        p.drawPolygon(volcano);

        // Glowing molten crater top
        QRadialGradient craterGlow(x + w * 0.67, y + h * 0.34, w * 0.14);
        craterGlow.setColorAt(0.0, QColor(255, 242, 136, 255));
        craterGlow.setColorAt(0.45, QColor(255, 118, 20, 200));
        craterGlow.setColorAt(1.0, QColor(255, 60, 0, 0));
        p.setBrush(craterGlow);
        p.drawEllipse(QPointF(x + w * 0.67, y + h * 0.34), w * 0.14, h * 0.14);

        // Dark obsidian caldera floor
        p.setBrush(QColor(28, 14, 14));
        p.drawRect(QRectF(x, y + h * 0.76, w, h * 0.24));

        // Winding glowing lava rivers
        QPainterPath lava;
        lava.moveTo(x + w * 0.67, y + h * 0.36);
        lava.cubicTo(x + w * 0.60, y + h * 0.56, x + w * 0.48, y + h * 0.74, x + w * 0.22, y + h * 0.88);
        lava.moveTo(x + w * 0.68, y + h * 0.38);
        lava.cubicTo(x + w * 0.74, y + h * 0.60, x + w * 0.82, y + h * 0.74, x + w * 0.94, y + h * 0.94);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(255, 92, 14, 180), 6.0, Qt::SolidLine, Qt::RoundCap));
        p.drawPath(lava);
        p.setPen(QPen(QColor(255, 224, 84, 245), 2.4, Qt::SolidLine, Qt::RoundCap));
        p.drawPath(lava);
    } else if (stageIdx == 6) {
        // NEON HIGHWAY: Synthwave purple sky, cyberpunk skyline, 3D cyan grid, glowing cyan->magenta hill wave
        QLinearGradient sky(x, y, x, y + h);
        sky.setColorAt(0.0, QColor(14, 4, 38));
        sky.setColorAt(0.55, QColor(44, 12, 92));
        sky.setColorAt(1.0, QColor(78, 16, 118));
        p.fillRect(r, sky);

        // Cyberpunk city skyline silhouettes on left & right
        p.setPen(Qt::NoPen);
        const qreal horizonY = y + h * 0.64;
        struct Bldg { qreal bx, bw, bh; };
        const Bldg bldgs[] = {
            {0.02, 0.06, 0.26}, {0.09, 0.05, 0.38}, {0.15, 0.06, 0.22}, {0.22, 0.05, 0.44},
            {0.28, 0.06, 0.32}, {0.35, 0.04, 0.20}, {0.66, 0.05, 0.26}, {0.72, 0.06, 0.40},
            {0.79, 0.05, 0.30}, {0.86, 0.06, 0.22}, {0.93, 0.06, 0.28}
        };
        for (const auto& b : bldgs) {
            QRectF br(x + w * b.bx, horizonY - h * b.bh, w * b.bw, h * b.bh);
            p.setBrush(QColor(24, 10, 56, 235));
            p.drawRect(br);
            // Tiny lit cyan/magenta neon windows
            p.setBrush(QColor(0, 229, 255, 165));
            for (int wy = 4; wy < static_cast<int>(br.height()) - 6; wy += 7) {
                p.drawRect(QRectF(br.left() + 3.0, br.top() + wy, br.width() - 6.0, 2.0));
            }
        }

        // Dark cyber grid floor
        p.setBrush(QColor(18, 6, 44));
        p.drawRect(QRectF(x, horizonY, w, y + h - horizonY));

        // Perspective neon cyan wireframe grid
        p.setPen(QPen(QColor(0, 224, 255, 115), 1.0));
        for (int row = 1; row <= 5; ++row) {
            qreal gy = horizonY + (y + h - horizonY) * (row * row) / 25.0;
            p.drawLine(QPointF(x, gy), QPointF(x + w, gy));
        }
        for (int col = -6; col <= 6; ++col) {
            qreal topX = x + w * 0.5 + col * (w * 0.07);
            qreal botX = x + w * 0.5 + col * (w * 0.20);
            p.drawLine(QPointF(topX, horizonY), QPointF(botX, y + h));
        }

        // Glowing dual-tone neon hill wave (cyan -> magenta -> cyan)
        QPainterPath wave;
        for (int px = 0; px <= w; px += 4) {
            float t = static_cast<float>(px) / static_cast<float>(w);
            qreal hy = y + h * 0.64 - std::sin(t * 6.28318f - 1.5708f) * (h * 0.16);
            if (px == 0) wave.moveTo(x + px, hy);
            else wave.lineTo(x + px, hy);
        }
        QLinearGradient neonGrad(x, y, x + w, y);
        neonGrad.setColorAt(0.0, QColor(0, 240, 255));
        neonGrad.setColorAt(0.45, QColor(0, 240, 255));
        neonGrad.setColorAt(0.68, QColor(255, 58, 244));
        neonGrad.setColorAt(1.0, QColor(0, 240, 255));

        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QBrush(neonGrad), 9.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setOpacity(0.32);
        p.drawPath(wave);
        p.setOpacity(1.0);
        p.setPen(QPen(QBrush(neonGrad), 4.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(wave);
        p.setPen(QPen(QColor(235, 252, 255, 220), 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(wave);
    } else if (stageIdx == 7) {
        // SUPER COUNTRYSIDE: Vivid azure sky, fluffy clouds, pine forests, emerald rollercoaster hill with luminous lime crest
        QLinearGradient sky(x, y, x, y + h);
        sky.setColorAt(0.0, QColor(18, 130, 232));
        sky.setColorAt(0.58, QColor(92, 196, 252));
        sky.setColorAt(1.0, QColor(184, 236, 255));
        p.fillRect(r, sky);

        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 220));
        p.drawEllipse(QPointF(x + w * 0.10, y + h * 0.22), w * 0.10, h * 0.08);
        p.drawEllipse(QPointF(x + w * 0.88, y + h * 0.22), w * 0.11, h * 0.09);

        // Background pine ridges on left & right
        auto drawGreenPine = [&](qreal px, qreal py, qreal ph) {
            p.setBrush(QColor(24, 118, 56));
            QPolygonF tri;
            tri << QPointF(px, py - ph) << QPointF(px + ph * 0.34, py) << QPointF(px - ph * 0.34, py);
            p.drawPolygon(tri);
        };
        for (int t = 0; t < 5; ++t) {
            drawGreenPine(x + w * (0.04 + t * 0.05), y + h * 0.78, h * (0.36 - (t % 2) * 0.08));
            drawGreenPine(x + w * (0.76 + t * 0.055), y + h * 0.78, h * (0.30 + (t % 2) * 0.10));
        }

        // Sweeping emerald rollercoaster hill
        QPainterPath hill;
        QPainterPath crest;
        hill.moveTo(x, y + h);
        for (int px = 0; px <= w; px += 4) {
            float t = static_cast<float>(px) / static_cast<float>(w);
            qreal hy = y + h * 0.62 - std::sin(t * 6.28318f - 1.5708f) * (h * 0.18);
            hill.lineTo(x + px, hy);
            if (px == 0) crest.moveTo(x + px, hy);
            else crest.lineTo(x + px, hy);
        }
        hill.lineTo(x + w, y + h);
        hill.closeSubpath();

        QLinearGradient hg(x, y + h * 0.42, x, y + h);
        hg.setColorAt(0.0, QColor(118, 206, 46));
        hg.setColorAt(0.55, QColor(52, 148, 42));
        hg.setColorAt(1.0, QColor(24, 92, 30));
        p.setBrush(hg);
        p.drawPath(hill);

        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(206, 255, 62, 235), 4.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(crest);
    } else {
        // CHANGING SEASONS (8): 4 vertical seasonal panels bridged by one continuous rolling hill
        const qreal qw = w / 4.0;
        const QColor skyTops[4] = {QColor(54, 158, 240), QColor(22, 134, 224), QColor(186, 108, 44), QColor(68, 108, 152)};
        const QColor skyBots[4] = {QColor(178, 226, 255), QColor(118, 212, 252), QColor(248, 196, 122), QColor(178, 208, 232)};
        const QColor hillTops[4] = {QColor(112, 196, 62), QColor(58, 156, 48), QColor(196, 124, 34), QColor(228, 240, 252)};
        const QColor hillBots[4] = {QColor(46, 120, 34), QColor(28, 92, 34), QColor(112, 58, 18), QColor(138, 166, 196)};
        const QColor crestCols[4] = {QColor(186, 242, 74), QColor(198, 248, 68), QColor(255, 206, 62), QColor(248, 252, 255)};

        for (int q = 0; q < 4; ++q) {
            QRectF qr(x + q * qw, y, qw + 0.5, h);
            p.save();
            p.setClipRect(qr, Qt::IntersectClip);

            // Seasonal sky
            QLinearGradient sk(qr.topLeft(), qr.bottomLeft());
            sk.setColorAt(0.0, skyTops[q]);
            sk.setColorAt(1.0, skyBots[q]);
            p.fillRect(qr, sk);

            // Seasonal trees behind the hill
            p.setPen(Qt::NoPen);
            qreal tx1 = qr.left() + qw * 0.30;
            qreal tx2 = qr.left() + qw * 0.72;
            qreal baseY = y + h * 0.68;
            if (q == 0) { // Spring cherry blossoms
                p.setBrush(QColor(96, 58, 44));
                p.drawRect(QRectF(tx1 - 2.5, baseY - h * 0.24, 5.0, h * 0.24));
                p.drawRect(QRectF(tx2 - 2.0, baseY - h * 0.18, 4.0, h * 0.18));
                p.setBrush(QColor(255, 138, 188));
                p.drawEllipse(QPointF(tx1, baseY - h * 0.28), qw * 0.26, h * 0.16);
                p.setBrush(QColor(255, 174, 212));
                p.drawEllipse(QPointF(tx2, baseY - h * 0.21), qw * 0.22, h * 0.13);
            } else if (q == 1) { // Summer lush green oaks
                p.setBrush(QColor(84, 56, 36));
                p.drawRect(QRectF(tx1 - 2.5, baseY - h * 0.26, 5.0, h * 0.26));
                p.setBrush(QColor(46, 152, 48));
                p.drawEllipse(QPointF(tx1, baseY - h * 0.30), qw * 0.26, h * 0.17);
                p.setBrush(QColor(82, 188, 62));
                p.drawEllipse(QPointF(tx2, baseY - h * 0.22), qw * 0.24, h * 0.14);
            } else if (q == 2) { // Autumn fiery orange & crimson trees
                p.setBrush(QColor(82, 46, 28));
                p.drawRect(QRectF(tx2 - 2.5, baseY - h * 0.25, 5.0, h * 0.25));
                p.setBrush(QColor(232, 92, 22));
                p.drawEllipse(QPointF(tx2, baseY - h * 0.29), qw * 0.28, h * 0.17);
                p.setBrush(QColor(248, 158, 36));
                p.drawEllipse(QPointF(tx1, baseY - h * 0.21), qw * 0.22, h * 0.14);
            } else { // Winter frosted trees + snowflakes
                p.setPen(QPen(QColor(54, 66, 82), 2.0));
                p.drawLine(QPointF(tx2, baseY), QPointF(tx2, baseY - h * 0.32));
                p.drawLine(QPointF(tx2, baseY - h * 0.18), QPointF(tx2 - 8.0, baseY - h * 0.28));
                p.drawLine(QPointF(tx2, baseY - h * 0.22), QPointF(tx2 + 8.0, baseY - h * 0.30));
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(240, 248, 255, 220));
                for (int s = 0; s < 10; ++s) {
                    p.drawEllipse(QPointF(qr.left() + std::fmod(s * 19.3, qw), y + std::fmod(s * 13.7, h * 0.65)), 1.3, 1.3);
                }
            }

            // Continuous hill clipped to this seasonal quarter
            QPainterPath hill;
            QPainterPath crest;
            hill.moveTo(x, y + h);
            for (int px = 0; px <= w; px += 4) {
                float t = static_cast<float>(px) / static_cast<float>(w);
                qreal hy = y + h * 0.64 - std::sin(t * 6.28318f - 1.5708f) * (h * 0.15);
                hill.lineTo(x + px, hy);
                if (px == 0) crest.moveTo(x + px, hy);
                else crest.lineTo(x + px, hy);
            }
            hill.lineTo(x + w, y + h);
            hill.closeSubpath();

            QLinearGradient hg(x, y + h * 0.48, x, y + h);
            hg.setColorAt(0.0, hillTops[q]);
            hg.setColorAt(1.0, hillBots[q]);
            p.setPen(Qt::NoPen);
            p.setBrush(hg);
            p.drawPath(hill);

            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(crestCols[q], 4.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(crest);
            p.restore();
        }
    }

    // Crisp inner border around thumbnail
    p.setClipping(false);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(255, 255, 255, 38), 1.2));
    p.drawRoundedRect(r.adjusted(0.6, 0.6, -0.6, -0.6), 8.0, 8.0);
}

void StageSelectScreen::render(Graphics::Framebuffer& fb, const Core::ProfileManager& profile) {
    const bool hiRes = (m_width >= 1200 && m_height >= 700);

    // 1. Scenic Twilight Mountain & Forest Backdrop
    drawBackdrop(fb);

    // 2. Top Header Bar (Menu Pill + Centered Motorsport Title + Coin Pill)
    const int cx = m_width / 2;
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        drawHeaderPillButton(p, m_btnBack, hiRes);

        // Center Title: "HILL CLIMB RACING" with checkered flags
        QFont titleFont = makeUiFont(hiRes ? 27 : 21, true, true);
        p.setFont(titleFont);
        QFontMetrics tfm(titleFont);
        const QString part1 = "HILL CLIMB ";
        const QString part2 = "RACING";
        const qreal w1 = tfm.horizontalAdvance(part1);
        const qreal w2 = tfm.horizontalAdvance(part2);
        const qreal totalTitleW = w1 + w2;
        const qreal tx = cx - totalTitleW * 0.5;
        const qreal ty = hiRes ? 8.0 : 5.0;
        const qreal th = hiRes ? 32.0 : 25.0;

        // Flanking checkered flags
        const qreal flagW = hiRes ? 24.0 : 18.0;
        const qreal flagH = hiRes ? 16.0 : 12.0;
        drawCheckeredFlagVector(p, tx - flagW - (hiRes ? 14.0 : 10.0), ty + (hiRes ? 8.0 : 6.0), flagW, flagH, true);
        drawCheckeredFlagVector(p, tx + totalTitleW + (hiRes ? 14.0 : 10.0), ty + (hiRes ? 8.0 : 6.0), flagW, flagH, false);

        p.setPen(QColor(4, 8, 16, 220));
        p.drawText(QRectF(tx + 2.0, ty + 2.0, w1 + 8.0, th), Qt::AlignLeft | Qt::AlignVCenter, part1);
        p.drawText(QRectF(tx + w1 + 2.0, ty + 2.0, w2 + 8.0, th), Qt::AlignLeft | Qt::AlignVCenter, part2);
        p.setPen(QColor(246, 250, 255));
        p.drawText(QRectF(tx, ty, w1 + 8.0, th), Qt::AlignLeft | Qt::AlignVCenter, part1);
        p.setPen(QColor(255, 184, 24));
        p.drawText(QRectF(tx + w1, ty, w2 + 8.0, th), Qt::AlignLeft | Qt::AlignVCenter, part2);

        // Subtitle with flanking horizontal lines
        QFont subFont = makeUiFont(hiRes ? 14 : 11, true, false);
        p.setFont(subFont);
        QFontMetrics sfm(subFont);
        const QString subStr = m_multiplayerFlow ? "SELECT 2P STAGE" : "SELECT STAGE TRACK";
        const qreal sw = sfm.horizontalAdvance(subStr);
        const qreal subY = ty + (hiRes ? 34.0 : 26.0);
        p.setPen(QColor(214, 226, 240));
        p.drawText(QRectF(cx - sw * 0.5 - 6.0, subY, sw + 12.0, 18.0), Qt::AlignCenter, subStr);

        const qreal ruleLen = hiRes ? 94.0 : 62.0;
        const qreal ruleMidY = subY + 9.0;
        p.setPen(Qt::NoPen);
        QPolygonF leftWedge;
        leftWedge << QPointF(cx - sw * 0.5 - 12.0, ruleMidY - 2.2)
                  << QPointF(cx - sw * 0.5 - 12.0, ruleMidY + 2.2)
                  << QPointF(cx - sw * 0.5 - 12.0 - ruleLen, ruleMidY);
        QLinearGradient lwGrad(cx - sw * 0.5 - 12.0 - ruleLen, ruleMidY, cx - sw * 0.5 - 12.0, ruleMidY);
        lwGrad.setColorAt(0.0, QColor(255, 152, 0, 30));
        lwGrad.setColorAt(1.0, QColor(255, 178, 24, 240));
        p.setBrush(lwGrad);
        p.drawPolygon(leftWedge);

        QPolygonF rightWedge;
        rightWedge << QPointF(cx + sw * 0.5 + 12.0, ruleMidY - 2.2)
                   << QPointF(cx + sw * 0.5 + 12.0, ruleMidY + 2.2)
                   << QPointF(cx + sw * 0.5 + 12.0 + ruleLen, ruleMidY);
        QLinearGradient rwGrad(cx + sw * 0.5 + 12.0, ruleMidY, cx + sw * 0.5 + 12.0 + ruleLen, ruleMidY);
        rwGrad.setColorAt(0.0, QColor(255, 178, 24, 240));
        rwGrad.setColorAt(1.0, QColor(255, 152, 0, 30));
        p.setBrush(rwGrad);
        p.drawPolygon(rightWedge);

        // Right Coin Pill with '+' cap
        const qreal coinW = hiRes ? 196.0 : 158.0;
        const qreal coinH = hiRes ? 38.0 : 30.0;
        const qreal coinX = m_width - coinW - (hiRes ? 28.0 : 16.0);
        const qreal coinY = hiRes ? 16.0 : 10.0;
        drawCoinPillWithPlus(p, coinX, coinY, coinW, coinH, profile.coins(), m_animTime, hiRes);

        // 3. Pagination & Level Controls
        m_btnPrevPage.setEnabled(m_page > 0);
        m_btnNextPage.setEnabled(m_page < 2);
        m_btnPrevLevel.setEnabled(m_selectedLevel > 1);
        m_btnNextLevel.setEnabled(m_selectedLevel < 5);

        drawNavPillButton(p, m_btnPrevLevel, hiRes);
        drawNavPillButton(p, m_btnPrevPage, hiRes);
        drawNavPillButton(p, m_btnNextPage, hiRes);
        drawNavPillButton(p, m_btnNextLevel, hiRes);

        // Center Page & Level Readout ("PAGE 1 OF 3 • LEVEL 1 / 5")
        QFont navFont = makeUiFont(hiRes ? 13 : 10, true, false);
        p.setFont(navFont);
        QFontMetrics nfm(navFont);
        const QString pPre = "PAGE ";
        const QString pNum = QString::number(m_page + 1);
        const QString pMid = " OF 3  •  LEVEL ";
        const QString pLvl = QString("%1 / 5").arg(m_selectedLevel);
        const qreal totalNavW = nfm.horizontalAdvance(pPre + pNum + pMid + pLvl);
        qreal nx = cx - totalNavW * 0.5;
        const qreal ny = m_btnPrevPage.y() + (hiRes ? 1.0 : 0.0);
        const qreal nh = hiRes ? 18.0 : 14.0;

        auto drawSeg = [&](const QString& s, const QColor& col) {
            qreal segW = nfm.horizontalAdvance(s);
            p.setPen(col);
            p.drawText(QRectF(nx, ny, segW + 4.0, nh), Qt::AlignLeft | Qt::AlignVCenter, s);
            nx += segW;
        };
        drawSeg(pPre, QColor(225, 236, 248));
        drawSeg(pNum, QColor(56, 214, 255));
        drawSeg(pMid, QColor(190, 208, 228));
        drawSeg(pLvl, QColor(240, 246, 252));

        // Page indicator dots (active dot glowing orange)
        const qreal dotY = m_btnPrevPage.y() + (hiRes ? 25.0 : 20.0);
        for (int pg = 0; pg < 3; ++pg) {
            qreal dotX = cx - 18.0 + pg * 18.0;
            bool active = (m_page == pg);
            if (active) {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(255, 152, 0, 95));
                p.drawEllipse(QPointF(dotX, dotY), 6.5, 6.5);
                p.setBrush(QColor(255, 168, 24));
                p.drawEllipse(QPointF(dotX, dotY), 4.0, 4.0);
            } else {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(84, 106, 134, 210));
                p.drawEllipse(QPointF(dotX, dotY), 3.2, 3.2);
            }
        }
    }

    // 4. Three Stage Cards
    const int padX = hiRes ? 16 : 12;
    const int thumbH = hiRes ? 140 : 100;
    const int startIdx = m_page * 3;

    for (int i = 0; i < 3; ++i) {
        const int idx = startIdx + i;
        const auto& stage = s_stages[idx];
        const int x = cardX(i);
        const int y = m_cardY;
        const bool isSelected = (m_selectedStageIdx == idx);
        const bool isHovered = (m_hoveredCardCol == i);

        // Card container frame
        {
            QPainter p(&fb.getImage());
            p.setRenderHint(QPainter::Antialiasing, true);
            const QRectF cardRect(x, y, m_cardW, m_cardH);
            const qreal rad = hiRes ? 15.0 : 12.0;

            // Drop shadow or biome-adaptive glowing selection aura (magenta for Neon Highway, orange for others)
            const QColor glowBase = toQColor(stage.selectGlowColor);
            if (isSelected) {
                for (int g = 3; g >= 1; --g) {
                    QColor gc = glowBase;
                    gc.setAlpha(36 * (4 - g));
                    p.setPen(QPen(gc, g * 3.2));
                    p.setBrush(Qt::NoBrush);
                    p.drawRoundedRect(cardRect.adjusted(-g, -g, g, g), rad + g, rad + g);
                }
            } else {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(3, 7, 14, 150));
                p.drawRoundedRect(cardRect.translated(0.0, 4.0), rad, rad);
            }

            // Glassmorphic dark slate card body
            QLinearGradient cardBg(cardRect.topLeft(), cardRect.bottomLeft());
            cardBg.setColorAt(0.0, QColor(28, 39, 54, 236));
            cardBg.setColorAt(0.55, QColor(18, 26, 38, 240));
            cardBg.setColorAt(1.0, QColor(12, 18, 28, 246));
            p.setBrush(cardBg);

            QColor borderCol = isSelected ? glowBase.lighter(115)
                             : (isHovered ? QColor(115, 150, 186, 230) : QColor(68, 88, 112, 200));
            p.setPen(QPen(borderCol, isSelected ? 2.4 : 1.5));
            p.drawRoundedRect(cardRect, rad, rad);

            // Subtle inner glass rim
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor(255, 255, 255, isSelected ? 42 : 24), 1.0));
            p.drawRoundedRect(cardRect.adjusted(1.8, 1.8, -1.8, -1.8), rad - 1.5, rad - 1.5);

            // Card Header: Biome Icon + Stage Title + Optional SELECTED Pill
            const qreal iconSz = hiRes ? 24.0 : 19.0;
            const qreal headY = y + (hiRes ? 12.0 : 8.0);
            const qreal headH = hiRes ? 32.0 : 25.0;
            drawVectorBiomeIcon(p, x + padX + iconSz * 0.5, headY + headH * 0.5, iconSz, idx);

            std::string locName = Core::LocalizationManager::instance().getStageName(stage.id);
            QString qTitle = QString::fromStdString(locName).toUpper();
            QFont titleF = makeUiFont(hiRes ? 18 : 14, true, true);
            qreal availTitleW = m_cardW - padX * 2 - iconSz - 10.0 - (isSelected ? (hiRes ? 88.0 : 72.0) : 0.0);
            while (titleF.pixelSize() > 10 && QFontMetrics(titleF).horizontalAdvance(qTitle) > availTitleW) {
                titleF.setPixelSize(titleF.pixelSize() - 1);
            }
            p.setFont(titleF);
            p.setPen(QColor(246, 250, 255));
            p.drawText(QRectF(x + padX + iconSz + 9.0, headY, availTitleW + 4.0, headH), Qt::AlignLeft | Qt::AlignVCenter, qTitle);

            if (isSelected) {
                const qreal pillW = hiRes ? 80.0 : 66.0;
                const qreal pillH = hiRes ? 22.0 : 18.0;
                QRectF pillR(x + m_cardW - padX - pillW, headY + (headH - pillH) * 0.5, pillW, pillH);
                QLinearGradient selGrad(pillR.topLeft(), pillR.bottomLeft());
                selGrad.setColorAt(0.0, QColor(255, 196, 48));
                selGrad.setColorAt(1.0, QColor(242, 132, 10));
                p.setBrush(selGrad);
                p.setPen(QPen(QColor(255, 232, 152, 210), 1.0));
                p.drawRoundedRect(pillR, 6.0, 6.0);
                p.setFont(makeUiFont(hiRes ? 10 : 8, true, false));
                p.setPen(QColor(22, 14, 4));
                p.drawText(pillR, Qt::AlignCenter, "SELECTED");
            }
        }

        // Rich Scenic Thumbnail
        const int thumbY = y + (hiRes ? 50 : 38);
        drawStageThumbnail(fb, x + padX, thumbY, m_cardW - padX * 2, thumbH, idx);

        // Card Details & Progress Box & Action Button
        {
            QPainter p(&fb.getImage());
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setRenderHint(QPainter::TextAntialiasing, true);

            const qreal cardCx = x + m_cardW * 0.5;
            const qreal innerW = m_cardW - padX * 2;

            // Tagline
            std::string locDesc = Core::LocalizationManager::instance().getStageTagline(stage.id);
            QString qDesc = QString::fromStdString(locDesc);
            QFont descF = makeUiFont(hiRes ? 12 : 10, false, false);
            while (descF.pixelSize() > 8 && QFontMetrics(descF).horizontalAdvance(qDesc) > innerW) {
                descF.setPixelSize(descF.pixelSize() - 1);
            }
            p.setFont(descF);
            p.setPen(QColor(196, 210, 226));
            const qreal descY = thumbY + thumbH + (hiRes ? 10.0 : 7.0);
            p.drawText(QRectF(x + padX, descY, innerW, hiRes ? 20.0 : 16.0), Qt::AlignCenter, qDesc);

            // Gravity line: Down arrow + "GRAVITY: 1.0G (Normal)"
            const qreal gravY = descY + (hiRes ? 24.0 : 19.0);
            QFont gLabelF = makeUiFont(hiRes ? 12 : 10, true, false);
            QFontMetrics gfm(gLabelF);
            const QString gPre = "GRAVITY: ";
            const QString gVal = QString::fromStdString(stage.gravityValue) + " ";
            const QString gTag = QString::fromStdString(stage.gravityTag);
            const qreal arrowW = hiRes ? 14.0 : 11.0;
            const qreal totalGW = arrowW + gfm.horizontalAdvance(gPre + gVal + gTag);
            qreal gx = cardCx - totalGW * 0.5;
            const qreal gMidY = gravY + (hiRes ? 10.0 : 8.0);

            // Downward arrow icon
            p.setPen(QPen(QColor(216, 228, 240), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawLine(QPointF(gx + 4.0, gMidY - 5.0), QPointF(gx + 4.0, gMidY + 5.0));
            p.drawLine(QPointF(gx + 1.0, gMidY + 2.0), QPointF(gx + 4.0, gMidY + 5.0));
            p.drawLine(QPointF(gx + 7.0, gMidY + 2.0), QPointF(gx + 4.0, gMidY + 5.0));
            gx += arrowW;

            p.setFont(gLabelF);
            auto drawGSeg = [&](const QString& s, const QColor& c) {
                qreal sw = gfm.horizontalAdvance(s);
                p.setPen(c);
                p.drawText(QRectF(gx, gravY, sw + 4.0, hiRes ? 20.0 : 16.0), Qt::AlignLeft | Qt::AlignVCenter, s);
                gx += sw;
            };
            drawGSeg(gPre, QColor(178, 196, 216));
            drawGSeg(gVal, QColor(244, 248, 255));
            drawGSeg(gTag, toQColor(stage.gravityTagColor));

            // Thin horizontal divider
            const qreal divY = gravY + (hiRes ? 28.0 : 22.0);
            p.setPen(QPen(QColor(54, 72, 96, 170), 1.0));
            p.drawLine(QPointF(x + padX, divY), QPointF(x + m_cardW - padX, divY));

            // Difficulty row with 5 crisp stars
            const qreal diffY = divY + (hiRes ? 10.0 : 7.0);
            const qreal diffH = hiRes ? 22.0 : 18.0;
            p.setFont(makeUiFont(hiRes ? 12 : 10, true, false));
            p.setPen(QColor(178, 196, 216));
            p.drawText(QRectF(x + padX + 4.0, diffY, 110.0, diffH), Qt::AlignLeft | Qt::AlignVCenter, "DIFFICULTY:");

            const qreal starR = hiRes ? 6.2 : 5.0;
            const qreal starStep = hiRes ? 18.0 : 14.5;
            const qreal starsStartX = cardCx + (hiRes ? 14.0 : 10.0);
            const qreal starCy = diffY + diffH * 0.5;
            for (int s = 0; s < 5; ++s) {
                QPolygonF starPoly;
                qreal scx = starsStartX + s * starStep;
                for (int k = 0; k < 10; ++k) {
                    qreal sr = (k % 2 == 0) ? starR : starR * 0.44;
                    qreal ang = -1.57079632679 + k * 0.62831853071;
                    starPoly << QPointF(scx + std::cos(ang) * sr, starCy + std::sin(ang) * sr);
                }
                bool filled = (s < stage.difficultyStars);
                p.setPen(QPen(filled ? QColor(255, 160, 0) : QColor(78, 96, 118), 1.0));
                p.setBrush(filled ? QBrush(QColor(255, 198, 24)) : QBrush(QColor(34, 46, 62)));
                p.drawPolygon(starPoly);
            }

            // Checkpoint / Stage Cleared Inset Box
            const int cpCleared = profile.getStageCheckpointProgress(stage.id);
            const bool completed = profile.isStageCompleted(stage.id);
            const qreal boxY = diffY + diffH + (hiRes ? 10.0 : 7.0);
            const qreal boxH = hiRes ? 80.0 : 62.0;
            const QRectF progR(x + padX, boxY, innerW, boxH);

            p.setBrush(QColor(11, 18, 28, 225));
            p.setPen(QPen(QColor(56, 76, 102, 200), 1.2));
            p.drawRoundedRect(progR, 8.0, 8.0);

            if (completed) {
                // Green checkmark + "STAGE CLEARED (5/5)"
                QFont cf = makeUiFont(hiRes ? 13 : 10, true, false);
                p.setFont(cf);
                QFontMetrics cfm(cf);
                const QString clrTxt = "STAGE CLEARED ";
                const QString cntTxt = "(5/5)";
                const qreal chkSz = hiRes ? 14.0 : 11.0;
                const qreal totalCW = chkSz + 6.0 + cfm.horizontalAdvance(clrTxt + cntTxt);
                qreal cx0 = cardCx - totalCW * 0.5;
                qreal cy0 = boxY + (hiRes ? 18.0 : 14.0);

                // Green circle checkmark
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(34, 197, 94));
                p.drawEllipse(QPointF(cx0 + chkSz * 0.5, cy0), chkSz * 0.5, chkSz * 0.5);
                p.setPen(QPen(QColor(10, 22, 14), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                p.drawLine(QPointF(cx0 + chkSz * 0.24, cy0), QPointF(cx0 + chkSz * 0.44, cy0 + chkSz * 0.22));
                p.drawLine(QPointF(cx0 + chkSz * 0.44, cy0 + chkSz * 0.22), QPointF(cx0 + chkSz * 0.78, cy0 - chkSz * 0.22));

                qreal tx0 = cx0 + chkSz + 6.0;
                qreal wClr = cfm.horizontalAdvance(clrTxt);
                p.setPen(QColor(52, 224, 114));
                p.drawText(QRectF(tx0, boxY + (hiRes ? 8.0 : 5.0), wClr + 4.0, hiRes ? 20.0 : 16.0), Qt::AlignLeft | Qt::AlignVCenter, clrTxt);
                p.setPen(QColor(240, 246, 252));
                p.drawText(QRectF(tx0 + wClr, boxY + (hiRes ? 8.0 : 5.0), 50.0, hiRes ? 20.0 : 16.0), Qt::AlignLeft | Qt::AlignVCenter, cntTxt);

                // 5 Gold Stars centered below
                const qreal bigStarR = hiRes ? 8.0 : 6.4;
                const qreal bigStep = hiRes ? 24.0 : 19.0;
                const qreal bsStartX = cardCx - 2.0 * bigStep;
                const qreal bsY = boxY + (hiRes ? 54.0 : 42.0);
                for (int s = 0; s < 5; ++s) {
                    QPolygonF starPoly;
                    qreal scx = bsStartX + s * bigStep;
                    for (int k = 0; k < 10; ++k) {
                        qreal sr = (k % 2 == 0) ? bigStarR : bigStarR * 0.44;
                        qreal ang = -1.57079632679 + k * 0.62831853071;
                        starPoly << QPointF(scx + std::cos(ang) * sr, bsY + std::sin(ang) * sr);
                    }
                    p.setPen(QPen(QColor(240, 148, 0), 1.1));
                    p.setBrush(QColor(255, 204, 24));
                    p.drawPolygon(starPoly);
                }
            } else {
                // Flag icon + "CHECKPOINTS: X / 5"
                QFont cf = makeUiFont(hiRes ? 13 : 10, true, false);
                p.setFont(cf);
                QFontMetrics cfm(cf);
                const QString cpPre = "CHECKPOINTS: ";
                const QString cpVal = QString("%1 / 5").arg(cpCleared);
                const qreal flgW = hiRes ? 14.0 : 11.0;
                const qreal totalCW = flgW + 6.0 + cfm.horizontalAdvance(cpPre + cpVal);
                qreal cx0 = cardCx - totalCW * 0.5;
                qreal flgY = boxY + (hiRes ? 12.0 : 8.0);
                drawCheckeredFlagVector(p, cx0, flgY, flgW, hiRes ? 9.0 : 7.0, true);

                qreal tx0 = cx0 + flgW + 6.0;
                qreal wPre = cfm.horizontalAdvance(cpPre);
                p.setPen(QColor(216, 228, 240));
                p.drawText(QRectF(tx0, boxY + (hiRes ? 8.0 : 5.0), wPre + 4.0, hiRes ? 20.0 : 16.0), Qt::AlignLeft | Qt::AlignVCenter, cpPre);
                p.setPen(QColor(255, 196, 36));
                p.drawText(QRectF(tx0 + wPre, boxY + (hiRes ? 8.0 : 5.0), 60.0, hiRes ? 20.0 : 16.0), Qt::AlignLeft | Qt::AlignVCenter, cpVal);

                // 5 Chunky Rounded Pill Segments
                const qreal barPad = hiRes ? 22.0 : 16.0;
                const qreal barW = innerW - barPad * 2.0;
                const qreal barH = hiRes ? 15.0 : 12.0;
                const qreal barY = boxY + (hiRes ? 44.0 : 34.0);
                const qreal segGap = hiRes ? 6.0 : 5.0;
                const qreal segW = (barW - 4.0 * segGap) / 5.0;
                for (int s = 0; s < 5; ++s) {
                    QRectF sr(x + padX + barPad + s * (segW + segGap), barY, segW, barH);
                    if (s < cpCleared) {
                        QLinearGradient sg(sr.topLeft(), sr.bottomLeft());
                        sg.setColorAt(0.0, QColor(92, 242, 118));
                        sg.setColorAt(1.0, QColor(28, 178, 64));
                        p.setBrush(sg);
                        p.setPen(QPen(QColor(148, 255, 166, 200), 1.0));
                    } else {
                        p.setBrush(QColor(24, 36, 52));
                        p.setPen(QPen(QColor(52, 70, 92), 1.0));
                    }
                    p.drawRoundedRect(sr, 4.0, 4.0);
                }
            }

            // Record Row: Trophy Icon + "RECORD: 575 m"
            const float rec = profile.getRecordDistance(stage.id);
            const QString recPre = "RECORD: ";
            const QString recVal = QString::fromStdString(UIComponents::formatNumber(static_cast<int64_t>(rec))) + " m";
            QFont recPreF = makeUiFont(hiRes ? 14 : 11, true, false);
            QFont recValF = makeUiFont(hiRes ? 17 : 13, true, false);
            QFontMetrics rpfm(recPreF);
            QFontMetrics rvfm(recValF);
            const qreal trophySz = hiRes ? 18.0 : 14.0;
            const qreal totalRW = trophySz + 8.0 + rpfm.horizontalAdvance(recPre) + rvfm.horizontalAdvance(recVal);
            const qreal recY = boxY + boxH + (hiRes ? 14.0 : 10.0);
            const qreal recH = hiRes ? 28.0 : 22.0;
            qreal rx = cardCx - totalRW * 0.5;

            drawTrophyIcon(p, rx + trophySz * 0.5, recY + recH * 0.5, trophySz);
            rx += trophySz + 8.0;

            p.setFont(recPreF);
            p.setPen(QColor(200, 214, 230));
            qreal wRPre = rpfm.horizontalAdvance(recPre);
            p.drawText(QRectF(rx, recY, wRPre + 4.0, recH), Qt::AlignLeft | Qt::AlignVCenter, recPre);
            rx += wRPre;

            p.setFont(recValF);
            p.setPen(QColor(255, 198, 36));
            p.drawText(QRectF(rx, recY, rvfm.horizontalAdvance(recVal) + 8.0, recH), Qt::AlignLeft | Qt::AlignVCenter, recVal);

            // Unlock status & Action Button
            const bool unlocked = m_multiplayerFlow || profile.isStageUnlocked(stage.id);
            auto& btn = m_btnStageAction[idx];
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

                p.setFont(makeUiFont(hiRes ? 10 : 9, false, false));
                p.setPen(QColor(152, 172, 194));
                QString reqHint = "(" + QString::fromStdString(stage.unlockRequirement) + ")";
                p.drawText(QRectF(x + padX, btn.y() - (hiRes ? 18.0 : 14.0), innerW, 14.0), Qt::AlignCenter, reqHint);
            }

            drawPlayActionButton(p, btn, unlocked, hiRes);
        }
    }
}

} // namespace UI
