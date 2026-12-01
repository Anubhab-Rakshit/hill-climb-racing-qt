#include "FuelBar.h"
#include "RasterFont.h"
#include "UITheme.h"
#include "UIComponents.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QPen>
#include <QFont>

namespace UI {

FuelBar::FuelBar(int x, int y, int w, int h)
    : m_x(x)
    , m_y(y)
    , m_w(w)
    , m_h(h)
    , m_fuelPercent(100.0f)
    , m_blinkTimer(0.0f)
    , m_blinkState(false)
{
}

void FuelBar::setFuel(float fuelPercent) {
    m_fuelPercent = std::clamp(fuelPercent, 0.0f, 100.0f);
}

void FuelBar::update(float dt) {
    if (m_flashTimer > 0.0f) {
        m_flashTimer = std::max(0.0f, m_flashTimer - dt);
    }
    if (m_fuelPercent < 25.0f) {
        m_blinkTimer += dt;
        if (m_blinkTimer >= 0.22f) {
            m_blinkTimer = 0.0f;
            m_blinkState = !m_blinkState;
        }
    } else {
        m_blinkState = false;
        m_blinkTimer = 0.0f;
    }
}

void FuelBar::render(Graphics::Framebuffer& fb) {
    const bool lowBlink = (m_fuelPercent < 25.0f && m_blinkState);
    const QColor accentCol = (m_flashTimer > 0.0f) ? QColor(46, 232, 118)
                           : lowBlink              ? QColor(255, 38, 64)
                                                   : QColor(255, 168, 12);

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal x = m_x;
        const qreal y = m_y;
        const qreal w = m_w;
        const qreal h = m_h;
        const qreal c = std::min<qreal>(9.0, h * 0.34);

        // Angled tactical hexagonal capsule
        QPainterPath frame;
        frame.moveTo(x + c, y);
        frame.lineTo(x + w - c, y);
        frame.lineTo(x + w, y + h * 0.5);
        frame.lineTo(x + w - c, y + h);
        frame.lineTo(x + c, y + h);
        frame.lineTo(x, y + h * 0.5);
        frame.closeSubpath();

        // Ambient drop shadow
        p.save();
        p.translate(1.0, 2.5);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(3, 6, 12, 160));
        p.drawPath(frame);
        p.restore();

        // Dark brushed metallic body
        QLinearGradient bg(x, y, x, y + h);
        bg.setColorAt(0.0, QColor(34, 42, 52, 246));
        bg.setColorAt(0.5, QColor(18, 24, 32, 248));
        bg.setColorAt(1.0, QColor(9, 13, 19, 252));
        p.setBrush(bg);
        p.setPen(QPen(QColor(86, 102, 120, 220), 1.4));
        p.drawPath(frame);

