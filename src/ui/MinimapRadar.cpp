#include "MinimapRadar.h"
#include "UITheme.h"
#include "UIComponents.h"
#include "RasterFont.h"

#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRadialGradient>
#include <algorithm>
#include <cmath>

namespace UI {

MinimapRadar::MinimapRadar() = default;

void MinimapRadar::setDimensions(int x, int y, int width, int height) {
    m_x = x;
    m_y = y;
    m_width = width;
    m_height = height;
}

void MinimapRadar::setCourseLength(float finishDistanceMeters) {
    if (finishDistanceMeters > 50.0f) {
        m_courseLength = finishDistanceMeters;
    }
}

void MinimapRadar::render(Graphics::Framebuffer& fb, const std::vector<RadarRacer>& racers) {
    if (m_width <= 0 || m_height <= 0 || racers.empty()) return;

    const QString lenQ = QString("%1m").arg(static_cast<int>(m_courseLength));

    float maxDist = -1.0f;
    size_t leaderIdx = 0;
    for (size_t i = 0; i < racers.size(); ++i) {
        if (!racers[i].isCrashed && racers[i].distance > maxDist) {
            maxDist = racers[i].distance;
            leaderIdx = i;
        }
    }

    std::vector<std::pair<float, size_t>> sortedRacers;
    sortedRacers.reserve(racers.size());
    for (size_t i = 0; i < racers.size(); ++i) {
        sortedRacers.push_back({racers[i].distance, i});
    }
    std::sort(sortedRacers.begin(), sortedRacers.end());

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const QRectF r(m_x, m_y, m_width, m_height);
        const qreal rad = m_height * 0.5;

        // Ambient drop shadow
        p.save();
        p.translate(0.0, 2.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(3, 6, 12, 150));
        p.drawRoundedRect(r, rad, rad);
        p.restore();

        // Sleek dark metallic stadium pill with subtle cyan-blue rim glow
        QLinearGradient bg(r.topLeft(), r.bottomLeft());
        bg.setColorAt(0.0, QColor(24, 38, 56, 245));
        bg.setColorAt(0.5, QColor(12, 20, 32, 248));
        bg.setColorAt(1.0, QColor(7, 12, 20, 252));
        p.setBrush(bg);
        p.setPen(QPen(QColor(0, 178, 255, 215), 1.6));
        p.drawRoundedRect(r, rad, rad);

        // Inner top cyan highlight sheen
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(115, 224, 255, 110), 1.0));
        p.drawLine(QPointF(r.left() + rad, r.top() + 1.5), QPointF(r.right() - rad, r.top() + 1.5));

        // Typography metrics for left "0m" and right "<N>m"
        QFont lblFont("DejaVu Sans");
        lblFont.setStyleHint(QFont::SansSerif);
        lblFont.setPixelSize(11);
        lblFont.setBold(true);
        p.setFont(lblFont);
        QFontMetrics fm(lblFont);

        const qreal leftW = std::max<qreal>(34.0, fm.horizontalAdvance("0m") + 18.0);
        const qreal rightW = std::max<qreal>(58.0, fm.horizontalAdvance(lenQ) + 34.0);
        const qreal trackX0 = m_x + leftW;
        const qreal trackX1 = m_x + m_width - rightW;
        const qreal trackW = std::max<qreal>(40.0, trackX1 - trackX0);
        const qreal midY = m_y + m_height * 0.5 + 1.0;

        // Recessed track groove
        p.setPen(QPen(QColor(56, 74, 96, 180), 0.9));
        p.setBrush(QColor(22, 30, 42, 240));
        p.drawRoundedRect(QRectF(trackX0, midY - 2.5, trackW, 5.0), 2.5, 2.5);

        // Progress highlight bar up to local racer
        qreal localPx = trackX0;
        for (const auto& racer : racers) {
            if (racer.isLocal) {
                float frac = std::clamp(racer.distance / m_courseLength, 0.0f, 1.0f);
                localPx = trackX0 + frac * trackW;
                if (frac > 0.005f) {
                    QLinearGradient progGrad(trackX0, midY, localPx, midY);
                    progGrad.setColorAt(0.0, QColor(255, 148, 0, 245));
                    progGrad.setColorAt(0.75, QColor(255, 210, 48, 255));
                    progGrad.setColorAt(1.0, QColor(255, 236, 130, 255));
                    p.setPen(Qt::NoPen);
                    p.setBrush(progGrad);
                    p.drawRoundedRect(QRectF(trackX0, midY - 2.3, localPx - trackX0, 4.6), 2.3, 2.3);
                }
                break;
            }
        }

        // Subtle vertical distance tick markers along the rail
        const int numTicks = 6;
        p.setPen(QPen(QColor(180, 205, 230, 165), 1.2));
        for (int t = 1; t < numTicks; ++t) {
            qreal tx = trackX0 + (trackW * t) / numTicks;
            p.drawLine(QPointF(tx, midY - 4.0), QPointF(tx, midY + 4.0));
        }

        auto toQCol = [](uint32_t argb) {
            return QColor(static_cast<int>((argb >> 16) & 0xFF),
                          static_cast<int>((argb >> 8) & 0xFF),
                          static_cast<int>(argb & 0xFF),
                          static_cast<int>((argb >> 24) & 0xFF));
        };

        for (const auto& entry : sortedRacers) {
            size_t idx = entry.second;
            const auto& racer = racers[idx];
            float frac = std::clamp(racer.distance / m_courseLength, 0.0f, 1.0f);
            qreal px = trackX0 + frac * trackW;
            QColor col = racer.isCrashed ? QColor(90, 110, 125) : toQCol(racer.color);

            if (racer.isLocal) {
                // Cyan base glow dot under pin
                QRadialGradient glow(px, midY, 6.5);
                glow.setColorAt(0.0, QColor(0, 235, 255, 240));
                glow.setColorAt(0.55, QColor(0, 180, 255, 120));
                glow.setColorAt(1.0, QColor(0, 180, 255, 0));
                p.setPen(Qt::NoPen);
                p.setBrush(glow);
                p.drawEllipse(QPointF(px, midY), 6.5, 6.5);

                // Yellow-gold teardrop map pin
                p.setPen(QPen(QColor(38, 22, 4), 1.2));
                QLinearGradient pinGrad(px, midY - 15.0, px, midY);
                pinGrad.setColorAt(0.0, QColor(255, 224, 66));
                pinGrad.setColorAt(1.0, QColor(246, 162, 12));
                p.setBrush(pinGrad);
                QPainterPath pin;
                pin.moveTo(px, midY);
                pin.lineTo(px - 5.2, midY - 8.5);
                pin.arcTo(QRectF(px - 5.2, midY - 14.5, 10.4, 10.4), 180, -180);
                pin.lineTo(px, midY);
                pin.closeSubpath();
                p.drawPath(pin);
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(22, 28, 38));
                p.drawEllipse(QPointF(px, midY - 9.2), 2.1, 2.1);
            } else {
                p.setPen(QPen(QColor(236, 239, 241), 1.2));
                p.setBrush(col);
                p.drawEllipse(QPointF(px, midY), 3.6, 3.6);
            }

            if (idx == leaderIdx && racers.size() > 1 && !racer.isCrashed) {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(255, 200, 30));
                QPolygonF crown;
                crown << QPointF(px - 3.5, midY - 15.0) << QPointF(px - 3.5, midY - 18.0)
                      << QPointF(px - 1.2, midY - 16.5) << QPointF(px, midY - 18.5)
                      << QPointF(px + 1.2, midY - 16.5) << QPointF(px + 3.5, midY - 18.0)
                      << QPointF(px + 3.5, midY - 15.0);
                p.drawPolygon(crown);
            }
        }

        // Crisp vector checkered finish flag at right end of track
        const qreal fx = trackX1 + 4.0;
        const qreal fy = midY - 7.0;
        p.setPen(QPen(QColor(235, 242, 250), 1.5, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(fx, fy), QPointF(fx - 1.5, fy + 13.0));
        p.setPen(Qt::NoPen);
        const qreal cw = 3.0;
        const qreal ch = 2.6;
        for (int row = 0; row < 3; ++row) {
            for (int colIdx = 0; colIdx < 4; ++colIdx) {
                bool isWhite = ((row + colIdx) % 2 == 0);
                p.setBrush(isWhite ? QColor(248, 250, 255) : QColor(16, 22, 32));
                p.drawRect(QRectF(fx + 1.0 + colIdx * cw, fy + row * ch, cw, ch));
            }
        }

        // Left "0m" & Right "<N>m" labels
        p.setPen(QColor(242, 248, 255));
        p.drawText(QRectF(m_x + 10.0, m_y, leftW - 12.0, m_height), Qt::AlignLeft | Qt::AlignVCenter, "0m");

        p.setPen(QColor(255, 198, 36));
        p.drawText(QRectF(fx + 15.0, m_y, m_x + m_width - (fx + 15.0) - 10.0, m_height),
                   Qt::AlignRight | Qt::AlignVCenter, lenQ);
    }
}

} // namespace UI
