#include "GarageScreen.h"
#include "RasterFont.h"
#include "UITheme.h"
#include "UIComponents.h"
#include "Sprite.h"
#include "VehicleSprites.h"
#include <algorithm>
#include <cmath>
#include <string>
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

struct CardMeta {
    Core::ProfileManager::UpgradeType type;
    const char* name;
    const char* subtitle;
    const char* desc;
};

static const CardMeta s_cards[Core::ProfileManager::UPGRADE_COUNT] = {
    {Core::ProfileManager::UPGRADE_ENGINE, "ENGINE", "HP & TORQUE", "+Peak Climbing Torque"},
    {Core::ProfileManager::UPGRADE_SUSPENSION, "SUSPENSION", "SHOCK STABILITY", "Absorbs Bumps & Hard Jumps"},
    {Core::ProfileManager::UPGRADE_TIRES, "TIRES", "PACEJKA GRIP", "Maximum Steep Hill Traction"},
    {Core::ProfileManager::UPGRADE_4WD, "4WD SYSTEM", "TORQUE SPLIT", "Transfers Power To Front Wheels"},
    {Core::ProfileManager::UPGRADE_BRAKES, "BRAKES", "STOPPING POWER", "Downhill Anti-Roll & Stoppie Lock"},
    {Core::ProfileManager::UPGRADE_TRANSMISSION, "GEARBOX", "TOP SPEED GEARING", "Higher Max Speed & High-RPM Pull"},
    {Core::ProfileManager::UPGRADE_CHASSIS, "CHASSIS", "LIGHTWEIGHT ALLOY", "-25% Weight & Crash Resilience"},
    {Core::ProfileManager::UPGRADE_DOWNFORCE, "AERODYNAMICS", "AIRFOIL WING", "High-Speed Grip & Stunt Flips"}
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

void drawMenuPillButton(QPainter& p, const RetroButton& btn, bool hiRes) {
    const QRectF r(btn.x(), btn.y() + (btn.isPressed() ? 1.5 : 0.0), btn.width(), btn.height());
    const qreal rad = r.height() * 0.44;

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(3, 6, 12, 165));
    p.drawRoundedRect(r.translated(0.0, 2.5), rad, rad);

    QLinearGradient bg(r.topLeft(), r.bottomLeft());
    bg.setColorAt(0.0, btn.isHovered() ? QColor(44, 60, 82, 245) : QColor(30, 42, 58, 242));
    bg.setColorAt(1.0, btn.isHovered() ? QColor(18, 26, 38, 250) : QColor(12, 18, 28, 248));
    p.setBrush(bg);
    p.setPen(QPen(btn.isHovered() ? QColor(120, 160, 200, 235) : QColor(84, 108, 136, 200), 1.4));
    p.drawRoundedRect(r, rad, rad);

    // Orange left chevron '<'
    const qreal chevX = r.left() + (hiRes ? 18.0 : 14.0);
    const qreal chevY = r.center().y();
    const qreal cs = hiRes ? 5.2 : 4.0;
    QPainterPath chev;
    chev.moveTo(chevX + cs, chevY - cs);
    chev.lineTo(chevX, chevY);
    chev.lineTo(chevX + cs, chevY + cs);
    p.setPen(QPen(QColor(255, 178, 24), hiRes ? 2.5 : 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPath(chev);

    const qreal escW = hiRes ? 36.0 : 28.0;
    const qreal escH = hiRes ? 20.0 : 16.0;
    p.setFont(makeUiFont(hiRes ? 14 : 11, true, false));
    p.setPen(QColor(242, 247, 252));
    QRectF txtR(chevX + cs + 7.0, r.top(), r.width() - (chevX - r.left()) - cs - escW - 18.0, r.height());
    p.drawText(txtR, Qt::AlignLeft | Qt::AlignVCenter, "MENU");

    QRectF keyR(r.right() - escW - (hiRes ? 10.0 : 7.0), r.center().y() - escH * 0.5, escW, escH);
    p.setBrush(QColor(10, 16, 26, 235));
    p.setPen(QPen(QColor(68, 198, 235, 175), 1.1));
    p.drawRoundedRect(keyR, 5.0, 5.0);
    p.setFont(makeUiFont(hiRes ? 10 : 8, true, false));
    p.setPen(QColor(210, 236, 250));
    p.drawText(keyR, Qt::AlignCenter, "ESC");
}

void drawDriveHeaderButton(QPainter& p, const RetroButton& btn, bool hiRes) {
    const QRectF r(btn.x(), btn.y() + (btn.isPressed() ? 1.5 : 0.0), btn.width(), btn.height());
    const qreal rad = hiRes ? 10.0 : 8.0;

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(3, 8, 14, 165));
    p.drawRoundedRect(r.translated(0.0, 2.5), rad, rad);

    int lift = btn.isHovered() ? 22 : 0;
    QLinearGradient bg(r.topLeft(), r.bottomLeft());
    bg.setColorAt(0.0, QColor(std::min(255, 78 + lift), std::min(255, 224 + lift), std::min(255, 92 + lift)));
    bg.setColorAt(0.5, QColor(std::min(255, 42 + lift), std::min(255, 194 + lift), std::min(255, 58 + lift)));
    bg.setColorAt(1.0, QColor(22, 138, 38));
    p.setBrush(bg);
    p.setPen(QPen(QColor(148, 255, 156, 210), 1.4));
    p.drawRoundedRect(r, rad, rad);

    // Gloss highlight
    QPainterPath clip;
    clip.addRoundedRect(r.adjusted(1.2, 1.2, -1.2, -1.2), rad - 1.0, rad - 1.0);
    p.save();
    p.setClipPath(clip);
    QLinearGradient gloss(r.topLeft(), QPointF(r.left(), r.top() + r.height() * 0.48));
    gloss.setColorAt(0.0, QColor(255, 255, 255, 75));
    gloss.setColorAt(1.0, QColor(255, 255, 255, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(gloss);
    p.drawRect(QRectF(r.left(), r.top(), r.width(), r.height() * 0.48));
    p.restore();

    // [ENTER] keycap pill on right
    const qreal kw = hiRes ? 46.0 : 36.0;
    const qreal kh = hiRes ? 20.0 : 16.0;
    QRectF kr(r.right() - kw - (hiRes ? 8.0 : 6.0), r.center().y() - kh * 0.5, kw, kh);
    p.setBrush(QColor(8, 16, 26, 235));
    p.setPen(QPen(QColor(48, 212, 245, 200), 1.1));
    p.drawRoundedRect(kr, 5.0, 5.0);
    p.setFont(makeUiFont(hiRes ? 9 : 7, true, false));
    p.setPen(QColor(220, 244, 255));
    p.drawText(kr, Qt::AlignCenter, "ENTER");

    // "DRIVE" + play triangle
    QFont df = makeUiFont(hiRes ? 15 : 12, true, false);
    p.setFont(df);
    QFontMetrics fm(df);
    const QString lbl = "DRIVE";
    int tw = fm.horizontalAdvance(lbl);
    qreal tx = r.left() + (hiRes ? 14.0 : 10.0);
    p.setPen(QColor(5, 38, 12, 160));
    p.drawText(QRectF(tx + 1.0, r.top() + 1.0, tw + 6.0, r.height()), Qt::AlignLeft | Qt::AlignVCenter, lbl);
    p.setPen(QColor(252, 255, 252));
    p.drawText(QRectF(tx, r.top(), tw + 6.0, r.height()), Qt::AlignLeft | Qt::AlignVCenter, lbl);

    qreal triX = tx + tw + (hiRes ? 7.0 : 5.0);
    qreal cy = r.center().y();
    qreal tsz = hiRes ? 10.0 : 8.0;
    QPolygonF tri;
    tri << QPointF(triX, cy - tsz * 0.5)
        << QPointF(triX + tsz * 0.85, cy)
        << QPointF(triX, cy + tsz * 0.5);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(252, 255, 252));
    p.drawPolygon(tri);
}

void drawCoinPillWithPlus(QPainter& p, qreal x, qreal y, qreal w, qreal h, int coins, float animTime, bool hiRes) {
    const QRectF r(x, y, w, h);
    const qreal rad = h * 0.44;

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(3, 6, 12, 165));
    p.drawRoundedRect(r.translated(0.0, 2.5), rad, rad);

    QLinearGradient bg(r.topLeft(), r.bottomLeft());
    bg.setColorAt(0.0, QColor(32, 42, 56, 245));
    bg.setColorAt(1.0, QColor(14, 20, 30, 250));
    p.setBrush(bg);
    p.setPen(QPen(QColor(115, 134, 158, 210), 1.4));
    p.drawRoundedRect(r, rad, rad);

    const qreal coinR = hiRes ? 11.0 : 8.5;
    const qreal coinCx = x + (hiRes ? 19.0 : 15.0);
    const qreal coinCy = y + h * 0.5;
    const qreal spin = std::max<qreal>(0.42, std::abs(std::cos(animTime * 2.2f)));

    QRadialGradient cg(coinCx - 2.5, coinCy - 2.5, coinR * 1.25);
    cg.setColorAt(0.0, QColor(255, 248, 185));
    cg.setColorAt(0.55, QColor(255, 192, 22));
    cg.setColorAt(1.0, QColor(208, 108, 0));
    p.setBrush(cg);
    p.setPen(QPen(QColor(130, 60, 0), 1.2));
    p.drawEllipse(QPointF(coinCx, coinCy), coinR * spin, coinR);
    if (spin > 0.55) {
        p.setFont(makeUiFont(hiRes ? 11 : 9, true, false));
        p.setPen(QColor(112, 54, 0));
        p.drawText(QRectF(coinCx - coinR, coinCy - coinR, coinR * 2.0, coinR * 2.0), Qt::AlignCenter, "$");
    }

    const qreal plusSize = h - 6.0;
    QRectF plusR(x + w - plusSize - 3.0, y + 3.0, plusSize, plusSize);
    QLinearGradient pg(plusR.topLeft(), plusR.bottomLeft());
    pg.setColorAt(0.0, QColor(255, 204, 52));
    pg.setColorAt(1.0, QColor(232, 130, 12));
    p.setBrush(pg);
    p.setPen(QPen(QColor(255, 232, 145, 200), 1.0));
    p.drawRoundedRect(plusR, 6.0, 6.0);
    p.setPen(QPen(QColor(24, 18, 8), hiRes ? 2.4 : 1.9, Qt::SolidLine, Qt::RoundCap));
    const qreal pcx = plusR.center().x();
    const qreal pcy = plusR.center().y();
    const qreal pr = hiRes ? 5.0 : 3.8;
    p.drawLine(QPointF(pcx - pr, pcy), QPointF(pcx + pr, pcy));
    p.drawLine(QPointF(pcx, pcy - pr), QPointF(pcx, pcy + pr));

    const QString coinStr = QString::fromStdString(UIComponents::formatNumber(coins));
    p.setFont(makeUiFont(hiRes ? 15 : 12, true, false));
    QRectF txtR(coinCx + coinR + 7.0, y, plusR.left() - (coinCx + coinR + 10.0), h);
    p.setPen(QColor(4, 8, 14, 190));
    p.drawText(txtR.translated(1.0, 1.0), Qt::AlignLeft | Qt::AlignVCenter, coinStr);
    p.setPen(QColor(255, 204, 48));
    p.drawText(txtR, Qt::AlignLeft | Qt::AlignVCenter, coinStr);
}

void drawSidebarNavButton(QPainter& p, const RetroButton& btn, int iconType, bool active, bool hiRes) {
    const QRectF r(btn.x(), btn.y() + (btn.isPressed() ? 1.5 : 0.0), btn.width(), btn.height());
    const qreal rad = hiRes ? 10.0 : 8.0;

    // Glow or drop shadow
    if (active) {
        p.setPen(QPen(QColor(255, 148, 0, 90), 5.0));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(r.adjusted(-1.5, -1.5, 1.5, 1.5), rad + 1.5, rad + 1.5);
    } else {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(3, 7, 14, 150));
        p.drawRoundedRect(r.translated(0.0, 2.5), rad, rad);
    }

    QLinearGradient bg(r.topLeft(), r.bottomLeft());
    if (active) {
        bg.setColorAt(0.0, QColor(255, 178, 36));
        bg.setColorAt(0.55, QColor(242, 128, 12));
        bg.setColorAt(1.0, QColor(202, 86, 6));
        p.setPen(QPen(QColor(255, 224, 130, 235), 1.6));
    } else {
        int lift = btn.isHovered() ? 14 : 0;
        bg.setColorAt(0.0, QColor(30 + lift, 41 + lift, 56 + lift, 235));
        bg.setColorAt(1.0, QColor(14 + lift / 2, 20 + lift / 2, 30 + lift / 2, 244));
        p.setPen(QPen(btn.isHovered() ? QColor(112, 146, 182, 220) : QColor(64, 84, 108, 195), 1.3));
    }
    p.setBrush(bg);
    p.drawRoundedRect(r, rad, rad);

    // Icon on left
    const qreal ix = r.left() + (hiRes ? 22.0 : 17.0);
    const qreal iy = r.center().y();
    const QColor iconCol = active ? QColor(20, 14, 6) : QColor(216, 228, 242);

    p.save();
    if (iconType == 0) {
        // Car silhouette
        p.setPen(Qt::NoPen);
        p.setBrush(iconCol);
        p.drawRoundedRect(QRectF(ix - 10.0, iy - 2.0, 20.0, 6.5), 2.0, 2.0);
        QPolygonF roof;
        roof << QPointF(ix - 6.0, iy - 2.0) << QPointF(ix - 3.0, iy - 7.5)
             << QPointF(ix + 4.5, iy - 7.5) << QPointF(ix + 7.5, iy - 2.0);
        p.drawPolygon(roof);
        p.setBrush(active ? QColor(255, 186, 62) : QColor(22, 32, 46));
        p.drawEllipse(QPointF(ix - 5.5, iy + 5.0), 3.0, 3.0);
        p.drawEllipse(QPointF(ix + 5.5, iy + 5.0), 3.0, 3.0);
    } else if (iconType == 1) {
        // Wrench icon
        p.setPen(QPen(iconCol, hiRes ? 2.6 : 2.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(ix - 6.0, iy + 6.0), QPointF(ix + 4.5, iy - 4.5));
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(ix + 1.0, iy - 9.5, 9.0, 9.0), 40 * 16, 250 * 16);
    } else {
        // Rising bar-chart / upgrades icon
        p.setPen(Qt::NoPen);
        p.setBrush(iconCol);
        p.drawRect(QRectF(ix - 8.0, iy + 2.0, 3.5, 6.0));
        p.drawRect(QRectF(ix - 2.5, iy - 2.0, 3.5, 10.0));
        p.drawRect(QRectF(ix + 3.0, iy - 6.0, 3.5, 14.0));
        p.setPen(QPen(iconCol, 1.6, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(ix - 8.5, iy - 1.0), QPointF(ix + 6.5, iy - 9.0));
    }
    p.restore();

    // Label
    p.setFont(makeUiFont(hiRes ? 13 : 10, true, false));
    p.setPen(active ? QColor(255, 252, 245) : QColor(210, 224, 240));
    QRectF tr(ix + (hiRes ? 16.0 : 12.0), r.top(), r.width() - (hiRes ? 44.0 : 34.0), r.height());
    p.drawText(tr, Qt::AlignLeft | Qt::AlignVCenter, QString::fromStdString(btn.text()));
}

void drawArrowSquareButton(QPainter& p, const RetroButton& btn, bool leftArrow, bool hiRes) {
    const QRectF r(btn.x(), btn.y() + (btn.isPressed() ? 1.0 : 0.0), btn.width(), btn.height());
    const qreal rad = hiRes ? 8.0 : 6.0;

    QLinearGradient bg(r.topLeft(), r.bottomLeft());
    bg.setColorAt(0.0, btn.isHovered() ? QColor(52, 70, 94, 245) : QColor(32, 44, 60, 238));
    bg.setColorAt(1.0, btn.isHovered() ? QColor(24, 34, 48, 250) : QColor(14, 20, 30, 246));
    p.setBrush(bg);
    p.setPen(QPen(btn.isHovered() ? QColor(135, 175, 215, 230) : QColor(82, 104, 130, 200), 1.3));
    p.drawRoundedRect(r, rad, rad);

    const qreal cx = r.center().x();
    const qreal cy = r.center().y();
    const qreal s = hiRes ? 5.5 : 4.2;
    QPainterPath chev;
    if (leftArrow) {
        chev.moveTo(cx + s * 0.5, cy - s);
        chev.lineTo(cx - s * 0.6, cy);
        chev.lineTo(cx + s * 0.5, cy + s);
    } else {
        chev.moveTo(cx - s * 0.5, cy - s);
        chev.lineTo(cx + s * 0.6, cy);
        chev.lineTo(cx - s * 0.5, cy + s);
    }
    p.setPen(QPen(QColor(242, 248, 255), hiRes ? 2.5 : 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPath(chev);
}

void drawCategoryTab(QPainter& p, const RetroButton& btn, bool active, bool hiRes) {
    const QRectF r(btn.x(), btn.y() + (btn.isPressed() ? 1.0 : 0.0), btn.width(), btn.height());
    const qreal rad = hiRes ? 10.0 : 8.0;

    QPainterPath path;
    path.moveTo(r.left(), r.bottom());
    path.lineTo(r.left(), r.top() + rad);
    path.quadTo(r.left(), r.top(), r.left() + rad, r.top());
    path.lineTo(r.right() - rad, r.top());
    path.quadTo(r.right(), r.top(), r.right(), r.top() + rad);
    path.lineTo(r.right(), r.bottom());
    path.closeSubpath();

    QLinearGradient bg(r.topLeft(), r.bottomLeft());
    if (active) {
        bg.setColorAt(0.0, QColor(255, 188, 38));
        bg.setColorAt(0.6, QColor(242, 136, 12));
        bg.setColorAt(1.0, QColor(212, 102, 6));
        p.setPen(QPen(QColor(255, 224, 130, 225), 1.4));
    } else {
        int lift = btn.isHovered() ? 12 : 0;
        bg.setColorAt(0.0, QColor(34 + lift, 46 + lift, 62 + lift, 232));
        bg.setColorAt(1.0, QColor(18 + lift / 2, 26 + lift / 2, 38 + lift / 2, 242));
        p.setPen(QPen(QColor(72, 94, 118, 190), 1.2));
    }
    p.setBrush(bg);
    p.drawPath(path);

    QFont tf = makeUiFont(hiRes ? 12 : 10, true, false);
    const QString lbl = QString::fromStdString(btn.text());
    while (tf.pixelSize() > 8 && QFontMetrics(tf).horizontalAdvance(lbl) > r.width() - 12.0) {
        tf.setPixelSize(tf.pixelSize() - 1);
    }
    p.setFont(tf);
    p.setPen(active ? QColor(255, 253, 246) : QColor(178, 196, 218));
    p.drawText(r, Qt::AlignCenter, lbl);
}

void drawVectorUpgradeIcon(QPainter& p, qreal cx, qreal cy, qreal sz, Core::ProfileManager::UpgradeType type) {
    p.save();
    const qreal r = sz * 0.44;
    const QColor steel(224, 234, 245);
    const QColor dark(32, 44, 58);

    switch (type) {
        case Core::ProfileManager::UPGRADE_ENGINE: {
            p.setPen(Qt::NoPen);
            p.setBrush(steel);
            p.drawRoundedRect(QRectF(cx - r * 0.72, cy - r * 0.42, r * 1.44, r * 0.96), 3.0, 3.0);
            p.drawRoundedRect(QRectF(cx - r * 0.42, cy - r * 0.76, r * 0.84, r * 0.38), 2.0, 2.0);
            p.drawRect(QRectF(cx - r * 0.96, cy - r * 0.20, r * 0.26, r * 0.56));
            p.drawRect(QRectF(cx + r * 0.70, cy - r * 0.24, r * 0.28, r * 0.48));
            p.setBrush(dark);
            p.drawEllipse(QPointF(cx, cy + r * 0.06), r * 0.26, r * 0.26);
            break;
        }
        case Core::ProfileManager::UPGRADE_SUSPENSION: {
            p.setPen(QPen(steel, 2.2, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(cx, cy - r * 0.86), QPointF(cx, cy + r * 0.86));
            p.setPen(QPen(steel, 2.6, Qt::SolidLine, Qt::RoundCap));
            for (int i = -1; i <= 1; ++i) {
                p.drawLine(QPointF(cx - r * 0.52, cy + i * r * 0.36 - r * 0.08),
                           QPointF(cx + r * 0.52, cy + i * r * 0.36 + r * 0.08));
            }
            p.setBrush(steel);
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(cx, cy - r * 0.82), r * 0.20, r * 0.20);
            p.drawEllipse(QPointF(cx, cy + r * 0.82), r * 0.20, r * 0.20);
            break;
        }
        case Core::ProfileManager::UPGRADE_TIRES: {
            p.setPen(QPen(steel, 3.2));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(cx, cy), r * 0.78, r * 0.78);
            p.setPen(QPen(steel, 1.5));
            for (int a = 0; a < 6; ++a) {
                qreal ang = a * 1.04719755;
                p.drawLine(QPointF(cx, cy), QPointF(cx + std::cos(ang) * r * 0.72, cy + std::sin(ang) * r * 0.72));
            }
            p.setBrush(steel);
            p.drawEllipse(QPointF(cx, cy), r * 0.22, r * 0.22);
            break;
        }
        case Core::ProfileManager::UPGRADE_4WD: {
            p.setPen(QPen(steel, 2.2, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(cx - r * 0.70, cy), QPointF(cx + r * 0.70, cy));
            p.drawLine(QPointF(cx - r * 0.70, cy - r * 0.55), QPointF(cx - r * 0.70, cy + r * 0.55));
            p.drawLine(QPointF(cx + r * 0.70, cy - r * 0.55), QPointF(cx + r * 0.70, cy + r * 0.55));
            p.setPen(Qt::NoPen);
            p.setBrush(steel);
            p.drawRoundedRect(QRectF(cx - r * 0.92, cy - r * 0.72, r * 0.44, r * 0.36), 1.5, 1.5);
            p.drawRoundedRect(QRectF(cx - r * 0.92, cy + r * 0.36, r * 0.44, r * 0.36), 1.5, 1.5);
            p.drawRoundedRect(QRectF(cx + r * 0.48, cy - r * 0.72, r * 0.44, r * 0.36), 1.5, 1.5);
            p.drawRoundedRect(QRectF(cx + r * 0.48, cy + r * 0.36, r * 0.44, r * 0.36), 1.5, 1.5);
            p.drawEllipse(QPointF(cx, cy), r * 0.24, r * 0.24);
            break;
        }
        case Core::ProfileManager::UPGRADE_BRAKES: {
            p.setPen(QPen(steel, 2.4));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(cx, cy), r * 0.72, r * 0.72);
            p.setBrush(QColor(255, 72, 66));
            p.setPen(Qt::NoPen);
            p.drawRoundedRect(QRectF(cx + r * 0.25, cy - r * 0.58, r * 0.56, r * 0.68), 2.5, 2.5);
            p.setBrush(steel);
            p.drawEllipse(QPointF(cx, cy), r * 0.22, r * 0.22);
            break;
        }
        case Core::ProfileManager::UPGRADE_TRANSMISSION: {
            p.setPen(QPen(steel, 2.2));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(cx - r * 0.24, cy - r * 0.18), r * 0.44, r * 0.44);
            p.drawEllipse(QPointF(cx + r * 0.36, cy + r * 0.28), r * 0.34, r * 0.34);
            break;
        }
        case Core::ProfileManager::UPGRADE_CHASSIS: {
            p.setPen(QPen(steel, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            QPolygonF cage;
            cage << QPointF(cx - r * 0.80, cy + r * 0.55)
                 << QPointF(cx - r * 0.38, cy - r * 0.55)
                 << QPointF(cx + r * 0.42, cy - r * 0.55)
                 << QPointF(cx + r * 0.80, cy + r * 0.55);
            p.drawPolygon(cage);
            p.drawLine(QPointF(cx - r * 0.38, cy - r * 0.55), QPointF(cx + r * 0.80, cy + r * 0.55));
            break;
        }
        default: { // Aerodynamics
            p.setPen(Qt::NoPen);
            p.setBrush(steel);
            p.drawRoundedRect(QRectF(cx - r * 0.85, cy - r * 0.48, r * 1.70, r * 0.32), 2.0, 2.0);
            p.drawRect(QRectF(cx - r * 0.45, cy - r * 0.16, r * 0.22, r * 0.72));
            p.drawRect(QRectF(cx + r * 0.23, cy - r * 0.16, r * 0.22, r * 0.72));
            break;
        }
    }
    p.restore();
}

void drawUpgradeActionButton(QPainter& p, const RetroButton& btn, bool vehicleLocked, bool maxed, bool canAfford, bool hiRes) {
    const qreal pressDy = (btn.isEnabled() && btn.isPressed()) ? 1.5 : 0.0;
    const QRectF r(btn.x(), btn.y() + pressDy, btn.width(), btn.height());
    const qreal rad = hiRes ? 8.0 : 6.0;

    if (vehicleLocked || maxed || !canAfford) {
        QLinearGradient bg(r.topLeft(), r.bottomLeft());
        bg.setColorAt(0.0, QColor(28, 37, 50, 235));
        bg.setColorAt(1.0, QColor(16, 22, 32, 245));
        p.setBrush(bg);
        p.setPen(QPen(QColor(68, 86, 108, 180), 1.2));
        p.drawRoundedRect(r, rad, rad);

        const QString lbl = QString::fromStdString(btn.text());
        QFont f = makeUiFont(hiRes ? 11 : 9, true, false);
        while (f.pixelSize() > 7 && QFontMetrics(f).horizontalAdvance(lbl) > r.width() - (vehicleLocked ? 28.0 : 12.0)) {
            f.setPixelSize(f.pixelSize() - 1);
        }
        p.setFont(f);
        QFontMetrics fm(f);
        int tw = fm.horizontalAdvance(lbl);
        qreal iconW = vehicleLocked ? (hiRes ? 13.0 : 10.0) : 0.0;
        qreal gap = vehicleLocked ? 5.0 : 0.0;
        qreal sx = r.center().x() - (iconW + gap + tw) * 0.5;
        qreal cy = r.center().y();

        if (vehicleLocked) {
            QColor lc(152, 170, 190);
            p.setPen(QPen(lc, 1.5));
            p.setBrush(Qt::NoBrush);
            p.drawArc(QRectF(sx + 2.0, cy - iconW * 0.58, iconW - 4.0, iconW * 0.65), 0, 180 * 16);
            p.setPen(Qt::NoPen);
            p.setBrush(lc);
            p.drawRoundedRect(QRectF(sx + 0.5, cy - iconW * 0.10, iconW - 1.0, iconW * 0.62), 1.8, 1.8);
        }

        p.setPen(QColor(152, 170, 190));
        p.drawText(QRectF(sx + iconW + gap, r.top(), tw + 6.0, r.height()), Qt::AlignLeft | Qt::AlignVCenter, lbl);
    } else {
        int lift = btn.isHovered() ? 18 : 0;
        QLinearGradient bg(r.topLeft(), r.bottomLeft());
        bg.setColorAt(0.0, QColor(255, std::min(255, 204 + lift), std::min(255, 48 + lift)));
        bg.setColorAt(0.55, QColor(246, std::min(255, 152 + lift), 14));
        bg.setColorAt(1.0, QColor(208, 106, 6));
        p.setBrush(bg);
        p.setPen(QPen(QColor(255, 232, 146, 225), 1.4));
        p.drawRoundedRect(r, rad, rad);

        const QString lbl = QString::fromStdString(btn.text());
        QFont f = makeUiFont(hiRes ? 13 : 10, true, false);
        while (f.pixelSize() > 8 && QFontMetrics(f).horizontalAdvance(lbl) > r.width() - 12.0) {
            f.setPixelSize(f.pixelSize() - 1);
        }
        p.setFont(f);
        p.setPen(QColor(24, 15, 4));
        p.drawText(r, Qt::AlignCenter, lbl);
    }
}

void drawUnlockCtaButton(QPainter& p, const RetroButton& btn, int cost, bool canAfford, bool hiRes) {
    const qreal pressDy = (btn.isEnabled() && btn.isPressed()) ? 1.5 : 0.0;
    const QRectF r(btn.x(), btn.y() + pressDy, btn.width(), btn.height());
    const qreal rad = hiRes ? 11.0 : 9.0;

    if (canAfford) {
        p.setPen(QPen(QColor(255, 168, 0, 75), 5.0));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(r.adjusted(-1.5, -1.5, 1.5, 1.5), rad + 1.5, rad + 1.5);
    }

    QLinearGradient bg(r.topLeft(), r.bottomLeft());
    if (canAfford) {
        int lift = btn.isHovered() ? 18 : 0;
        bg.setColorAt(0.0, QColor(255, std::min(255, 208 + lift), std::min(255, 52 + lift)));
        bg.setColorAt(0.55, QColor(246, std::min(255, 154 + lift), 16));
        bg.setColorAt(1.0, QColor(212, 108, 6));
        p.setPen(QPen(QColor(255, 234, 152, 235), 1.6));
    } else {
        bg.setColorAt(0.0, QColor(52, 66, 82, 235));
        bg.setColorAt(1.0, QColor(28, 38, 50, 245));
        p.setPen(QPen(QColor(86, 106, 128, 190), 1.3));
    }
    p.setBrush(bg);
    p.drawRoundedRect(r, rad, rad);

    // Padlock + "UNLOCK  $15,000"
    const QString pre = "UNLOCK  ";
    const QString val = "$" + QString::fromStdString(UIComponents::formatNumber(cost));
    QFont pf = makeUiFont(hiRes ? 14 : 11, true, false);
    QFont vf = makeUiFont(hiRes ? 15 : 12, true, true);
    QFontMetrics pfm(pf);
    QFontMetrics vfm(vf);
    const qreal lockW = hiRes ? 14.0 : 11.0;
    const qreal totalW = lockW + 8.0 + pfm.horizontalAdvance(pre) + vfm.horizontalAdvance(val);
    qreal sx = r.center().x() - totalW * 0.5;
    qreal cy = r.center().y();

    QColor fg = canAfford ? QColor(26, 16, 4) : QColor(148, 166, 186);
    p.setPen(QPen(fg, 1.8));
    p.setBrush(Qt::NoBrush);
    p.drawArc(QRectF(sx + 2.0, cy - lockW * 0.58, lockW - 4.0, lockW * 0.65), 0, 180 * 16);
    p.setPen(Qt::NoPen);
    p.setBrush(fg);
    p.drawRoundedRect(QRectF(sx, cy - lockW * 0.12, lockW, lockW * 0.64), 2.0, 2.0);
    sx += lockW + 8.0;

    p.setFont(pf);
    p.setPen(fg);
    qreal pw = pfm.horizontalAdvance(pre);
    p.drawText(QRectF(sx, r.top(), pw + 4.0, r.height()), Qt::AlignLeft | Qt::AlignVCenter, pre);
    sx += pw;

    p.setFont(vf);
    p.setPen(canAfford ? QColor(255, 252, 240) : QColor(168, 184, 202));
    p.drawText(QRectF(sx, r.top(), vfm.horizontalAdvance(val) + 8.0, r.height()), Qt::AlignLeft | Qt::AlignVCenter, val);
}

} // namespace

GarageScreen::GarageScreen()
    : m_width(Theme::VIRTUAL_WIDTH)
    , m_height(Theme::VIRTUAL_HEIGHT)
    , m_animTime(0.0f)
    , m_carBounceY(0.0f)
    , m_carBounceVel(0.0f)
    , m_flashCardIdx(-1)
    , m_flashTimer(0.0f)
    , m_viewedVehicle(Physics::VehicleType::OFFROADER)
    , m_activeTab(0)
    , m_navSection(0)
    , m_btnBack(24, 15, 140, 38, "< MENU", 0xFF37474F)
    , m_btnDrive(1090, 15, 166, 38, "DRIVE >", Theme::GREEN_GAS)
    , m_btnToggleRacer(176, 15, 114, 38, "RACER 1", 0xFF7C4DFF)
    , m_btnNavVehicle(24, 124, 132, 56, "VEHICLE", Theme::GOLD)
    , m_btnNavTuning(24, 194, 132, 56, "TUNING", 0xFF263238)
    , m_btnNavUpgrades(24, 264, 132, 56, "UPGRADES", 0xFF263238)
    , m_btnPrevVeh(0, 0, 42, 40, "<", 0xFF2A394A)
    , m_btnNextVeh(0, 0, 42, 40, ">", 0xFF2A394A)
    , m_btnUnlockVeh(0, 0, 218, 44, "UNLOCK", Theme::GOLD)
    , m_btnPrevDriver(0, 0, 38, 40, "<", 0xFF2A394A)
    , m_btnNextDriver(0, 0, 38, 40, ">", 0xFF2A394A)
    , m_btnTabPowertrain(0, 0, 246, 38, "1. POWERTRAIN & TRACTION", Theme::GOLD)
    , m_btnTabChassis(0, 0, 246, 38, "2. HANDLING & CHASSIS", 0xFF263238)
{
    m_btnBack.setKeyHint("ESC");
    m_btnDrive.setKeyHint("ENTER");
    m_btnToggleRacer.setKeyHint("R");
    for (int i = 0; i < Core::ProfileManager::UPGRADE_COUNT; ++i) {
        m_btnUpgrades[i] = RetroButton(0, 0, 136, 44, "UPGRADE", Theme::GOLD);
    }
    setDimensions(m_width, m_height);
}

void GarageScreen::setButtonSound(std::function<void()> cb) {
    m_btnBack.setOnSound(cb);
    m_btnDrive.setOnSound(cb);
    m_btnToggleRacer.setOnSound(cb);
    m_btnNavVehicle.setOnSound(cb);
    m_btnNavTuning.setOnSound(cb);
    m_btnNavUpgrades.setOnSound(cb);
    m_btnPrevVeh.setOnSound(cb);
    m_btnNextVeh.setOnSound(cb);
    m_btnUnlockVeh.setOnSound(cb);
    m_btnPrevDriver.setOnSound(cb);
    m_btnNextDriver.setOnSound(cb);
    m_btnTabPowertrain.setOnSound(cb);
    m_btnTabChassis.setOnSound(cb);
    for (int i = 0; i < Core::ProfileManager::UPGRADE_COUNT; ++i) {
        m_btnUpgrades[i].setOnSound(cb);
    }
}

void GarageScreen::setDimensions(int width, int height) {
    m_width = width;
    m_height = height;

    if (width <= 760) {
        const auto hide = [](RetroButton& b) {
            b.setPosition(-1000, -1000);
            b.setSize(10, 10);
        };

        m_btnBack.setPosition(8, 6);
        m_btnBack.setSize(100, 28);
        m_btnDrive.setPosition(width - 116, 6);
        m_btnDrive.setSize(108, 28);
        m_coinX = m_btnDrive.x() - 8 - 142;
        m_coinY = 6;
        m_coinW = 142;
        m_coinH = 28;
        m_headerX = 220;
        m_headerY = 4;
        m_headerW = 226;
        m_headerH = 28;
        if (m_multiplayerFlow && m_navSection == 0) {
            m_btnToggleRacer.setPosition(width - 376, 82);
            m_btnToggleRacer.setSize(88, 28);
        } else {
            hide(m_btnToggleRacer);
        }

        const int navY = 40;
        const int navH = 28;
        const int navGap = 6;
        const int navW = (width - 16 - 2 * navGap) / 3;
        m_btnNavVehicle.setPosition(8, navY);
        m_btnNavVehicle.setSize(navW, navH);
        m_btnNavTuning.setPosition(8 + navW + navGap, navY);
        m_btnNavTuning.setSize(navW, navH);
        m_btnNavUpgrades.setPosition(8 + 2 * (navW + navGap), navY);
        m_btnNavUpgrades.setSize(navW, navH);

        if (m_navSection == 0) {
            m_showX = 8;
            m_showY = 74;
            m_showW = 440;
            m_showH = 250;

            m_btnPrevVeh.setPosition(16, 84);
            m_btnPrevVeh.setSize(36, 32);
            m_btnNextVeh.setPosition(m_showX + m_showW - 52, 84);
            m_btnNextVeh.setSize(36, 32);
            m_btnUnlockVeh.setPosition(8, 332);
            m_btnUnlockVeh.setSize(440, 38);

            m_btnPrevDriver.setPosition(464, 284);
            m_btnPrevDriver.setSize(30, 30);
            m_btnNextDriver.setPosition(width - 46, 284);
            m_btnNextDriver.setSize(30, 30);

            m_rightX = 456;
            m_rightW = width - 456 - 8;
            m_rightPanelY = 74;
            m_rightPanelH = 250;

            hide(m_btnTabPowertrain);
            hide(m_btnTabChassis);
            for (int i = 0; i < Core::ProfileManager::UPGRADE_COUNT; ++i) {
                hide(m_btnUpgrades[i]);
            }
        } else {
            hide(m_btnPrevVeh);
            hide(m_btnNextVeh);
            hide(m_btnUnlockVeh);
            hide(m_btnPrevDriver);
            hide(m_btnNextDriver);

            m_showX = 8;
            m_showY = 74;
            m_showW = width - 16;
            m_showH = 250;

            const int tabY = 78;
            const int tabH = 30;
            const int tabGap = 6;
            const int tabW = (width - 16 - tabGap) / 2;
            m_btnTabPowertrain.setPosition(8, tabY);
            m_btnTabPowertrain.setSize(tabW, tabH);
            m_btnTabChassis.setPosition(8 + tabW + tabGap, tabY);
            m_btnTabChassis.setSize(tabW, tabH);

            m_rightX = 8;
            m_rightPanelY = 114;
            m_rightW = width - 16;
            m_rightPanelH = height - m_rightPanelY - 8;

            const int panelPad = 8;
            const int rowGap = 8;
            const int rowH = (m_rightPanelH - 2 * panelPad - 3 * rowGap) / 4;
            const int upgBtnW = 118;
            const int upgBtnH = 40;
            const int upgBtnX = m_rightX + m_rightW - panelPad - upgBtnW;
            for (int i = 0; i < 4; ++i) {
                const int rowY = m_rightPanelY + panelPad + i * (rowH + rowGap);
                const int btnY = rowY + (rowH - upgBtnH) / 2;
                m_btnUpgrades[i].setPosition(upgBtnX, btnY);
                m_btnUpgrades[i].setSize(upgBtnW, upgBtnH);
                m_btnUpgrades[i + 4].setPosition(upgBtnX, btnY);
                m_btnUpgrades[i + 4].setSize(upgBtnW, upgBtnH);
            }
        }
        m_btnBack.setKeyHint("");
        m_btnDrive.setKeyHint("");
        m_btnToggleRacer.setKeyHint("");
        m_btnPrevVeh.setKeyHint("");
        m_btnNextVeh.setKeyHint("");
        m_btnUnlockVeh.setKeyHint("");
        m_btnPrevDriver.setKeyHint("");
        m_btnNextDriver.setKeyHint("");
        m_btnTabPowertrain.setKeyHint("");
        m_btnTabChassis.setKeyHint("");
        for (int i = 0; i < Core::ProfileManager::UPGRADE_COUNT; ++i) {
            m_btnUpgrades[i].setKeyHint("");
        }
        return;
    }

    const bool hiRes = (width >= 1200 && height >= 700);
    const int marginX = hiRes ? 24 : 14;
    const int topY = hiRes ? 15 : 10;
    const int topBtnH = hiRes ? 38 : 30;
    const int cx = m_width / 2;

    // Header & top bar buttons
    m_btnBack.setPosition(marginX, topY);
    m_btnBack.setSize(hiRes ? 140 : 112, topBtnH);

    int driveW = hiRes ? 166 : 132;
    m_btnDrive.setPosition(m_width - driveW - marginX, topY);
    m_btnDrive.setSize(driveW, topBtnH);

    m_coinW = hiRes ? 192 : 148;
    m_coinH = topBtnH;
    m_coinX = m_btnDrive.x() - (hiRes ? 14 : 10) - m_coinW;
    m_coinY = topY;

    m_headerW = hiRes ? 360 : 260;
    m_headerH = hiRes ? 54 : 42;
    m_headerX = cx - m_headerW / 2;
    m_headerY = hiRes ? 6 : 4;

    m_btnToggleRacer.setPosition(m_btnBack.x() + m_btnBack.width() + (hiRes ? 12 : 8), topY);
    m_btnToggleRacer.setSize(hiRes ? 114 : 90, topBtnH);

    // Column 1: Left Sidebar Navigation
    const int bodyTop = hiRes ? 94 : 68;
    const int navW = hiRes ? 132 : 102;
    const int navBtnH = hiRes ? 56 : 42;
    const int navGap = hiRes ? 14 : 10;
    const int navStartY = hiRes ? 124 : 88;

    m_btnNavVehicle.setPosition(marginX, navStartY);
    m_btnNavVehicle.setSize(navW, navBtnH);
    m_btnNavTuning.setPosition(marginX, navStartY + navBtnH + navGap);
    m_btnNavTuning.setSize(navW, navBtnH);
    m_btnNavUpgrades.setPosition(marginX, navStartY + 2 * (navBtnH + navGap));
    m_btnNavUpgrades.setSize(navW, navBtnH);

    // Column 2: Center Vehicle Showcase Panel
    m_showX = marginX + navW + (hiRes ? 18 : 12);
    m_showY = bodyTop;
    m_showW = hiRes ? 560 : 418;
    m_showH = hiRes ? 544 : 408;

    const int vehRowY = m_showY + (hiRes ? 14 : 10);
    const int vehRowH = hiRes ? 40 : 30;
    const int vehArrowW = hiRes ? 42 : 32;
    const int vehInset = hiRes ? 96 : 64;
    m_btnPrevVeh.setPosition(m_showX + vehInset, vehRowY);
    m_btnPrevVeh.setSize(vehArrowW, vehRowH);
    m_btnNextVeh.setPosition(m_showX + m_showW - vehInset - vehArrowW, vehRowY);
    m_btnNextVeh.setSize(vehArrowW, vehRowH);

    // Driver Carousel below showcase
    const int drvY = m_showY + m_showH + (hiRes ? 14 : 10);
    const int drvH = hiRes ? 40 : 32;
    const int drvTotalW = hiRes ? 372 : 292;
    const int drvArrowW = hiRes ? 38 : 30;
    const int drvStartX = m_showX + (m_showW - drvTotalW) / 2;
    m_btnPrevDriver.setPosition(drvStartX, drvY);
    m_btnPrevDriver.setSize(drvArrowW, drvH);
    m_btnNextDriver.setPosition(drvStartX + drvTotalW - drvArrowW, drvY);
    m_btnNextDriver.setSize(drvArrowW, drvH);

    // Column 3: Right Upgrades & Tuning Panel
    m_rightX = m_showX + m_showW + (hiRes ? 20 : 14);
    m_rightW = m_width - m_rightX - marginX;

    const int tabH = hiRes ? 38 : 30;
    const int tabGap = hiRes ? 10 : 8;
    const int tabW = (m_rightW - tabGap) / 2;
    m_btnTabPowertrain.setPosition(m_rightX, bodyTop);
    m_btnTabPowertrain.setSize(tabW, tabH);
    m_btnTabChassis.setPosition(m_rightX + tabW + tabGap, bodyTop);
    m_btnTabChassis.setSize(tabW, tabH);

    m_rightPanelY = bodyTop + tabH - 2;
    m_rightPanelH = (m_showY + m_showH) - m_rightPanelY;

    // 4 Stacked Horizontal Upgrade Rows inside Right Panel
    const int panelPad = hiRes ? 14 : 10;
    const int rowGap = hiRes ? 12 : 8;
    const int rowH = (m_rightPanelH - 2 * panelPad - 3 * rowGap) / 4;
    const int upgBtnW = hiRes ? 138 : 108;
    const int upgBtnH = hiRes ? 44 : 34;
    const int upgBtnX = m_rightX + m_rightW - panelPad - upgBtnW - (hiRes ? 10 : 8);

    for (int i = 0; i < 4; ++i) {
        int rowY = m_rightPanelY + panelPad + i * (rowH + rowGap);
        int btnY = rowY + (rowH - upgBtnH) / 2;
        m_btnUpgrades[i].setPosition(upgBtnX, btnY);
        m_btnUpgrades[i].setSize(upgBtnW, upgBtnH);
        m_btnUpgrades[i + 4].setPosition(upgBtnX, btnY);
        m_btnUpgrades[i + 4].setSize(upgBtnW, upgBtnH);
    }

    // Bottom Unlock / Active Vehicle CTA below Right Panel
    const int ctaW = hiRes ? 224 : 178;
    const int ctaH = hiRes ? 44 : 34;
    const int ctaX = m_rightX + (m_rightW - ctaW) / 2;
    const int ctaY = m_showY + m_showH + (hiRes ? 12 : 9);
    m_btnUnlockVeh.setPosition(ctaX, ctaY);
    m_btnUnlockVeh.setSize(ctaW, ctaH);
    m_btnBack.setKeyHint("ESC");
    m_btnDrive.setKeyHint("ENTER");
    m_btnToggleRacer.setKeyHint("R");
}

void GarageScreen::onMouseMove(int px, int py) {
    m_btnBack.onMouseMove(px, py);
    m_btnDrive.onMouseMove(px, py);
    m_btnToggleRacer.onMouseMove(px, py);
    m_btnNavVehicle.onMouseMove(px, py);
    m_btnNavTuning.onMouseMove(px, py);
    m_btnNavUpgrades.onMouseMove(px, py);
    m_btnPrevVeh.onMouseMove(px, py);
    m_btnNextVeh.onMouseMove(px, py);
    m_btnUnlockVeh.onMouseMove(px, py);
    m_btnPrevDriver.onMouseMove(px, py);
    m_btnNextDriver.onMouseMove(px, py);
    m_btnTabPowertrain.onMouseMove(px, py);
    m_btnTabChassis.onMouseMove(px, py);

    int startIdx = (m_activeTab == 0) ? 0 : 4;
    for (int i = startIdx; i < startIdx + 4; ++i) {
        m_btnUpgrades[i].onMouseMove(px, py);
    }
}

bool GarageScreen::onMouseDown(int px, int py, Core::ProfileManager& profile) {
    if (m_btnBack.onMouseDown(px, py)) return true;
    if (m_btnDrive.onMouseDown(px, py)) return true;
    if (m_multiplayerFlow && m_btnToggleRacer.onMouseDown(px, py)) return true;

    if (m_btnNavVehicle.onMouseDown(px, py)) return true;
    if (m_btnNavTuning.onMouseDown(px, py)) return true;
    if (m_btnNavUpgrades.onMouseDown(px, py)) return true;

    if (m_btnPrevVeh.onMouseDown(px, py)) return true;
    if (m_btnNextVeh.onMouseDown(px, py)) return true;
    if (!m_multiplayerFlow && !profile.isVehicleUnlocked(m_viewedVehicle) && m_btnUnlockVeh.onMouseDown(px, py)) return true;

    if (m_btnPrevDriver.onMouseDown(px, py)) return true;
    if (m_btnNextDriver.onMouseDown(px, py)) return true;

    if (m_btnTabPowertrain.onMouseDown(px, py)) return true;
    if (m_btnTabChassis.onMouseDown(px, py)) return true;

    int startIdx = (m_activeTab == 0) ? 0 : 4;
    for (int i = startIdx; i < startIdx + 4; ++i) {
        if (m_btnUpgrades[i].onMouseDown(px, py)) return true;
    }

    // Click inside showcase turntable triggers playful suspension bounce
    int vehCx = m_showX + m_showW / 2;
    int vehCy = m_showY + m_showH / 2 - 20;
    if (px >= vehCx - 150 && px <= vehCx + 150 && py >= vehCy - 80 && py <= vehCy + 80) {
        m_carBounceVel = -180.0f;
        return true;
    }

    return false;
}

void GarageScreen::onMouseUp(int px, int py, Core::ProfileManager& profile) {
    m_btnBack.onMouseUp(px, py);
    m_btnDrive.onMouseUp(px, py);

    if (m_multiplayerFlow && m_btnToggleRacer.isPressed() && m_btnToggleRacer.contains(px, py)) {
        m_activeRacer = (m_activeRacer == 0) ? 1 : 0;
        m_carBounceVel = -90.0f;
    }
    m_btnToggleRacer.onMouseUp(px, py);

    // Left Sidebar Navigation
    if (m_btnNavVehicle.isPressed() && m_btnNavVehicle.contains(px, py)) {
        m_navSection = 0;
        m_carBounceVel = -110.0f;
        if (m_width <= 760) setDimensions(m_width, m_height);
    }
    m_btnNavVehicle.onMouseUp(px, py);

    if (m_btnNavTuning.isPressed() && m_btnNavTuning.contains(px, py)) {
        m_navSection = 1;
        m_activeTab = 1;
        if (m_width <= 760) setDimensions(m_width, m_height);
    }
    m_btnNavTuning.onMouseUp(px, py);

    if (m_btnNavUpgrades.isPressed() && m_btnNavUpgrades.contains(px, py)) {
        m_navSection = 2;
        m_activeTab = 0;
        if (m_width <= 760) setDimensions(m_width, m_height);
    }
    m_btnNavUpgrades.onMouseUp(px, py);

    // Vehicle Carousel
    if (m_btnPrevVeh.isPressed() && m_btnPrevVeh.contains(px, py)) {
        int total = static_cast<int>(Physics::VehicleType::COUNT);
        if (m_multiplayerFlow && m_activeRacer == 1) {
            int cur = static_cast<int>(m_p2Vehicle);
            m_p2Vehicle = static_cast<Physics::VehicleType>((cur + total - 1) % total);
        } else {
            int cur = static_cast<int>(m_viewedVehicle);
            m_viewedVehicle = static_cast<Physics::VehicleType>((cur + total - 1) % total);
            if (profile.isVehicleUnlocked(m_viewedVehicle)) {
                profile.setSelectedVehicle(m_viewedVehicle);
            }
        }
        m_carBounceVel = -130.0f;
    }
    m_btnPrevVeh.onMouseUp(px, py);

    if (m_btnNextVeh.isPressed() && m_btnNextVeh.contains(px, py)) {
        int total = static_cast<int>(Physics::VehicleType::COUNT);
        if (m_multiplayerFlow && m_activeRacer == 1) {
            int cur = static_cast<int>(m_p2Vehicle);
            m_p2Vehicle = static_cast<Physics::VehicleType>((cur + 1) % total);
        } else {
            int cur = static_cast<int>(m_viewedVehicle);
            m_viewedVehicle = static_cast<Physics::VehicleType>((cur + 1) % total);
            if (profile.isVehicleUnlocked(m_viewedVehicle)) {
                profile.setSelectedVehicle(m_viewedVehicle);
            }
        }
        m_carBounceVel = -130.0f;
    }
    m_btnNextVeh.onMouseUp(px, py);

    // Unlock Vehicle Button
    if (!m_multiplayerFlow && !profile.isVehicleUnlocked(m_viewedVehicle) && m_btnUnlockVeh.isPressed() && m_btnUnlockVeh.contains(px, py)) {
        if (profile.unlockVehicleWithCoins(m_viewedVehicle)) {
            m_carBounceVel = -220.0f;
            m_flashCardIdx = 99;
            m_flashTimer = 0.5f;
            if (m_onVehicleUnlocked) m_onVehicleUnlocked();
        }
    }
    m_btnUnlockVeh.onMouseUp(px, py);

    // Driver Carousel
    if (m_btnPrevDriver.isPressed() && m_btnPrevDriver.contains(px, py)) {
        int total = static_cast<int>(Physics::DriverType::COUNT);
        if (m_multiplayerFlow && m_activeRacer == 1) {
            int cur = static_cast<int>(m_p2Driver);
            m_p2Driver = static_cast<Physics::DriverType>((cur + total - 1) % total);
        } else {
            int cur = static_cast<int>(profile.selectedDriver());
            profile.setSelectedDriver(static_cast<Physics::DriverType>((cur + total - 1) % total));
        }
        m_carBounceVel = -70.0f;
    }
    m_btnPrevDriver.onMouseUp(px, py);

    if (m_btnNextDriver.isPressed() && m_btnNextDriver.contains(px, py)) {
        int total = static_cast<int>(Physics::DriverType::COUNT);
        if (m_multiplayerFlow && m_activeRacer == 1) {
            int cur = static_cast<int>(m_p2Driver);
            m_p2Driver = static_cast<Physics::DriverType>((cur + 1) % total);
        } else {
            int cur = static_cast<int>(profile.selectedDriver());
            profile.setSelectedDriver(static_cast<Physics::DriverType>((cur + 1) % total));
        }
        m_carBounceVel = -70.0f;
    }
    m_btnNextDriver.onMouseUp(px, py);

    // Category Tabs
    if (m_btnTabPowertrain.isPressed() && m_btnTabPowertrain.contains(px, py)) {
        m_activeTab = 0;
        m_navSection = 2;
        if (m_width <= 760) setDimensions(m_width, m_height);
    }
    m_btnTabPowertrain.onMouseUp(px, py);

    if (m_btnTabChassis.isPressed() && m_btnTabChassis.contains(px, py)) {
        m_activeTab = 1;
        m_navSection = 1;
        if (m_width <= 760) setDimensions(m_width, m_height);
    }
    m_btnTabChassis.onMouseUp(px, py);

    // Upgrade Purchases
    int startIdx = (m_activeTab == 0) ? 0 : 4;
    for (int i = startIdx; i < startIdx + 4; ++i) {
        if (m_btnUpgrades[i].isPressed() && m_btnUpgrades[i].contains(px, py)) {
            if (profile.isVehicleUnlocked(m_viewedVehicle)) {
                if (profile.purchaseUpgrade(m_viewedVehicle, s_cards[i].type)) {
                    m_carBounceVel = -150.0f;
                    m_flashCardIdx = i;
                    m_flashTimer = 0.4f;
                    if (m_onUpgradePurchased) m_onUpgradePurchased();
                }
            }
        }
        m_btnUpgrades[i].onMouseUp(px, py);
    }
}

void GarageScreen::update(float dt) {
    m_animTime += dt;
    if (m_flashTimer > 0.0f) {
        m_flashTimer -= dt;
    }

    // Damped harmonic spring bounce for vehicle preview
    float k = 160.0f;
    float c = 11.0f;
    float force = -k * m_carBounceY - c * m_carBounceVel;
    m_carBounceVel += force * dt;
    m_carBounceY += m_carBounceVel * dt;
}

void GarageScreen::drawWorkshopBackdrop(Graphics::Framebuffer& fb) {
    QPainter p(&fb.getImage());
    p.setRenderHint(QPainter::Antialiasing, true);

    // 1. Dark atmospheric workshop wall & ceiling gradient
    QLinearGradient bg(0, 0, 0, m_height);
    bg.setColorAt(0.0, QColor(11, 16, 24));
    bg.setColorAt(0.55, QColor(20, 29, 40));
    bg.setColorAt(0.78, QColor(16, 23, 33));
    bg.setColorAt(1.0, QColor(10, 14, 20));
    p.fillRect(0, 0, m_width, m_height, bg);

    // 2. Subtle warm overhead garage lamp glows on left & right bays
    QRadialGradient leftLamp(m_width * 0.05, m_height * 0.25, m_width * 0.22);
    leftLamp.setColorAt(0.0, QColor(255, 168, 62, 42));
    leftLamp.setColorAt(1.0, QColor(255, 168, 62, 0));
    p.fillRect(0, 0, m_width, m_height, leftLamp);

    QRadialGradient rightLamp(m_width * 0.95, m_height * 0.22, m_width * 0.22);
    rightLamp.setColorAt(0.0, QColor(140, 196, 255, 34));
    rightLamp.setColorAt(1.0, QColor(140, 196, 255, 0));
    p.fillRect(0, 0, m_width, m_height, rightLamp);

    // 3. Structural garage wall ribs & reflective concrete floor horizon
    const qreal floorY = m_height * 0.78;
    p.setPen(QPen(QColor(46, 62, 82, 55), 1.5));
    for (int x = 80; x < m_width; x += 140) {
        p.drawLine(QPointF(x, 66), QPointF(x, floorY));
    }
    p.setPen(QPen(QColor(72, 94, 120, 90), 1.5));
    p.drawLine(QPointF(0, floorY), QPointF(m_width, floorY));

    // Floor reflection sheen
    QLinearGradient floorGrad(0, floorY, 0, m_height);
    floorGrad.setColorAt(0.0, QColor(28, 38, 52, 130));
    floorGrad.setColorAt(1.0, QColor(8, 12, 18, 235));
    p.fillRect(QRectF(0, floorY, m_width, m_height - floorY), floorGrad);

    // 4. Subtle dark header strip with glowing bottom divider
    const qreal topBarH = (m_height >= 700) ? 68.0 : 52.0;
    QLinearGradient topStrip(0, 0, 0, topBarH);
    topStrip.setColorAt(0.0, QColor(8, 12, 19, 240));
    topStrip.setColorAt(1.0, QColor(12, 18, 28, 215));
    p.fillRect(QRectF(0, 0, m_width, topBarH), topStrip);
    p.setPen(QPen(QColor(68, 90, 116, 150), 1.2));
    p.drawLine(QPointF(0, topBarH), QPointF(m_width, topBarH));
}

void GarageScreen::drawVehicleShowcase(Graphics::Framebuffer& fb, const Core::ProfileManager& profile,
                                       Physics::VehicleType displayVeh, Physics::DriverType displayDriver) {
    const bool hiRes = (m_width >= 1200 && m_height >= 700);
    const QRectF showR(m_showX, m_showY, m_showW, m_showH);
    const qreal rad = hiRes ? 14.0 : 11.0;

    // 1. Showcase Bay Frame + Ambient Turntable + Wall Stencil
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        // Drop shadow
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(3, 7, 14, 155));
        p.drawRoundedRect(showR.translated(0.0, 3.5), rad, rad);

        // Clipped interior bay background
        QPainterPath clip;
        clip.addRoundedRect(showR, rad, rad);
        p.save();
        p.setClipPath(clip);

        QLinearGradient bayBg(showR.topLeft(), showR.bottomLeft());
        bayBg.setColorAt(0.0, QColor(18, 26, 38, 236));
        bayBg.setColorAt(0.58, QColor(24, 34, 48, 236));
        bayBg.setColorAt(0.72, QColor(16, 22, 32, 244));
        bayBg.setColorAt(1.0, QColor(11, 16, 24, 248));
        p.fillRect(showR, bayBg);

        // Overhead cool spotlight cone
        const qreal cx = showR.center().x();
        QRadialGradient spot(cx, showR.top() + showR.height() * 0.34, showR.width() * 0.44);
        spot.setColorAt(0.0, QColor(150, 200, 255, 48));
        spot.setColorAt(0.6, QColor(80, 126, 178, 18));
        spot.setColorAt(1.0, QColor(0, 0, 0, 0));
        p.fillRect(showR, spot);

        // Subtle "HCR" garage wall stencil on left back wall
        p.setFont(makeUiFont(hiRes ? 30 : 22, true, true));
        p.setPen(QColor(180, 206, 232, 42));
        p.drawText(QRectF(m_showX + (hiRes ? 28.0 : 18.0), m_showY + (hiRes ? 94.0 : 68.0), 110.0, 38.0),
                   Qt::AlignLeft | Qt::AlignVCenter, "HCR");
        drawCheckeredFlagVector(p, m_showX + (hiRes ? 102.0 : 72.0), m_showY + (hiRes ? 104.0 : 76.0),
                                hiRes ? 18.0 : 14.0, hiRes ? 12.0 : 9.0, true);

        // Glowing Orange Circular Turntable Platform under Vehicle
        const qreal turnY = m_showY + (hiRes ? 336.0 : 254.0);
        const qreal turnRx = hiRes ? 176.0 : 132.0;
        const qreal turnRy = hiRes ? 28.0 : 21.0;

        QRadialGradient orangeAura(cx, turnY, turnRx * 1.15);
        orangeAura.setColorAt(0.0, QColor(255, 148, 0, 88));
        orangeAura.setColorAt(0.65, QColor(255, 112, 0, 32));
        orangeAura.setColorAt(1.0, QColor(255, 112, 0, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(orangeAura);
        p.drawEllipse(QPointF(cx, turnY), turnRx * 1.15, turnRy * 1.65);

        // Dark metallic turntable platter
        QLinearGradient plat(cx, turnY - turnRy, cx, turnY + turnRy);
        plat.setColorAt(0.0, QColor(24, 34, 48, 240));
        plat.setColorAt(1.0, QColor(10, 15, 22, 248));
        p.setBrush(plat);
        p.setPen(QPen(QColor(255, 158, 22, 240), hiRes ? 3.0 : 2.2));
        p.drawEllipse(QPointF(cx, turnY), turnRx, turnRy);

        // Inner neon accent ring
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(255, 214, 92, 165), 1.3));
        p.drawEllipse(QPointF(cx, turnY), turnRx * 0.80, turnRy * 0.74);

        p.restore();

        // Outer glassmorphic border
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(68, 92, 118, 200), 1.5));
        p.drawRoundedRect(showR, rad, rad);

        // Vehicle Selector Bar at top of Showcase
        drawArrowSquareButton(p, m_btnPrevVeh, true, hiRes);
        drawArrowSquareButton(p, m_btnNextVeh, false, hiRes);

        const qreal pillX = m_btnPrevVeh.x() + m_btnPrevVeh.width() + (hiRes ? 8.0 : 6.0);
        const qreal pillW = m_btnNextVeh.x() - (hiRes ? 8.0 : 6.0) - pillX;
        const QRectF vehPill(pillX, m_btnPrevVeh.y(), pillW, m_btnPrevVeh.height());
        QLinearGradient vpBg(vehPill.topLeft(), vehPill.bottomLeft());
        vpBg.setColorAt(0.0, QColor(32, 44, 62, 242));
        vpBg.setColorAt(1.0, QColor(14, 21, 32, 248));
        p.setBrush(vpBg);
        p.setPen(QPen(QColor(96, 122, 152, 210), 1.3));
        p.drawRoundedRect(vehPill, hiRes ? 8.0 : 6.0, hiRes ? 8.0 : 6.0);

        const auto& vehCfg = Physics::VehicleRegistry::getConfig(displayVeh);
        QString vName = QString::fromStdString(vehCfg.name).toUpper();
        QFont vf = makeUiFont(hiRes ? 17 : 13, true, true);
        while (vf.pixelSize() > 9 && QFontMetrics(vf).horizontalAdvance(vName) > pillW - 16.0) {
            vf.setPixelSize(vf.pixelSize() - 1);
        }
        p.setFont(vf);
        p.setPen(QColor(246, 250, 255));
        p.drawText(vehPill, Qt::AlignCenter, vName);
    }

    // 2. Render Live Vehicle Sprite & Driver on the Turntable (no grey lift posts)
    const int vehCx = m_showX + m_showW / 2;
    const int vehCy = m_showY + (hiRes ? 286 : 212);
    Graphics::SpriteRenderer::renderGarageVehicle(fb, vehCx, vehCy, m_carBounceY, profile,
                                                  displayVeh, displayDriver, /*drawLift=*/false);

    // 3. Fleet / Power Pips Strip & 5 Telemetry Stat Cards
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal cx = m_showX + m_showW * 0.5;
        const int totalVeh = static_cast<int>(Physics::VehicleType::COUNT);
        const int curVehIdx = static_cast<int>(displayVeh);

        // Compact vehicle index / fleet pill below turntable
        const qreal stripW = hiRes ? 250.0 : 196.0;
        const qreal stripH = hiRes ? 24.0 : 19.0;
        const qreal stripY = m_showY + (hiRes ? 378.0 : 284.0);
        QRectF stripR(cx - stripW * 0.5, stripY, stripW, stripH);
        p.setBrush(QColor(12, 18, 28, 232));
        p.setPen(QPen(QColor(255, 168, 24, 180), 1.2));
        p.drawRoundedRect(stripR, stripH * 0.45, stripH * 0.45);

        const qreal pipPad = hiRes ? 14.0 : 10.0;
        const qreal pipGap = hiRes ? 5.0 : 4.0;
        const qreal pipW = (stripW - 2.0 * pipPad - (totalVeh - 1) * pipGap) / totalVeh;
        const qreal pipH = stripH - (hiRes ? 10.0 : 8.0);
        for (int v = 0; v < totalVeh; ++v) {
            QRectF pr(stripR.left() + pipPad + v * (pipW + pipGap), stripR.center().y() - pipH * 0.5, pipW, pipH);
            bool unlocked = profile.isVehicleUnlocked(static_cast<Physics::VehicleType>(v));
            bool isCur = (v == curVehIdx);
            if (isCur) {
                p.setBrush(QColor(255, 204, 36));
                p.setPen(QPen(QColor(255, 248, 200), 1.0));
            } else if (unlocked) {
                p.setBrush(QColor(235, 152, 20, 215));
                p.setPen(Qt::NoPen);
            } else {
                p.setBrush(QColor(42, 54, 70, 210));
                p.setPen(Qt::NoPen);
            }
            p.drawRoundedRect(pr, 2.2, 2.2);
        }

        // Subtle vehicle tagline between strip and telemetry chips
        const auto& cfg = Physics::VehicleRegistry::getConfig(displayVeh);
        QString tag = QString::fromStdString(cfg.tagline);
        QFont tf = makeUiFont(hiRes ? 11 : 9, false, true);
        p.setFont(tf);
        p.setPen(QColor(168, 188, 212));
        p.drawText(QRectF(m_showX + 16.0, stripY + stripH + (hiRes ? 10.0 : 6.0), m_showW - 32.0, 16.0),
                   Qt::AlignCenter, tag);

        // 5 Telemetry Spec Cards along bottom of Showcase
        int torquePct = static_cast<int>(profile.getEngineTorqueMultiplier(displayVeh) * 100);
        int gripPct = static_cast<int>(profile.getTireGripMultiplier(displayVeh) * 100);
        int topSpeed = static_cast<int>(cfg.baseTopSpeedKmh * profile.getTransmissionMultiplier(displayVeh));
        int curMass = static_cast<int>(cfg.mass * profile.getChassisMassMultiplier(displayVeh));
        int awdPct = static_cast<int>((cfg.base4wdSplit + profile.get4wdTorqueSplit(displayVeh)) * 200);
        awdPct = std::min(100, awdPct);

        struct SpecChip {
            const char* name;
            std::string val;
            int pct;
            uint32_t col;
        };

        SpecChip chips[5] = {
            {"TORQUE", std::to_string(torquePct) + "%", std::clamp(torquePct / 2, 0, 100), Theme::GOLD},
            {"GRIP", std::to_string(gripPct) + "%", std::clamp(gripPct / 2, 0, 100), Theme::CYAN_UPGRADE},
            {"SPEED", std::to_string(topSpeed) + " KM/H", std::clamp(topSpeed / 2, 0, 100), 0xFFFF5722},
            {"WEIGHT", std::to_string(curMass) + " KG", std::clamp(curMass / 15, 0, 100), 0xFF66BB6A},
            {"4WD", std::to_string(awdPct) + "%", awdPct, 0xFFCE93D8}
        };

        const qreal chipPadX = hiRes ? 14.0 : 10.0;
        const qreal chipGap = hiRes ? 8.0 : 5.0;
        const qreal chipW = (m_showW - 2.0 * chipPadX - 4.0 * chipGap) / 5.0;
        const qreal chipH = hiRes ? 46.0 : 36.0;
        const qreal chipY = m_showY + m_showH - chipH - (hiRes ? 14.0 : 10.0);

        for (int c = 0; c < 5; ++c) {
            QRectF cr(m_showX + chipPadX + c * (chipW + chipGap), chipY, chipW, chipH);
            p.setBrush(QColor(13, 21, 32, 238));
            p.setPen(QPen(QColor(54, 74, 98, 200), 1.1));
            p.drawRoundedRect(cr, 7.0, 7.0);

            QFont lf = makeUiFont(hiRes ? 9 : 7, true, false);
            p.setFont(lf);
            p.setPen(QColor(180, 196, 214));
            p.drawText(QRectF(cr.left() + 6.0, cr.top() + 5.0, cr.width() * 0.55, 14.0),
                       Qt::AlignLeft | Qt::AlignVCenter, chips[c].name);

            QString valStr = QString::fromStdString(chips[c].val);
            QFont vf = makeUiFont(hiRes ? 10 : 8, true, false);
            while (vf.pixelSize() > 7 && QFontMetrics(vf).horizontalAdvance(valStr) > cr.width() * 0.62) {
                vf.setPixelSize(vf.pixelSize() - 1);
            }
            p.setFont(vf);
            p.setPen(toQColor(chips[c].col));
            p.drawText(QRectF(cr.left() + 4.0, cr.top() + 5.0, cr.width() - 10.0, 14.0),
                       Qt::AlignRight | Qt::AlignVCenter, valStr);

            // Progress bar
            const qreal barX = cr.left() + 6.0;
            const qreal barY = cr.bottom() - (hiRes ? 13.0 : 10.0);
            const qreal barW = cr.width() - 12.0;
            const qreal barH = hiRes ? 6.0 : 5.0;
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(26, 38, 54));
            p.drawRoundedRect(QRectF(barX, barY, barW, barH), 3.0, 3.0);

            qreal fillW = (chips[c].pct / 100.0) * barW;
            if (fillW > 2.0) {
                QColor cc = toQColor(chips[c].col);
                p.setBrush(cc);
                p.drawRoundedRect(QRectF(barX, barY, fillW, barH), 3.0, 3.0);
                p.setBrush(QColor(255, 255, 255, 85));
                p.drawRoundedRect(QRectF(barX, barY, fillW, barH * 0.4), 2.0, 2.0);
            }
        }
    }
}