        // Left amber-orange armored bezel flanges (top-left & bottom-left)
        const qreal flangeW = w * 0.34;
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(accentCol, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPainterPath leftFlange;
        leftFlange.moveTo(x + flangeW, y + 0.8);
        leftFlange.lineTo(x + c, y + 0.8);
        leftFlange.lineTo(x + 0.8, y + h * 0.5);
        leftFlange.lineTo(x + c, y + h - 0.8);
        leftFlange.lineTo(x + flangeW, y + h - 0.8);
        p.drawPath(leftFlange);

        // Subtle inner top specular line
        p.setPen(QPen(QColor(255, 255, 255, 48), 1.0));
        p.drawLine(QPointF(x + flangeW + 4.0, y + 2.0), QPointF(x + w - c - 2.0, y + 2.0));

        // Gold/amber gas pump vector icon on left
        const qreal px0 = x + 13.0;
        const qreal py0 = y + h * 0.5 - 7.5;
        p.setPen(Qt::NoPen);
        p.setBrush(accentCol);
        p.drawRoundedRect(QRectF(px0, py0 + 1.0, 10.0, 14.0), 1.8, 1.8);
        p.drawRect(QRectF(px0 - 1.2, py0 + 14.0, 12.4, 2.0));
        // Dark meter screen inside pump
        p.setBrush(QColor(16, 22, 30));
        p.drawRoundedRect(QRectF(px0 + 1.8, py0 + 2.8, 6.4, 4.6), 1.0, 1.0);
        // Pump nozzle & hose
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(accentCol, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPainterPath hose;
        hose.moveTo(px0 + 10.0, py0 + 5.0);
        hose.lineTo(px0 + 13.0, py0 + 5.0);
        hose.lineTo(px0 + 13.0, py0 + 11.5);
        hose.lineTo(px0 + 14.8, py0 + 10.0);
        p.drawPath(hose);

        // Inline bold italic "FUEL" label
        QFont lblFont("DejaVu Sans");
        lblFont.setStyleHint(QFont::SansSerif);
        lblFont.setPixelSize(11);
        lblFont.setBold(true);
        lblFont.setItalic(true);
        p.setFont(lblFont);
        p.setPen(QColor(242, 246, 252));
        p.drawText(QRectF(x + 31.0, y, 36.0, h), Qt::AlignLeft | Qt::AlignVCenter, "FUEL");

        // Recessed continuous gradient fuel meter bar
        const qreal barX = x + 69.0;
        const qreal barH = std::max<qreal>(12.0, h - 16.0);
        const qreal barY = y + (h - barH) * 0.5;
        const qreal barW = std::max<qreal>(40.0, w - 114.0);

        p.setBrush(QColor(9, 13, 19, 245));
        p.setPen(QPen(QColor(54, 68, 86, 220), 1.1));
        p.drawRoundedRect(QRectF(barX, barY, barW, barH), 3.0, 3.0);

        // Smooth horizontal Red-Orange -> Amber -> Yellow -> Lime-Green fill
        const qreal fillFrac = std::clamp(static_cast<qreal>(m_fuelPercent) / 100.0, 0.0, 1.0);
        const qreal innerW = (barW - 4.0) * fillFrac;
        if (innerW > 1.0) {
            QRectF fillRect(barX + 2.0, barY + 2.0, innerW, barH - 4.0);
            QLinearGradient fg(barX + 2.0, barY, barX + barW - 2.0, barY);
            if (lowBlink) {
                fg.setColorAt(0.0, QColor(255, 42, 42));
                fg.setColorAt(1.0, QColor(255, 110, 40));
            } else {
                fg.setColorAt(0.0, QColor(255, 62, 18));
                fg.setColorAt(0.38, QColor(255, 162, 10));
                fg.setColorAt(0.72, QColor(220, 228, 22));
                fg.setColorAt(1.0, QColor(88, 226, 36));
            }
            p.setPen(Qt::NoPen);
            p.setBrush(fg);
            p.drawRoundedRect(fillRect, 2.0, 2.0);

            // Top glossy sheen inside bar
            QLinearGradient sheen(fillRect.topLeft(), fillRect.bottomLeft());
            sheen.setColorAt(0.0, QColor(255, 255, 255, 85));
            sheen.setColorAt(0.5, QColor(255, 255, 255, 0));
            p.setBrush(sheen);
            p.drawRoundedRect(QRectF(fillRect.left(), fillRect.top(), fillRect.width(), fillRect.height() * 0.45), 1.5, 1.5);
        }

        // Inline bold percentage readout on right
        QFont pctFont("DejaVu Sans");
        pctFont.setStyleHint(QFont::SansSerif);
        pctFont.setPixelSize(11);
        pctFont.setBold(true);
        p.setFont(pctFont);
        const QString pctQ = QString("%1%").arg(static_cast<int>(std::round(m_fuelPercent)));
        p.setPen(lowBlink ? QColor(255, 92, 92) : QColor(244, 248, 252));
        p.drawText(QRectF(barX + barW + 4.0, y, w - (barX - x + barW) - 10.0, h),
                   Qt::AlignRight | Qt::AlignVCenter, pctQ);
    }

    if (m_fuelPercent < 25.0f && m_blinkState) {
        int alertX = m_x;
        int alertY = m_y + m_h + 32;
        int alertW = 120;
        int alertH = 18;
        UIComponents::drawArcadePanel(fb, alertX, alertY, alertW, alertH, 0xEEB71C1C, 0xFFFF5252, 0xFFFF5252, 2, true, true);
        Graphics::RasterFont::drawStringCentered(fb, alertX + alertW / 2, alertY + 4, "! LOW FUEL !", Theme::TEXT_WHITE, 1);
    }
}

} // namespace UI
