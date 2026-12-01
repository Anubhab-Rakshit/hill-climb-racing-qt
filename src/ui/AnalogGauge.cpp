#define _USE_MATH_DEFINES
#include "AnalogGauge.h"
#include "RasterFont.h"
#include "UITheme.h"

#include <QColor>
#include <QConicalGradient>
#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRadialGradient>
#include <algorithm>
#include <cmath>
#include <string>

namespace UI {

AnalogGauge::AnalogGauge(int xc, int yc, int radius,
                         float minVal, float maxVal,
                         const std::string& label, const std::string& unit,
                         float redlineFrac)
    : m_xc(xc)
    , m_yc(yc)
    , m_radius(radius)
    , m_minVal(minVal)
    , m_maxVal(maxVal)
    , m_currentVal(minVal)
    , m_targetVal(minVal)
    , m_label(label)
    , m_unit(unit)
    , m_redlineFrac(redlineFrac)
    , m_animTime(0.0f)
{
}

void AnalogGauge::setValue(float targetVal) {
    m_targetVal = std::clamp(targetVal, m_minVal, m_maxVal);
}

void AnalogGauge::update(float dt) {
    m_animTime += dt;
    float speed = 14.0f;
    m_currentVal += (m_targetVal - m_currentVal) * (1.0f - std::exp(-speed * dt));
}

void AnalogGauge::bakeDialFace() {
    const int r = m_radius;
    const int pad = 8;
    const int size = (r + pad) * 2;
    m_faceCache.resize(size, size);
    m_faceCache.clearTransparent();

    const qreal c = r + static_cast<qreal>(pad);

    {
        QPainter p(&m_faceCache.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        // 1. Deep ambient drop shadow
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(2, 4, 8, 165));
        p.drawEllipse(QPointF(c + 1.0, c + 2.5), r + 5.5, r + 5.5);

        // 2. Sculpted outer gunmetal housing ring
        QLinearGradient outerBezel(c - r, c - r, c + r, c + r);
        outerBezel.setColorAt(0.0, QColor(92, 100, 110));
        outerBezel.setColorAt(0.45, QColor(42, 48, 56));
        outerBezel.setColorAt(1.0, QColor(18, 22, 28));
        p.setBrush(outerBezel);
        p.setPen(QPen(QColor(10, 12, 16), 1.4));
        p.drawEllipse(QPointF(c, c), r + 4.5, r + 4.5);

        // 3. Brushed silver-chrome inner bezel rim
        QLinearGradient chromeRim(c - r, c - r, c + r, c + r);
        chromeRim.setColorAt(0.0, QColor(235, 240, 246));
        chromeRim.setColorAt(0.35, QColor(156, 166, 178));
        chromeRim.setColorAt(0.7, QColor(74, 82, 92));
        chromeRim.setColorAt(1.0, QColor(178, 188, 198));
        p.setBrush(chromeRim);
        p.setPen(QPen(QColor(24, 28, 34), 1.0));
        p.drawEllipse(QPointF(c, c), r + 1.5, r + 1.5);

        // 4. Deep matte obsidian-black recessed dial face
        QRadialGradient faceGrad(c, c - r * 0.18, r * 1.1);
        faceGrad.setColorAt(0.0, QColor(34, 38, 44, 252));
        faceGrad.setColorAt(0.68, QColor(16, 19, 23, 255));
        faceGrad.setColorAt(1.0, QColor(8, 10, 13, 255));
        p.setBrush(faceGrad);
        p.setPen(QPen(QColor(10, 12, 16), 1.5));
        p.drawEllipse(QPointF(c, c), r - 1.5, r - 1.5);

        // 5. Automotive 240-degree sweep (150 deg bottom-left -> 390 deg bottom-right)
        constexpr float startDeg = 150.0f;
        constexpr float sweepDeg = 240.0f;
        const bool isRpm = (m_label == "RPM");

        // Redline outer arc segment on right
        const qreal arcR = r - 4.8;
        const QRectF arcRect(c - arcR, c - arcR, arcR * 2.0, arcR * 2.0);
        // Qt angles are CCW from 3 o'clock: 0 deg = 3 o'clock, 90 = 12 o'clock, 210 = 8 o'clock
        // Screen angle thetaDeg (CW from 3 o'clock) maps to Qt angle = -thetaDeg
        const qreal redStartQt = -(startDeg + sweepDeg * m_redlineFrac);
        const qreal redSpanQt = -(sweepDeg * (1.0f - m_redlineFrac));
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(245, 28, 38, 240), 2.8, Qt::SolidLine, Qt::FlatCap));
        p.drawArc(arcRect, static_cast<int>(redStartQt * 16.0), static_cast<int>(redSpanQt * 16.0));