void GarageScreen::renderMobile(Graphics::Framebuffer& fb, Core::ProfileManager& profile) {
    const Physics::VehicleType displayVeh = (m_multiplayerFlow && m_activeRacer == 1) ? m_p2Vehicle : m_viewedVehicle;
    const Physics::DriverType displayDriver = (m_multiplayerFlow && m_activeRacer == 1) ? m_p2Driver : profile.selectedDriver();

    drawWorkshopBackdrop(fb);

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        drawMenuPillButton(p, m_btnBack, false);
        drawDriveHeaderButton(p, m_btnDrive, false);
        drawCoinPillWithPlus(p, m_coinX, m_coinY, m_coinW, m_coinH, profile.coins(), m_animTime, false);

        QFont titleFont = makeUiFont(18, true, true);
        p.setFont(titleFont);
        p.setPen(QColor(4, 8, 16, 220));
        p.drawText(QRectF(m_headerX + 2.0, m_headerY + 2.0, m_headerW, m_headerH), Qt::AlignCenter, "GARAGE");
        p.setPen(QColor(246, 250, 255));
        p.drawText(QRectF(m_headerX, m_headerY, m_headerW, m_headerH), Qt::AlignCenter, "GARAGE");
    }

    m_btnNavVehicle.setBaseColor(m_navSection == 0 ? Theme::GOLD : 0xFF263238);
    m_btnNavTuning.setBaseColor(m_navSection == 1 ? Theme::GOLD : 0xFF263238);
    m_btnNavUpgrades.setBaseColor(m_navSection == 2 ? Theme::GOLD : 0xFF263238);
    m_btnNavVehicle.render(fb, 2);
    m_btnNavTuning.render(fb, 2);
    m_btnNavUpgrades.render(fb, 2);

    if (m_multiplayerFlow && m_navSection == 0) {
        m_btnToggleRacer.setText(m_activeRacer == 0 ? "RACER 1" : "RACER 2");
        m_btnToggleRacer.render(fb, 2);
    }

    const auto& vehCfg = Physics::VehicleRegistry::getConfig(displayVeh);
    const bool isUnlocked = m_multiplayerFlow || profile.isVehicleUnlocked(displayVeh);
    const bool isSelected = (profile.selectedVehicle() == displayVeh);
    if (!m_multiplayerFlow && isUnlocked && !isSelected) {
        profile.setSelectedVehicle(displayVeh);
    }

    if (m_navSection == 0) {
        UIComponents::drawArcadePanel(fb, 8, 74, 440, 250, 0xEE090E18, Theme::CARD_BORDER,
                                      isSelected ? Theme::GOLD : 0xFF546E7A, 2, true, true);

        Graphics::SpriteRenderer::renderGarageVehicle(fb, 228, 190, m_carBounceY, profile,
                                                      displayVeh, displayDriver, false);

        {
            QPainter p(&fb.getImage());
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setRenderHint(QPainter::TextAntialiasing, true);

            QFont nameF = makeUiFont(13, true, false);
            QString name = QString::fromStdString(vehCfg.name).toUpper();
            while (nameF.pixelSize() > 9 && QFontMetrics(nameF).horizontalAdvance(name) > 380) {
                nameF.setPixelSize(nameF.pixelSize() - 1);
            }
            p.setFont(nameF);
            p.setPen(QColor(255, 198, 36));
            p.drawText(QRectF(64.0, 82.0, 232.0, 22.0), Qt::AlignCenter, name);

            p.setFont(makeUiFont(8, true, false));
            p.setPen(isUnlocked ? QColor(86, 232, 134) : QColor(255, 154, 110));
            p.drawText(QRectF(64.0, 108.0, 232.0, 16.0), Qt::AlignCenter,
                       isUnlocked ? (isSelected ? "ACTIVE VEHICLE" : "UNLOCKED") : "LOCKED - UNLOCK BELOW");

            p.setFont(makeUiFont(8, true, false));
            p.setPen(QColor(196, 214, 234));
            QString stats = QString("MASS %1 KG   TORQUE %2   TOP %3 KM/H")
                                .arg(static_cast<int>(vehCfg.mass))
                                .arg(static_cast<int>(vehCfg.basePeakTorque))
                                .arg(static_cast<int>(vehCfg.baseTopSpeedKmh));
            p.drawText(QRectF(20.0, 286.0, 416.0, 18.0), Qt::AlignCenter, stats);

            drawArrowSquareButton(p, m_btnPrevVeh, true, false);
            drawArrowSquareButton(p, m_btnNextVeh, false, false);
        }

        UIComponents::drawArcadePanel(fb, 456, 74, m_width - 464, 250, 0xEE090E18, Theme::CARD_BORDER,
                                      0xFF7C4DFF, 2, true, true);
        {
            QPainter p(&fb.getImage());
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setRenderHint(QPainter::TextAntialiasing, true);
            const int panelX = 456;
            const int panelW = m_width - 464;
            const auto& driverCfg = Physics::VehicleRegistry::getDriver(displayDriver);
            const QImage& portrait = Graphics::VehicleSprites::getDriverPortrait(displayDriver);

            p.setFont(makeUiFont(9, true, false));
            p.setPen(QColor(186, 204, 226));
            p.drawText(QRectF(panelX, 82.0, panelW, 18.0), Qt::AlignCenter, "DRIVER");

            const qreal portSz = 64.0;
            if (!portrait.isNull()) {
                p.drawImage(QRectF(panelX + (panelW - portSz) * 0.5, 108.0, portSz, portSz), portrait);
            }

            QFont df = makeUiFont(12, true, false);
            QString drvName = QString::fromStdString(driverCfg.name).toUpper();
            while (df.pixelSize() > 8 && QFontMetrics(df).horizontalAdvance(drvName) > panelW - 24) {
                df.setPixelSize(df.pixelSize() - 1);
            }
            p.setFont(df);
            p.setPen(toQColor(driverCfg.themeColor));
            p.drawText(QRectF(panelX + 12.0, 180.0, panelW - 24.0, 20.0), Qt::AlignCenter, drvName);

            p.setFont(makeUiFont(8, true, true));
            p.setPen(QColor(200, 216, 234));
            p.drawText(QRectF(panelX + 8.0, 202.0, panelW - 16.0, 30.0), Qt::AlignHCenter | Qt::AlignTop,
                       QString::fromStdString(driverCfg.title).toUpper());

            drawArrowSquareButton(p, m_btnPrevDriver, true, false);
            drawArrowSquareButton(p, m_btnNextDriver, false, false);
            p.setFont(makeUiFont(7, false, false));
            p.setPen(QColor(152, 172, 194));
            p.drawText(QRectF(panelX, 318.0, panelW, 14.0), Qt::AlignCenter, "PREV / NEXT DRIVER");
        }

        {
            QPainter p(&fb.getImage());
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setRenderHint(QPainter::TextAntialiasing, true);
            const QRectF cta(8, 332, 440, 38);
            if (!isUnlocked) {
                int cost = vehCfg.unlockCost;
                bool canAfford = (profile.coins() >= cost);
                m_btnUnlockVeh.setText("UNLOCK $" + UIComponents::formatNumber(cost));
                m_btnUnlockVeh.setBaseColor(canAfford ? Theme::GOLD : 0xFF455A64);
                m_btnUnlockVeh.setEnabled(canAfford);
                m_btnUnlockVeh.render(fb, 2);
            } else {
                QLinearGradient ag(cta.topLeft(), cta.bottomLeft());
                ag.setColorAt(0.0, QColor(24, 68, 42, 238));
                ag.setColorAt(1.0, QColor(14, 40, 24, 246));
                p.setBrush(ag);
                p.setPen(QPen(QColor(46, 224, 114, 225), 1.5));
                p.drawRoundedRect(cta, 8.0, 8.0);
                p.setFont(makeUiFont(11, true, false));
                p.setPen(QColor(92, 244, 150));
                p.drawText(cta, Qt::AlignCenter, "READY TO RIDE");
            }
        }
        return;
    }

    UIComponents::drawArcadePanel(fb, m_rightX, m_rightPanelY, m_rightW, m_rightPanelH,
                                  0xEE090E18, Theme::CARD_BORDER, 0xFF546E7A, 1, true, true);
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        drawCategoryTab(p, m_btnTabPowertrain, (m_activeTab == 0), false);
        drawCategoryTab(p, m_btnTabChassis, (m_activeTab == 1), false);

        const int panelPad = 8;
        const int rowGap = 8;
        const int rowH = (m_rightPanelH - 2 * panelPad - 3 * rowGap) / 4;
        const int startIdx = (m_activeTab == 0) ? 0 : 4;

        for (int i = 0; i < 4; ++i) {
            const int cardIdx = startIdx + i;
            const auto& meta = s_cards[cardIdx];
            const int rowX = m_rightX + panelPad;
            const int rowY = m_rightPanelY + panelPad + i * (rowH + rowGap);
            const int rowW = m_rightW - 2 * panelPad;
            const QRectF rowR(rowX, rowY, rowW, rowH);

            bool isFlashing = (m_flashTimer > 0.0f && m_flashCardIdx == cardIdx);
            QLinearGradient rBg(rowR.topLeft(), rowR.bottomLeft());
            rBg.setColorAt(0.0, QColor(26, 37, 52, 236));
            rBg.setColorAt(1.0, QColor(15, 22, 33, 244));
            p.setBrush(rBg);
            p.setPen(QPen(isFlashing ? QColor(255, 255, 255) : QColor(58, 78, 102, 195), isFlashing ? 2.0 : 1.2));
            p.drawRoundedRect(rowR, 8.0, 8.0);

            const qreal iconSz = 30.0;
            const qreal iconCx = rowX + 26.0;
            const qreal iconCy = rowR.center().y();
            drawVectorUpgradeIcon(p, iconCx, iconCy, iconSz, meta.type);

            const qreal textX = rowX + 50.0;
            const qreal titleW = 128.0;
            QFont nameF = makeUiFont(11, true, false);
            while (nameF.pixelSize() > 8 && QFontMetrics(nameF).horizontalAdvance(meta.name) > titleW) {
                nameF.setPixelSize(nameF.pixelSize() - 1);
            }
            p.setFont(nameF);
            p.setPen(QColor(244, 248, 255));
            p.drawText(QRectF(textX, rowY + rowH * 0.16, titleW, rowH * 0.34),
                       Qt::AlignLeft | Qt::AlignVCenter, meta.name);

            QFont subF = makeUiFont(8, true, false);
            while (subF.pixelSize() > 7 && QFontMetrics(subF).horizontalAdvance(meta.subtitle) > titleW) {
                subF.setPixelSize(subF.pixelSize() - 1);
            }
            p.setFont(subF);
            p.setPen(QColor(46, 212, 248));
            p.drawText(QRectF(textX, rowY + rowH * 0.50, titleW, rowH * 0.30),
                       Qt::AlignLeft | Qt::AlignVCenter, meta.subtitle);

            auto& btn = m_btnUpgrades[cardIdx];
            const qreal midX = textX + titleW + 4.0;
            const qreal midW = std::max<qreal>(40.0, btn.x() - midX - 8.0);
            const int lvl = profile.getUpgradeLevel(displayVeh, meta.type);
            const QString lvlStr = QString("LEVEL %1 / %2").arg(lvl).arg(Core::ProfileManager::MAX_UPGRADE_LEVEL);

            p.setFont(makeUiFont(9, true, false));
            p.setPen(QColor(255, 198, 36));
            p.drawText(QRectF(midX, rowY + rowH * 0.16, midW, rowH * 0.32),
                       Qt::AlignLeft | Qt::AlignVCenter, lvlStr);

            const int segs = 10;
            const int filledSegs = std::clamp(
                static_cast<int>(std::round(static_cast<float>(lvl) * segs / static_cast<float>(Core::ProfileManager::MAX_UPGRADE_LEVEL))),
                (lvl > 0 ? 1 : 0), segs);
            const qreal segGap = 2.0;
            const qreal segW = std::max<qreal>(3.0, (midW - (segs - 1) * segGap) / segs);
            const qreal segH = 9.0;
            const qreal segY = rowY + rowH * 0.58;
            for (int s = 0; s < segs; ++s) {
                QRectF sr(midX + s * (segW + segGap), segY, segW, segH);
                if (s < filledSegs) {
                    QLinearGradient sg(sr.topLeft(), sr.bottomLeft());
                    sg.setColorAt(0.0, QColor(92, 242, 118));
                    sg.setColorAt(1.0, QColor(28, 180, 64));
                    p.setBrush(sg);
                    p.setPen(Qt::NoPen);
                } else {
                    p.setBrush(QColor(30, 42, 58));
                    p.setPen(QPen(QColor(52, 68, 88), 0.7));
                }
                p.drawRoundedRect(sr, 2.2, 2.2);
            }

            const bool maxed = (lvl >= Core::ProfileManager::MAX_UPGRADE_LEVEL);
            bool canAfford = false;
            if (!isUnlocked) {
                btn.setText("VEHICLE LOCKED");
                btn.setBaseColor(0xFF37474F);
                btn.setEnabled(false);
            } else if (maxed) {
                btn.setText("MAX LEVEL");
                btn.setBaseColor(0xFF37474F);
                btn.setEnabled(false);
            } else {
                int cost = profile.getUpgradeCost(displayVeh, meta.type);
                btn.setText("BUY $" + UIComponents::formatNumber(cost));
                canAfford = profile.canAffordUpgrade(displayVeh, meta.type);
                btn.setBaseColor(canAfford ? Theme::GOLD : 0xFF455A64);
                btn.setEnabled(canAfford);
            }
            drawUpgradeActionButton(p, btn, !isUnlocked, maxed, canAfford, false);
        }
    }
}

