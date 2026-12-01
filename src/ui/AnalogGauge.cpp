#define _USE_MATH_DEFINES
#include "AnalogGauge.h"
#include "RasterFont.h"
#include "UITheme.h"

#include <QColor>
#include <QConicalGradient>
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
    const int size = (r + 6) * 2;
    m_faceCache.resize(size, size);
    m_faceCache.clearTransparent();

    const qreal c = r + 6.0;

    {
        QPainter p(&m_faceCache.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        // 1. Soft ambient drop shadow
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(4, 7, 14, 130));
        p.drawEllipse(QPointF(c + 1.5, c + 2.5), r + 3.0, r + 3.0);

        // 2. Metallic brushed chrome bezel
        QLinearGradient bezelGrad(c - r, c - r, c + r, c + r);
        bezelGrad.setColorAt(0.0, QColor(228, 236, 244));
        bezelGrad.setColorAt(0.45, QColor(120, 138, 154));
        bezelGrad.setColorAt(1.0, QColor(42, 54, 68));
        p.setBrush(bezelGrad);
        p.setPen(QPen(QColor(12, 18, 26), 1.4));
        p.drawEllipse(QPointF(c, c), r + 2.0, r + 2.0);

        // 3. Deep radial carbon dial face
        QRadialGradient faceGrad(c, c - r * 0.22, r * 1.15);
        faceGrad.setColorAt(0.0, QColor(28, 40, 56, 245));
        faceGrad.setColorAt(0.7, QColor(13, 19, 30, 248));
        faceGrad.setColorAt(1.0, QColor(8, 12, 20, 252));
        p.setBrush(faceGrad);
        p.setPen(QPen(QColor(45, 62, 82), 1.0));
        p.drawEllipse(QPointF(c, c), r - 2.0, r - 2.0);

        // 4. Smooth colored perimeter sweep arc (270 deg from 135 deg to 405 deg)
        const qreal arcR = r - 5.5;
        const QRectF arcRect(c - arcR, c - arcR, arcR * 2.0, arcR * 2.0);
        const bool isRpm = (m_label == "RPM");

        // Normal zone arc
        QPen normalPen(isRpm ? QColor(0, 230, 118, 210) : QColor(0, 229, 255, 210), 2.8, Qt::SolidLine, Qt::RoundCap);
        p.setPen(normalPen);
        p.setBrush(Qt::NoBrush);
        p.drawArc(arcRect, static_cast<int>((225.0) * 16), static_cast<int>((-270.0 * m_redlineFrac * 0.72) * 16));

        // Warning gold arc
        QPen warnPen(QColor(255, 179, 0, 220), 2.8, Qt::SolidLine, Qt::RoundCap);
        p.setPen(warnPen);
        p.drawArc(arcRect,
                  static_cast<int>((225.0 - 270.0 * m_redlineFrac * 0.72) * 16),
                  static_cast<int>((-270.0 * m_redlineFrac * 0.28) * 16));

        // Redline arc
        QPen redPen(QColor(255, 23, 68, 240), 3.0, Qt::SolidLine, Qt::RoundCap);
        p.setPen(redPen);
        p.drawArc(arcRect,
                  static_cast<int>((225.0 - 270.0 * m_redlineFrac) * 16),
                  static_cast<int>((-270.0 * (1.0 - m_redlineFrac)) * 16));

        // 5. Crisp radial tick marks
        const int numTicks = 17;
        for (int i = 0; i < numTicks; ++i) {
            float t = static_cast<float>(i) / (numTicks - 1);
            float rad = (135.0f + t * 270.0f) * (static_cast<float>(M_PI) / 180.0f);
            bool major = (i % 2 == 0);
            bool isRed = (t >= m_redlineFrac);
            qreal rOut = r - 7.5;
            qreal rIn = rOut - (major ? 6.5 : 3.5);
            p.setPen(QPen(isRed ? QColor(255, 61, 88) : QColor(232, 240, 248, major ? 235 : 140), major ? 1.7 : 1.0, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(c + std::cos(rad) * rIn, c + std::sin(rad) * rIn),
                       QPointF(c + std::cos(rad) * rOut, c + std::sin(rad) * rOut));
        }

        // 6. Upper glass glare crescent
        QLinearGradient glare(c, c - r + 3.0, c, c);
        glare.setColorAt(0.0, QColor(255, 255, 255, 48));
        glare.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(glare);
        p.drawEllipse(QPointF(c, c - r * 0.34), r * 0.62, r * 0.36);
    }

    Graphics::RasterFont::drawStringCentered(m_faceCache, static_cast<int>(c), static_cast<int>(c - r * 0.48), m_label, Theme::TEXT_WHITE, 1);
    Graphics::RasterFont::drawStringCentered(m_faceCache, static_cast<int>(c), static_cast<int>(c - r * 0.28), m_unit, Theme::TEXT_MUTED, 1);

    m_faceCached = true;
}

