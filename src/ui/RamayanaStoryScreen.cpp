#include "RamayanaStoryScreen.h"
#include "UITheme.h"
#include "UIComponents.h"
#include "RasterFont.h"
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QRadialGradient>
#include <algorithm>
#include <cmath>

namespace UI {

RamayanaStoryScreen::RamayanaStoryScreen()
    : m_btnLaunch(0, 0, 250, 42, "START LANKA RESCUE >", 0xFFE65100)
    , m_btnBack(24, 18, 120, 38, "< MENU [ESC]", 0xFF37474F)
{
    m_btnLaunch.setOnClick([this]() { beginQuestNow(); });
    setDimensions(m_width, m_height);
}

void RamayanaStoryScreen::reset() {
    m_elapsed = 0.0f;
    m_launched = false;
}

void RamayanaStoryScreen::setDimensions(int width, int height) {
    m_width = width;
    m_height = height;
    m_btnBack.setPosition(24, 18);
    m_btnLaunch.setPosition(width - 274, height - 62);
}

void RamayanaStoryScreen::beginQuestNow() {
    if (!m_launched) {
        m_launched = true;
        if (m_onStartQuest) m_onStartQuest();
    }
}

void RamayanaStoryScreen::onMouseMove(int px, int py) {
    m_btnBack.onMouseMove(px, py);
    m_btnLaunch.onMouseMove(px, py);
}

bool RamayanaStoryScreen::onMouseDown(int px, int py) {
    if (m_btnBack.onMouseDown(px, py)) return true;
    if (m_btnLaunch.onMouseDown(px, py)) return true;
    return false;
}

void RamayanaStoryScreen::onMouseUp(int px, int py) {
    m_btnBack.onMouseUp(px, py);
    m_btnLaunch.onMouseUp(px, py);
}

void RamayanaStoryScreen::update(float dt) {
    if (m_launched) return;
    m_elapsed += dt;
    if (m_elapsed >= DURATION) {
        beginQuestNow();
    }
}

void RamayanaStoryScreen::render(Graphics::Framebuffer& fb) {
    bool sceneTwo = (m_elapsed >= 4.5f);
    float localP = sceneTwo ? std::clamp((m_elapsed - 4.5f) / 4.5f, 0.0f, 1.0f)
                            : std::clamp(m_elapsed / 4.5f, 0.0f, 1.0f);

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        QLinearGradient sky(0, 0, 0, m_height);
        if (!sceneTwo) {
            sky.setColorAt(0.0, QColor(18, 6, 30));
            sky.setColorAt(0.6, QColor(88, 18, 22));
            sky.setColorAt(1.0, QColor(24, 12, 16));
        } else {
            sky.setColorAt(0.0, QColor(20, 22, 54));
            sky.setColorAt(0.6, QColor(196, 86, 14));
            sky.setColorAt(1.0, QColor(255, 194, 52));
        }
        p.fillRect(0, 0, m_width, m_height, sky);

        if (!sceneTwo) {
            // Scene 1: Pushpaka Vimana silhouette crossing stormy night sky toward Golden Lanka
            qreal shipX = m_width * (0.15 + localP * 0.65);
            qreal shipY = m_height * 0.34 + std::sin(m_elapsed * 3.0) * 10.0;
            QRadialGradient aura(shipX, shipY, 68);
            aura.setColorAt(0.0, QColor(255, 210, 60, 170));
            aura.setColorAt(1.0, QColor(255, 60, 0, 0));
            p.fillRect(0, 0, m_width, m_height, aura);

            p.setBrush(QColor(220, 165, 35));
            p.setPen(QPen(QColor(255, 235, 130), 2.0));
            QPolygonF vimana;
            vimana << QPointF(shipX - 42, shipY + 12) << QPointF(shipX - 24, shipY - 12)
                   << QPointF(shipX, shipY - 26) << QPointF(shipX + 26, shipY - 10)
                   << QPointF(shipX + 46, shipY + 12);
            p.drawPolygon(vimana);
        } else {
            // Scene 2: Golden Setu Bridge & Glowing Bow over Lanka horizon
            qreal citX = m_width * 0.78;
            qreal citY = m_height * 0.56;
            p.setBrush(QColor(255, 186, 28, 220));
            p.setPen(QPen(QColor(255, 235, 120), 2.0));
            p.drawRect(QRectF(citX - 55, citY - 50, 110, 80));
            p.drawRect(QRectF(citX - 42, citY - 82, 24, 34));
            p.drawRect(QRectF(citX + 18, citY - 82, 24, 34));
            p.drawRect(QRectF(citX - 14, citY - 105, 28, 55));

            // Glowing Ram bow & arrow beam
            QRadialGradient bowGlow(m_width * 0.22, m_height * 0.44, 90);
            bowGlow.setColorAt(0.0, QColor(255, 240, 140, 210));
            bowGlow.setColorAt(1.0, QColor(255, 140, 0, 0));
            p.fillRect(0, 0, m_width, m_height, bowGlow);
            p.setPen(QPen(QColor(255, 228, 84), 4.0));
            p.setBrush(Qt::NoBrush);
            p.drawArc(QRectF(m_width * 0.14, m_height * 0.30, 70, 110), -70 * 16, 140 * 16);
            qreal arrowX = m_width * (0.20 + localP * 0.52);
            p.drawLine(QPointF(arrowX - 35, m_height * 0.44), QPointF(arrowX + 35, m_height * 0.44));
        }

        // Foreground ocean & rocky bridge ridge
        QPainterPath waves;
        waves.moveTo(0, m_height);
        for (int x = 0; x <= m_width; x += 12) {
            qreal y = m_height * 0.72 + std::sin(x * 0.03 + m_elapsed * 4.0) * 8.0;
            waves.lineTo(x, y);
        }
        waves.lineTo(m_width, m_height);
        waves.closeSubpath();
        p.fillPath(waves, sceneTwo ? QColor(28, 52, 84, 240) : QColor(14, 22, 42, 240));
    }

    Graphics::RasterFont::drawStringCentered(fb, m_width / 2, 24, "RAMAYANA SPECIAL EVENT", Theme::GOLD, 2);

    int capW = std::min(760, m_width - 60);
    int capX = (m_width - capW) / 2;
    int capY = m_height - 154;
    UIComponents::drawArcadePanel(fb, capX, capY, capW, 74, 0xEC0C121E, Theme::CARD_BORDER, Theme::GOLD, 2);

    if (!sceneTwo) {
        Graphics::RasterFont::drawStringCentered(fb, m_width / 2, capY + 14,
                                                 "RAVAN HAS ABDUCTED MATA SITA TO GOLDEN LANKA!",
                                                 Theme::GOLD, 2);
        Graphics::RasterFont::drawStringCentered(fb, m_width / 2, capY + 42,
                                                 "NOW IT IS ON US TO CROSS THE REALMS AND BRING HER BACK.",
                                                 Theme::TEXT_WHITE, 1);
    } else {
        Graphics::RasterFont::drawStringCentered(fb, m_width / 2, capY + 14,
                                                 "TRACK: LANKA (FOREST -> SANDS -> BRIDGE -> LAVA -> CITADEL)",
                                                 Theme::CYAN_UPGRADE, 2);
        Graphics::RasterFont::drawStringCentered(fb, m_width / 2, capY + 42,
                                                 "REACH 2000m TO LIBERATE MATA SITA AND CLAIM VICTORY!",
                                                 Theme::GOLD, 1);
    }

    m_btnBack.render(fb, 1);
    m_btnLaunch.render(fb, 1);
}

} // namespace UI