void GarageScreen::render(Graphics::Framebuffer& fb, Core::ProfileManager& profile) {
    if (m_width <= 760) {
        renderMobile(fb, profile);
        return;
    }

    const bool hiRes = (m_width >= 1200 && m_height >= 700);
    const Physics::VehicleType displayVeh = (m_multiplayerFlow && m_activeRacer == 1) ? m_p2Vehicle : m_viewedVehicle;
    const Physics::DriverType displayDriver = (m_multiplayerFlow && m_activeRacer == 1) ? m_p2Driver : profile.selectedDriver();

    // 1. Industrial Garage Backdrop
    drawWorkshopBackdrop(fb);

    // 2. Top Header Bar
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        drawMenuPillButton(p, m_btnBack, hiRes);
        drawDriveHeaderButton(p, m_btnDrive, hiRes);
        drawCoinPillWithPlus(p, m_coinX, m_coinY, m_coinW, m_coinH, profile.coins(), m_animTime, hiRes);

        // Center Title: "HILL CLIMB RACING" + "GARAGE & TUNING"
        const qreal cx = m_headerX + m_headerW * 0.5;
        QFont titleFont = makeUiFont(hiRes ? 25 : 19, true, true);
        p.setFont(titleFont);
        QFontMetrics tfm(titleFont);
        const QString part1 = "HILL CLIMB ";
        const QString part2 = "RACING";
        const qreal w1 = tfm.horizontalAdvance(part1);
        const qreal w2 = tfm.horizontalAdvance(part2);
        const qreal totalW = w1 + w2;
        const qreal tx = cx - totalW * 0.5;
        const qreal ty = m_headerY + (hiRes ? 2.0 : 1.0);
        const qreal th = hiRes ? 30.0 : 22.0;

        const qreal flagW = hiRes ? 22.0 : 16.0;
        const qreal flagH = hiRes ? 15.0 : 11.0;
        drawCheckeredFlagVector(p, tx - flagW - (hiRes ? 12.0 : 8.0), ty + (hiRes ? 7.0 : 5.0), flagW, flagH, true);
        drawCheckeredFlagVector(p, tx + totalW + (hiRes ? 12.0 : 8.0), ty + (hiRes ? 7.0 : 5.0), flagW, flagH, false);

        p.setPen(QColor(4, 8, 16, 220));
        p.drawText(QRectF(tx + 2.0, ty + 2.0, w1 + 8.0, th), Qt::AlignLeft | Qt::AlignVCenter, part1);
        p.drawText(QRectF(tx + w1 + 2.0, ty + 2.0, w2 + 8.0, th), Qt::AlignLeft | Qt::AlignVCenter, part2);
        p.setPen(QColor(246, 250, 255));
        p.drawText(QRectF(tx, ty, w1 + 8.0, th), Qt::AlignLeft | Qt::AlignVCenter, part1);
        p.setPen(QColor(255, 184, 24));
        p.drawText(QRectF(tx + w1, ty, w2 + 8.0, th), Qt::AlignLeft | Qt::AlignVCenter, part2);

        // Subtitle: "GARAGE & TUNING" with orange flanking lines
        QFont subFont = makeUiFont(hiRes ? 13 : 10, true, true);
        p.setFont(subFont);
        QFontMetrics sfm(subFont);
        const QString subStr = "GARAGE & TUNING";
        const qreal sw = sfm.horizontalAdvance(subStr);
        const qreal subY = ty + (hiRes ? 31.0 : 23.0);
        p.setPen(QColor(255, 184, 34));
        p.drawText(QRectF(cx - sw * 0.5 - 6.0, subY, sw + 12.0, 16.0), Qt::AlignCenter, subStr);

        const qreal ruleLen = hiRes ? 78.0 : 48.0;
        p.setPen(QPen(QColor(242, 148, 22, 185), 1.6));
        p.drawLine(QPointF(cx - sw * 0.5 - 10.0 - ruleLen, subY + 8.0), QPointF(cx - sw * 0.5 - 10.0, subY + 8.0));
        p.drawLine(QPointF(cx + sw * 0.5 + 10.0, subY + 8.0), QPointF(cx + sw * 0.5 + 10.0 + ruleLen, subY + 8.0));

        // 3. Left Vertical Sidebar Navigation Buttons
        drawSidebarNavButton(p, m_btnNavVehicle, 0, (m_navSection == 0), hiRes);
        drawSidebarNavButton(p, m_btnNavTuning, 1, (m_navSection == 1), hiRes);
        drawSidebarNavButton(p, m_btnNavUpgrades, 2, (m_navSection == 2), hiRes);
    }

    if (m_multiplayerFlow) {
        m_btnToggleRacer.setText(m_activeRacer == 0 ? "RACER 1" : "RACER 2");
        m_btnToggleRacer.render(fb, 2);
    }

    // 4. Center Vehicle Showcase Panel
    drawVehicleShowcase(fb, profile, displayVeh, displayDriver);

    // 5. Driver Selector Bar (below Showcase) + Right Upgrade Panel
    const auto& vehCfg = Physics::VehicleRegistry::getConfig(displayVeh);
    const bool isUnlocked = m_multiplayerFlow || profile.isVehicleUnlocked(displayVeh);
    const bool isSelected = (profile.selectedVehicle() == displayVeh);

    // Ensure unlocked viewed vehicle becomes active when browsing in singleplayer
    if (!m_multiplayerFlow && isUnlocked && !isSelected) {
        profile.setSelectedVehicle(displayVeh);
    }

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        // Driver Carousel below Showcase
        drawArrowSquareButton(p, m_btnPrevDriver, true, hiRes);
        drawArrowSquareButton(p, m_btnNextDriver, false, hiRes);

        const qreal dPillX = m_btnPrevDriver.x() + m_btnPrevDriver.width() + 6.0;
        const qreal dPillW = m_btnNextDriver.x() - 6.0 - dPillX;
        const QRectF drvR(dPillX, m_btnPrevDriver.y(), dPillW, m_btnPrevDriver.height());
        QLinearGradient dbg(drvR.topLeft(), drvR.bottomLeft());
        dbg.setColorAt(0.0, QColor(28, 38, 54, 240));
        dbg.setColorAt(1.0, QColor(14, 20, 30, 248));
        p.setBrush(dbg);
        p.setPen(QPen(QColor(82, 106, 134, 200), 1.3));
        p.drawRoundedRect(drvR, hiRes ? 8.0 : 6.0, hiRes ? 8.0 : 6.0);

        const auto& driverCfg = Physics::VehicleRegistry::getDriver(displayDriver);
        const QImage& portrait = Graphics::VehicleSprites::getDriverPortrait(displayDriver);
        const qreal portSz = hiRes ? 24.0 : 18.0;
        const QString drvPre = "DRIVER: ";
        const QString drvName = QString::fromStdString(driverCfg.name).toUpper();
        QFont df = makeUiFont(hiRes ? 13 : 10, true, false);
        QFontMetrics dfm(df);
        const qreal totalDrvW = portSz + 8.0 + dfm.horizontalAdvance(drvPre + drvName);
        qreal dx = drvR.center().x() - totalDrvW * 0.5;

        if (!portrait.isNull()) {
            p.drawImage(QRectF(dx, drvR.center().y() - portSz * 0.5, portSz, portSz), portrait);
        }
        dx += portSz + 8.0;
        p.setFont(df);
        qreal preW = dfm.horizontalAdvance(drvPre);
        p.setPen(QColor(216, 228, 240));
        p.drawText(QRectF(dx, drvR.top(), preW + 4.0, drvR.height()), Qt::AlignLeft | Qt::AlignVCenter, drvPre);
        p.setPen(toQColor(driverCfg.themeColor));
        p.drawText(QRectF(dx + preW, drvR.top(), drvR.right() - (dx + preW) - 6.0, drvR.height()),
                   Qt::AlignLeft | Qt::AlignVCenter, drvName);

        // 6. Right Panel Category Tabs
        drawCategoryTab(p, m_btnTabPowertrain, (m_activeTab == 0), hiRes);
        drawCategoryTab(p, m_btnTabChassis, (m_activeTab == 1), hiRes);

        // 7. Right Upgrade Container Frame
        const QRectF panelR(m_rightX, m_rightPanelY, m_rightW, m_rightPanelH);
        const qreal pRad = hiRes ? 12.0 : 10.0;
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(3, 7, 14, 155));
        p.drawRoundedRect(panelR.translated(0.0, 3.0), pRad, pRad);

        QLinearGradient pBg(panelR.topLeft(), panelR.bottomLeft());
        pBg.setColorAt(0.0, QColor(20, 29, 42, 242));
        pBg.setColorAt(1.0, QColor(11, 17, 26, 248));
        p.setBrush(pBg);
        p.setPen(QPen(QColor(74, 98, 126, 205), 1.4));
        p.drawRoundedRect(panelR, pRad, pRad);

        // 8. 4 Horizontal Upgrade Rows inside Right Panel
        const int panelPad = hiRes ? 14 : 10;
        const int rowGap = hiRes ? 12 : 8;
        const int rowH = (m_rightPanelH - 2 * panelPad - 3 * rowGap) / 4;
        const int startIdx = (m_activeTab == 0) ? 0 : 4;

        for (int i = 0; i < 4; ++i) {
            const int cardIdx = startIdx + i;
            const auto& meta = s_cards[cardIdx];
            const int rowX = m_rightX + panelPad;
            const int rowY = m_rightPanelY + panelPad + i * (rowH + rowGap);
            const int rowW = m_rightW - 2 * panelPad;
            const QRectF rowR(rowX, rowY, rowW, rowH);

            bool isFlashing = (m_flashTimer > 0.0f && m_flashCardIdx == cardIdx);
            QLinearGradient rBg(rowR.topLeft(), rowR.bottomLeft());
            rBg.setColorAt(0.0, QColor(26, 37, 52, 236));
            rBg.setColorAt(1.0, QColor(15, 22, 33, 244));
            p.setBrush(rBg);
            p.setPen(QPen(isFlashing ? QColor(255, 255, 255) : QColor(58, 78, 102, 195), isFlashing ? 2.0 : 1.2));
            p.drawRoundedRect(rowR, hiRes ? 10.0 : 8.0, hiRes ? 10.0 : 8.0);

            // Left Icon
            const qreal iconSz = hiRes ? 44.0 : 32.0;
            const qreal iconCx = rowX + (hiRes ? 32.0 : 24.0);
            const qreal iconCy = rowR.center().y();
            drawVectorUpgradeIcon(p, iconCx, iconCy, iconSz, meta.type);

            // Title & Cyan Subtitle
            const qreal textX = rowX + (hiRes ? 64.0 : 48.0);
            const qreal titleW = hiRes ? 118.0 : 90.0;
            QFont nameF = makeUiFont(hiRes ? 14 : 11, true, false);
            while (nameF.pixelSize() > 8 && QFontMetrics(nameF).horizontalAdvance(meta.name) > titleW) {
                nameF.setPixelSize(nameF.pixelSize() - 1);
            }
            p.setFont(nameF);
            p.setPen(QColor(244, 248, 255));
            p.drawText(QRectF(textX, rowY + rowH * 0.20, titleW, rowH * 0.32),
                       Qt::AlignLeft | Qt::AlignVCenter, meta.name);

            QFont subF = makeUiFont(hiRes ? 10 : 8, true, false);
            while (subF.pixelSize() > 7 && QFontMetrics(subF).horizontalAdvance(meta.subtitle) > titleW) {
                subF.setPixelSize(subF.pixelSize() - 1);
            }
            p.setFont(subF);
            p.setPen(QColor(46, 212, 248));
            p.drawText(QRectF(textX, rowY + rowH * 0.52, titleW, rowH * 0.28),
                       Qt::AlignLeft | Qt::AlignVCenter, meta.subtitle);

            // Middle: "LEVEL X / 15" + 10-segment LED Progress Bar
            auto& btn = m_btnUpgrades[cardIdx];
            const qreal midX = textX + titleW + (hiRes ? 6.0 : 4.0);
            const qreal midW = std::max<qreal>(40.0, btn.x() - midX - (hiRes ? 12.0 : 8.0));
            const int lvl = profile.getUpgradeLevel(displayVeh, meta.type);
            const QString lvlStr = QString("LEVEL %1 / %2").arg(lvl).arg(Core::ProfileManager::MAX_UPGRADE_LEVEL);

            p.setFont(makeUiFont(hiRes ? 12 : 9, true, false));
            p.setPen(QColor(255, 198, 36));
            p.drawText(QRectF(midX, rowY + rowH * 0.20, midW, rowH * 0.30),
                       Qt::AlignLeft | Qt::AlignVCenter, lvlStr);

            // 10-pip illuminated progress bar scaled from 1..15
            const int segs = 10;
            const int filledSegs = std::clamp(
                static_cast<int>(std::round(static_cast<float>(lvl) * segs / static_cast<float>(Core::ProfileManager::MAX_UPGRADE_LEVEL))),
                (lvl > 0 ? 1 : 0), segs);
            const qreal segGap = hiRes ? 3.0 : 2.0;
            const qreal segW = std::max<qreal>(3.0, (midW - (segs - 1) * segGap) / segs);
            const qreal segH = hiRes ? 12.0 : 9.0;
            const qreal segY = rowY + rowH * 0.56;
            for (int s = 0; s < segs; ++s) {
                QRectF sr(midX + s * (segW + segGap), segY, segW, segH);
                if (s < filledSegs) {
                    QLinearGradient sg(sr.topLeft(), sr.bottomLeft());
                    sg.setColorAt(0.0, QColor(92, 242, 118));
                    sg.setColorAt(1.0, QColor(28, 180, 64));
                    p.setBrush(sg);
                    p.setPen(Qt::NoPen);
                } else {
                    p.setBrush(QColor(30, 42, 58));
                    p.setPen(QPen(QColor(52, 68, 88), 0.7));
                }
                p.drawRoundedRect(sr, 2.2, 2.2);
            }

            // Right Action Button
            const bool maxed = (lvl >= Core::ProfileManager::MAX_UPGRADE_LEVEL);
            bool canAfford = false;
            if (!isUnlocked) {
                btn.setText("VEHICLE LOCKED");
                btn.setBaseColor(0xFF37474F);
                btn.setEnabled(false);
            } else if (maxed) {
                btn.setText("MAX LEVEL");
                btn.setBaseColor(0xFF37474F);
                btn.setEnabled(false);
            } else {
                int cost = profile.getUpgradeCost(displayVeh, meta.type);
                btn.setText("BUY $" + UIComponents::formatNumber(cost));
                canAfford = profile.canAffordUpgrade(displayVeh, meta.type);
                btn.setBaseColor(canAfford ? Theme::GOLD : 0xFF455A64);
                btn.setEnabled(canAfford);
            }

            drawUpgradeActionButton(p, btn, !isUnlocked, maxed, canAfford, hiRes);
        }

        // 9. Bottom Unlock CTA or Active Vehicle Badge below Right Panel
        if (!isUnlocked) {
            int cost = vehCfg.unlockCost;
            bool canAfford = (profile.coins() >= cost);
            m_btnUnlockVeh.setText("UNLOCK $" + UIComponents::formatNumber(cost));
            m_btnUnlockVeh.setBaseColor(canAfford ? Theme::GOLD : 0xFF455A64);
            m_btnUnlockVeh.setEnabled(canAfford);
            drawUnlockCtaButton(p, m_btnUnlockVeh, cost, canAfford, hiRes);
        } else {
            const QRectF actR(m_btnUnlockVeh.x(), m_btnUnlockVeh.y(), m_btnUnlockVeh.width(), m_btnUnlockVeh.height());
            const qreal rad = hiRes ? 10.0 : 8.0;
            QLinearGradient ag(actR.topLeft(), actR.bottomLeft());
            ag.setColorAt(0.0, QColor(24, 68, 42, 238));
            ag.setColorAt(1.0, QColor(14, 40, 24, 246));
            p.setBrush(ag);
            p.setPen(QPen(QColor(46, 224, 114, 225), 1.5));
            p.drawRoundedRect(actR, rad, rad);

            // Glowing green active LED
            const qreal ledX = actR.left() + (hiRes ? 24.0 : 18.0);
            const qreal ledY = actR.center().y();
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(46, 224, 114, 90));
            p.drawEllipse(QPointF(ledX, ledY), 7.0, 7.0);
            p.setBrush(QColor(68, 248, 132));
            p.drawEllipse(QPointF(ledX, ledY), 4.0, 4.0);

            p.setFont(makeUiFont(hiRes ? 13 : 10, true, false));
            p.setPen(QColor(136, 255, 172));
            p.drawText(QRectF(ledX + 12.0, actR.top(), actR.width() - (ledX - actR.left()) - 20.0, actR.height()),
                       Qt::AlignCenter, "ACTIVE VEHICLE");
        }
    }

    // 10. Purchase / Unlock celebratory sparkle glints
    if (m_flashTimer > 0.0f) {
        float t = 1.0f - (m_flashTimer / 0.45f);
        int sparkleCenterX = m_showX + m_showW / 2;
        int sparkleCenterY = m_showY + m_showH / 2 - 20;
        if (m_flashCardIdx >= 0 && m_flashCardIdx < 8) {
            const int panelPad = hiRes ? 14 : 10;
            const int rowGap = hiRes ? 12 : 8;
            const int rowH = (m_rightPanelH - 2 * panelPad - 3 * rowGap) / 4;
            int rowIdx = m_flashCardIdx % 4;
            sparkleCenterX = m_rightX + m_rightW / 2;
            sparkleCenterY = m_rightPanelY + panelPad + rowIdx * (rowH + rowGap) + rowH / 2;
        }
        for (int s = 0; s < 8; ++s) {
            float ang = s * (6.28318f / 8.0f) + m_animTime * 4.0f;
            float dist = 12.0f + 45.0f * t;
            int px = sparkleCenterX + static_cast<int>(std::cos(ang) * dist);
            int py = sparkleCenterY + static_cast<int>(std::sin(ang) * dist);
            int sz = static_cast<int>((1.0f - t) * 3.0f) + 1;
            uint32_t pCol = (s % 2 == 0) ? Theme::GOLD : Theme::CYAN_UPGRADE;
            fb.fillCircle(px, py, sz, pCol);
            fb.setPixelFast(px, py, 0xFFFFFFFF);
        }
    }
}

} // namespace UI