void AnalogGauge::render(Graphics::Framebuffer& fb) {
    if (!m_faceCached) {
        bakeDialFace();
    }

    const int r = m_radius;
    const int dstX = m_xc - (r + 6);
    const int dstY = m_yc - (r + 6);

    float range = m_maxVal - m_minVal;
    float valFrac = (range > 0.0001f) ? ((m_currentVal - m_minVal) / range) : 0.0f;
    valFrac = std::clamp(valFrac, 0.0f, 1.0f);

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        // Blit cached antialiased dial face
        p.drawImage(dstX, dstY, m_faceCache.getImage());

        // Redline shift lamp
        if (valFrac >= m_redlineFrac) {
            bool flash = (std::fmod(m_animTime * 12.0f, 2.0f) < 1.0f);
            p.setPen(Qt::NoPen);
            p.setBrush(flash ? QColor(255, 23, 68, 240) : QColor(140, 16, 48, 200));
            p.drawEllipse(QPointF(m_xc, m_yc - r + 11.0), 3.6, 3.6);
        }

        // Smooth tapered racing needle with soft drop shadow
        const float angleRad = (135.0f + valFrac * 270.0f) * (static_cast<float>(M_PI) / 180.0f);
        const qreal cosA = std::cos(angleRad);
        const qreal sinA = std::sin(angleRad);
        const qreal nx = -sinA;
        const qreal ny = cosA;
        const qreal len = r - 9.0;
        const qreal tail = 7.0;

        auto drawNeedlePoly = [&](qreal ox, qreal oy, const QColor& col) {
            QPolygonF poly;
            poly << QPointF(m_xc + ox + cosA * len, m_yc + oy + sinA * len)
                 << QPointF(m_xc + ox - cosA * tail + nx * 2.4, m_yc + oy - sinA * tail + ny * 2.4)
                 << QPointF(m_xc + ox - cosA * tail - nx * 2.4, m_yc + oy - sinA * tail - ny * 2.4);
            p.setPen(Qt::NoPen);
            p.setBrush(col);
            p.drawPolygon(poly);
        };

        drawNeedlePoly(2.0, 2.0, QColor(5, 8, 14, 130));
        drawNeedlePoly(0.0, 0.0, QColor(255, 61, 0, 245));

        // Metallic center hub cap
        QRadialGradient hubGrad(m_xc - 1.5, m_yc - 1.5, 6.5);
        hubGrad.setColorAt(0.0, QColor(240, 245, 250));
        hubGrad.setColorAt(0.55, QColor(120, 138, 152));
        hubGrad.setColorAt(1.0, QColor(32, 42, 52));
        p.setBrush(hubGrad);
        p.setPen(QPen(QColor(15, 22, 30), 1.0));
        p.drawEllipse(QPointF(m_xc, m_yc), 6.0, 6.0);

        // Clean rounded digital readout capsule
        const qreal boxW = 48.0;
        const qreal boxH = 15.0;
        const QRectF lcdRect(m_xc - boxW * 0.5, m_yc + r * 0.34, boxW, boxH);
        p.setBrush(QColor(8, 13, 22, 232));
        p.setPen(QPen(QColor(54, 74, 98, 210), 1.0));
        p.drawRoundedRect(lcdRect, 4.0, 4.0);
    }

    // Crisp digital readout (no overlapping "888" ghost!)
    const int boxY = static_cast<int>(m_yc + r * 0.34);
    const std::string valStr = std::to_string(static_cast<int>(m_currentVal));
    Graphics::RasterFont::drawStringCentered(fb, m_xc + 1, boxY + 4, valStr, 0xBB05080E, 1);
    Graphics::RasterFont::drawStringCentered(fb, m_xc, boxY + 3, valStr, Theme::GOLD, 1);
}

} // namespace UI
