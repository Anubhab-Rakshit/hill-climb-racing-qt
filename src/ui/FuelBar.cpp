#include "FuelBar.h"
#include "RasterFont.h"
#include "UITheme.h"
#include "UIComponents.h"
#include <algorithm>
#include <string>
#include <QPainter>
#include <QLinearGradient>
#include <QPen>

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
    // 1. Outer Aerodynamic Arcade Pod Container
    uint32_t borderCol = (m_flashTimer > 0.0f) ? 0xFF00E676 :
                         (m_fuelPercent < 25.0f && m_blinkState) ? 0xFFFF1744 : Theme::CARD_BORDER;
    uint32_t accentCol = (m_flashTimer > 0.0f) ? 0xFF00E676 :
                         (m_fuelPercent < 25.0f && m_blinkState) ? 0xFFFF1744 : 0;
    UIComponents::drawArcadePanel(fb, m_x, m_y, m_w, m_h, 0xEE090E18, borderCol, accentCol, 2, true, true);

    // 2. Pixel Fuel Pump Icon (centered vertically)
    int iconY = m_y + (m_h - 14) / 2;
    uint32_t pumpCol = (m_fuelPercent < 25.0f) ? (m_blinkState ? 0xFFFF1744 : 0xFFB71C1C) : Theme::GOLD;
    UIComponents::drawFuelPumpIcon(fb, m_x + 8, iconY, pumpCol);

    // "FUEL" Label
    int textY = m_y + (m_h - 9) / 2;
    Graphics::RasterFont::drawString(fb, m_x + 24, textY, "FUEL", Theme::TEXT_WHITE, 1);

    // 3. Segmented Bar Area
    int barStartX = m_x + 54;
    int barH = m_h - 14;
    int barStartY = m_y + (m_h - barH) / 2;
    int barW = m_w - 62;

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        const QRectF trackRect(barStartX, barStartY, barW, barH);
        p.setBrush(QColor(16, 24, 36, 235));
        p.setPen(QPen(QColor(42, 58, 78, 200), 1.0));
        p.drawRoundedRect(trackRect, 5.0, 5.0);

        const qreal fillW = (barW - 4.0) * (m_fuelPercent / 100.0f);
        if (fillW > 2.0) {
            QRectF fillRect(barStartX + 2.0, barStartY + 2.0, fillW, barH - 4.0);
            QLinearGradient grad(barStartX, barStartY, barStartX + barW, barStartY);
            grad.setColorAt(0.0, (m_fuelPercent < 25.0f && m_blinkState) ? QColor(255, 50, 80) : QColor(229, 57, 53));
            grad.setColorAt(0.42, QColor(255, 193, 7));
            grad.setColorAt(0.82, QColor(0, 230, 118));
            grad.setColorAt(1.0, QColor(105, 240, 174));

            p.setPen(Qt::NoPen);
            p.setBrush(grad);
            p.drawRoundedRect(fillRect, 3.5, 3.5);

            // Glossy top sheen on fuel bar
            QRectF gloss(fillRect.left(), fillRect.top(), fillRect.width(), fillRect.height() * 0.45);
            p.setBrush(QColor(255, 255, 255, 72));
            p.drawRoundedRect(gloss, 3.0, 3.0);
        }
    }

    // 4. Low Fuel Alert Warning Banner (docked neatly directly below the fuel capsule)
    if (m_fuelPercent < 25.0f && m_blinkState) {
        int alertX = m_x;
        int alertY = m_y + m_h + 3;
        int alertW = 120;
        int alertH = 18;

        UIComponents::drawArcadePanel(fb, alertX, alertY, alertW, alertH, 0xEEB71C1C, 0xFFFF5252, 0xFFFF5252, 2, true, true);
        Graphics::RasterFont::drawStringCentered(fb, alertX + alertW / 2, alertY + 4, "! LOW FUEL !", Theme::TEXT_WHITE, 1);
    }
}

} // namespace UI