        // 6. Crisp major & minor radial ticks + numeric scale labels
        const int majorCount = isRpm ? 9 : 10; // RPM: 0..8, SPEED: 0..180 (step 20)
        const int subDivs = isRpm ? 4 : 2;
        const int totalTicks = (majorCount - 1) * subDivs + 1;

        QFont numFont("DejaVu Sans");
        numFont.setStyleHint(QFont::SansSerif);
        numFont.setPixelSize(std::max(7, static_cast<int>(r * 0.165)));
        numFont.setBold(true);
        numFont.setItalic(true);
        p.setFont(numFont);

        for (int i = 0; i < totalTicks; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(totalTicks - 1);
            const float rad = (startDeg + t * sweepDeg) * (static_cast<float>(M_PI) / 180.0f);
            const bool major = (i % subDivs == 0);
            const bool isRed = (t >= m_redlineFrac - 0.005f);

            const qreal rOut = r - 4.5;
            const qreal rIn = rOut - (major ? 5.5 : 3.0);
            const QColor tickCol = isRed ? QColor(255, 42, 48)
                                         : (major ? QColor(238, 244, 250, 240) : QColor(175, 186, 198, 175));
            p.setPen(QPen(tickCol, major ? 1.5 : 0.9, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(c + std::cos(rad) * rIn, c + std::sin(rad) * rIn),
                       QPointF(c + std::cos(rad) * rOut, c + std::sin(rad) * rOut));

            if (major) {
                const int majorIdx = i / subDivs;
                QString numStr;
                if (isRpm) {
                    numStr = QString::number(majorIdx);
                } else {
                    int val = static_cast<int>(std::round(m_minVal + t * (m_maxVal - m_minVal)));
                    numStr = QString::number(val);
                }
                const qreal labelR = r - 15.2;
                const qreal lx = c + std::cos(rad) * labelR;
                const qreal ly = c + std::sin(rad) * labelR;
                p.setPen(isRed ? QColor(255, 92, 92) : QColor(232, 238, 246));
                p.drawText(QRectF(lx - 11.0, ly - 6.0, 22.0, 12.0), Qt::AlignCenter, numStr);
            }
        }

        // 7. Subtle upper curved glass reflection crescent
        QLinearGradient glare(c, c - r + 2.0, c, c - 2.0);
        glare.setColorAt(0.0, QColor(255, 255, 255, 38));
        glare.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(glare);
        p.drawEllipse(QPointF(c, c - r * 0.36), r * 0.62, r * 0.30);

        // 8. Center-upper gauge title ("SPEED" / "RPM") and unit ("KM/H" / "x1000")
        QFont titleFont("DejaVu Sans");
        titleFont.setStyleHint(QFont::SansSerif);
        titleFont.setPixelSize(std::max(8, static_cast<int>(r * 0.19)));
        titleFont.setBold(true);
        titleFont.setItalic(true);
        p.setFont(titleFont);
        p.setPen(QColor(238, 244, 250));
        p.drawText(QRectF(c - r * 0.55, c - r * 0.42, r * 1.1, 13.0), Qt::AlignCenter, QString::fromStdString(m_label));

        QFont unitFont("DejaVu Sans");
        unitFont.setStyleHint(QFont::SansSerif);
        unitFont.setPixelSize(std::max(7, static_cast<int>(r * 0.135)));
        unitFont.setBold(false);
        unitFont.setItalic(true);
        p.setFont(unitFont);
        p.setPen(QColor(158, 170, 184));
        p.drawText(QRectF(c - r * 0.5, c - r * 0.23, r * 1.0, 11.0), Qt::AlignCenter, QString::fromStdString(m_unit));
    }

    m_faceCached = true;
}

