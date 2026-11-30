#include "MinimapRadar.h"
#include "UITheme.h"
#include "UIComponents.h"
#include "RasterFont.h"

#include <QColor>
#include <QLinearGradient>
#include <QPainter>
#include <QPen>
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

    UIComponents::drawArcadePanel(fb, m_x, m_y, m_width, m_height, 0xEE090F1A, Theme::CARD_BORDER, 0xFF37474F, 2, true, false);

    // Reserve clean left/right label margins so "0m" and "550m" never overlap the start tick or finish flag
    const std::string lenStr = std::to_string(static_cast<int>(m_courseLength)) + "m";
    const int leftLabelW = Graphics::RasterFont::getTextWidth("0m", 1) + 14;
    const int rightLabelW = Graphics::RasterFont::getTextWidth(lenStr, 1) + 22;

    const int trackX0 = m_x + std::max(28, leftLabelW);
    const int trackX1 = m_x + m_width - std::max(44, rightLabelW);
    const int trackW = std::max(40, trackX1 - trackX0);
    const int midY = m_y + m_height / 2;

    // Find current leader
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

        // Smooth rounded track rail
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(24, 36, 52, 240));
        p.drawRoundedRect(QRectF(trackX0, midY - 2.0, trackW, 4.0), 2.0, 2.0);

        // Progress highlight up to local racer
        for (const auto& r : racers) {
            if (r.isLocal) {
                float frac = std::clamp(r.distance / m_courseLength, 0.0f, 1.0f);
                if (frac > 0.005f) {
                    QLinearGradient progGrad(trackX0, midY, trackX0 + trackW * frac, midY);
                    progGrad.setColorAt(0.0, QColor(0, 230, 118, 220));
                    progGrad.setColorAt(1.0, QColor(0, 229, 255, 240));
                    p.setBrush(progGrad);
                    p.drawRoundedRect(QRectF(trackX0, midY - 2.0, trackW * frac, 4.0), 2.0, 2.0);
                }
                break;
            }
        }

        // Quarter ticks
        p.setPen(QPen(QColor(82, 108, 134, 180), 1.2));
        for (int q = 1; q <= 3; ++q) {
            qreal qx = trackX0 + (trackW * q) / 4.0;
            p.drawLine(QPointF(qx, midY - 4.0), QPointF(qx, midY + 4.0));
        }

        // Start & finish posts
        p.setPen(QPen(QColor(0, 230, 118), 2.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(trackX0, midY - 6.0), QPointF(trackX0, midY + 6.0));
        p.setPen(QPen(QColor(255, 179, 0), 2.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(trackX1, midY - 6.0), QPointF(trackX1, midY + 6.0));

        // Racer pins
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
                p.setPen(QPen(QColor(255, 255, 255), 1.6));
                p.setBrush(col);
                p.drawRoundedRect(QRectF(px - 4.0, midY - 5.5, 8.0, 11.0), 3.0, 3.0);
            } else {
                p.setPen(QPen(QColor(236, 239, 241), 1.2));
                p.setBrush(col);
                p.drawEllipse(QPointF(px, midY), 4.0, 4.0);
            }

            if (idx == leaderIdx && racers.size() > 1 && !racer.isCrashed) {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(255, 200, 30));
                QPolygonF crown;
                crown << QPointF(px - 3.5, midY - 6.5) << QPointF(px - 3.5, midY - 10.0)
                      << QPointF(px - 1.2, midY - 8.2) << QPointF(px, midY - 10.5)
                      << QPointF(px + 1.2, midY - 8.2) << QPointF(px + 3.5, midY - 10.0)
                      << QPointF(px + 3.5, midY - 6.5);
                p.drawPolygon(crown);
            }
        }
    }

    UIComponents::drawCheckeredFlag(fb, trackX1 + 2, midY - 6, 8);

    // Cleanly separated legend labels
    Graphics::RasterFont::drawString(fb, m_x + 8, midY - 4, "0m", Theme::TEXT_MUTED, 1);
    int lenW = Graphics::RasterFont::getTextWidth(lenStr, 1);
    Graphics::RasterFont::drawString(fb, m_x + m_width - lenW - 7, midY - 4, lenStr, Theme::GOLD, 1);
}

} // namespace UI