void AnalogGauge::render(Graphics::Framebuffer& fb) {
    if (!m_faceCached) {
        bakeDialFace();
    }

    const int r = m_radius;
    const int pad = 8;
    const int dstX = m_xc - (r + pad);
    const int dstY = m_yc - (r + pad);

    float range = m_maxVal - m_minVal;
    float valFrac = (range > 0.0001f) ? ((m_currentVal - m_minVal) / range) : 0.0f;
    valFrac = std::clamp(valFrac, 0.0f, 1.0f);

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        // Blit cached antialiased dial face
        p.drawImage(dstX, dstY, m_faceCache.getImage());

        // Redline shift lamp glow
        if (valFrac >= m_redlineFrac) {
            bool flash = (std::fmod(m_animTime * 12.0f, 2.0f) < 1.0f);
            p.setPen(Qt::NoPen);
            p.setBrush(flash ? QColor(255, 28, 48, 245) : QColor(145, 16, 32, 200));
            p.drawEllipse(QPointF(m_xc, m_yc - r * 0.48), 3.0, 3.0);
        }

        // Tapered crimson-red racing needle (240-deg sweep matching dial ticks)
        constexpr float startDeg = 150.0f;
        constexpr float sweepDeg = 240.0f;
        const float angleRad = (startDeg + valFrac * sweepDeg) * (static_cast<float>(M_PI) / 180.0f);
        const qreal cosA = std::cos(angleRad);
        const qreal sinA = std::sin(angleRad);
        const qreal nx = -sinA;
        const qreal ny = cosA;
        const qreal len = r - 10.5;
        const qreal tail = 6.5;

        auto drawNeedlePoly = [&](qreal ox, qreal oy, const QColor& col) {
            QPolygonF poly;
            poly << QPointF(m_xc + ox + cosA * len, m_yc + oy + sinA * len)
                 << QPointF(m_xc + ox - cosA * tail + nx * 2.2, m_yc + oy - sinA * tail + ny * 2.2)
                 << QPointF(m_xc + ox - cosA * tail - nx * 2.2, m_yc + oy - sinA * tail - ny * 2.2);
            p.setPen(Qt::NoPen);
            p.setBrush(col);
            p.drawPolygon(poly);
        };

        drawNeedlePoly(1.5, 2.0, QColor(4, 6, 10, 145));
        drawNeedlePoly(0.0, 0.0, QColor(255, 36, 28, 250));

        // Dark brushed metallic center hub cap
        QRadialGradient hubGrad(m_xc - 1.5, m_yc - 1.5, 7.0);
        hubGrad.setColorAt(0.0, QColor(115, 126, 138));
        hubGrad.setColorAt(0.55, QColor(48, 54, 62));
        hubGrad.setColorAt(1.0, QColor(16, 20, 26));
        p.setBrush(hubGrad);
        p.setPen(QPen(QColor(8, 10, 14), 1.2));
        p.drawEllipse(QPointF(m_xc, m_yc), 6.2, 6.2);

        // Trapezoidal digital readout window at bottom of dial
        const qreal topW = 34.0;
        const qreal botW = 46.0;
        const qreal boxH = 16.0;
        const qreal boxTop = m_yc + r * 0.36;
        QPainterPath lcdTrap;
        lcdTrap.moveTo(m_xc - topW * 0.5, boxTop);
        lcdTrap.lineTo(m_xc + topW * 0.5, boxTop);
        lcdTrap.lineTo(m_xc + botW * 0.5, boxTop + boxH);
        lcdTrap.lineTo(m_xc - botW * 0.5, boxTop + boxH);
        lcdTrap.closeSubpath();

        p.setBrush(QColor(10, 13, 18, 245));
        p.setPen(QPen(QColor(106, 118, 132, 220), 1.1));
        p.drawPath(lcdTrap);

        // Crisp bold italic white digital odometer value
        QFont lcdFont("DejaVu Sans");
        lcdFont.setStyleHint(QFont::SansSerif);
        lcdFont.setPixelSize(11);
        lcdFont.setBold(true);
        lcdFont.setItalic(true);
        p.setFont(lcdFont);
        const QString valQ = QString::number(static_cast<int>(std::round(m_currentVal)));
        p.setPen(QColor(244, 248, 252));
        p.drawText(QRectF(m_xc - botW * 0.5, boxTop, botW, boxH), Qt::AlignCenter, valQ);
    }
}

} // namespace UI
