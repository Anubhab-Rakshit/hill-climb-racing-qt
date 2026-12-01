#include "IntroSplashScreen.h"
#include "UITheme.h"
#include "UIComponents.h"
#include "RasterFont.h"
#include "Sprite.h"
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QRadialGradient>
#include <algorithm>
#include <cmath>

namespace UI {

IntroSplashScreen::IntroSplashScreen()
    : m_btnSkip(0, 0, 148, 36, "SKIP INTRO >", 0xFF283548)
{
    m_btnSkip.setOnClick([this]() { skip(); });
    setDimensions(m_width, m_height);
}

void IntroSplashScreen::reset() {
    m_elapsed = 0.0f;
    m_completed = false;
}

void IntroSplashScreen::setDimensions(int width, int height) {
    m_width = width;
    m_height = height;
    m_btnSkip.setPosition(width - 170, height - 52);
}

void IntroSplashScreen::skip() {
    if (!m_completed) {
        m_completed = true;
        if (m_onFinished) m_onFinished();
    }
}

void IntroSplashScreen::onMouseMove(int px, int py) {
    m_btnSkip.onMouseMove(px, py);
}

bool IntroSplashScreen::onMouseDown(int px, int py) {
    if (m_btnSkip.onMouseDown(px, py)) return true;
    return false;
}

void IntroSplashScreen::onMouseUp(int px, int py) {
    m_btnSkip.onMouseUp(px, py);
}

void IntroSplashScreen::update(float dt) {
    if (m_completed) return;
    m_elapsed += dt;
    if (m_elapsed >= DURATION) {
        m_completed = true;
        if (m_onFinished) m_onFinished();
    }
}

void IntroSplashScreen::render(Graphics::Framebuffer& fb, const Core::ProfileManager& profile) {
    float p = std::clamp(m_elapsed / DURATION, 0.0f, 1.0f);

    // 1. Dynamic Dawn-to-Daylight Sky Transition
    {
        QPainter painter(&fb.getImage());
        painter.setRenderHint(QPainter::Antialiasing, true);

        QColor skyTop = (p < 0.35f)
            ? QColor(10, 18, 42)
            : QColor(static_cast<int>(10 + (p - 0.35f) / 0.65f * 15.0f),
                     static_cast<int>(18 + (p - 0.35f) / 0.65f * 84.0f),
                     static_cast<int>(42 + (p - 0.35f) / 0.65f * 155.0f));
        QColor skyBot = (p < 0.45f)
            ? QColor(42, 32, 72)
            : QColor(245, 166, 86);

        QLinearGradient skyGrad(0, 0, 0, m_height);
        skyGrad.setColorAt(0.0, skyTop);
        skyGrad.setColorAt(1.0, skyBot);
        painter.fillRect(0, 0, m_width, m_height, skyGrad);

        // Rising sun glow
        qreal sunY = m_height * (0.72 - p * 0.44);
        qreal sunX = m_width * 0.25;
        QRadialGradient sunGlow(sunX, sunY, m_width * 0.24);
        sunGlow.setColorAt(0.0, QColor(255, 240, 175, 220));
        sunGlow.setColorAt(0.35, QColor(255, 170, 50, 120));
        sunGlow.setColorAt(1.0, QColor(255, 130, 0, 0));
        painter.fillRect(0, 0, m_width, m_height, sunGlow);

        // Scrolling parallax mountains & emerald foreground ridge
        auto drawHills = [&](qreal baseH, qreal freq, qreal amp, qreal speed, const QColor& col) {
            QPainterPath path;
            path.moveTo(0, m_height);
            for (int x = 0; x <= m_width; x += 8) {
                qreal wx = x + m_elapsed * speed;
                qreal y = m_height * baseH + std::sin(wx * freq) * amp + std::cos(wx * freq * 0.47) * (amp * 0.5);
                path.lineTo(x, y);
            }
            path.lineTo(m_width, m_height);
            path.closeSubpath();
            painter.fillPath(path, col);
        };

        drawHills(0.58, 0.0045, 26.0, 28.0, QColor(26, 46, 68, 220));
        drawHills(0.67, 0.0075, 20.0, 62.0, QColor(36, 78, 52, 235));
        drawHills(0.76, 0.0110, 14.0, 145.0, QColor(62, 136, 54, 255));
    }

    // 2. Hero Off-Roader driving across the rolling hills with exhaust/nitro trail
    float carScreenX = -120.0f + p * (m_width + 240.0f);
    float wx = carScreenX + m_elapsed * 145.0f;
    float roadY = m_height * 0.76f + std::sin(wx * 0.0110f) * 14.0f + std::cos(wx * 0.0110f * 0.47f) * 7.0f;
    float bounce = std::sin(m_elapsed * 16.0f) * 2.5f;

    // Animated nitro / exhaust particles behind car
    bool boostActive = (m_elapsed > 3.8f && m_elapsed < 8.0f);
    for (int i = 0; i < 10; ++i) {
        float px = carScreenX - 65.0f - i * 16.0f;
        float py = roadY - 22.0f + std::sin(m_elapsed * 12.0f + i) * 5.0f;
        uint32_t col = boostActive
            ? ((i % 2 == 0) ? 0xCCFF6D00 : 0xAA00E5FF)
            : 0x66B0BEC5;
        fb.fillCircle(static_cast<int>(px), static_cast<int>(py), std::max(3, 12 - i), col);
    }

    Graphics::SpriteRenderer::renderGarageVehicle(
        fb, static_cast<int>(carScreenX), static_cast<int>(roadY - 28.0f), bounce,
        profile, Physics::VehicleType::OFFROADER, Physics::DriverType::BILL, false);

    // 3. Dramatic Title Reveal
    int titleScale = (m_width >= 1200) ? 4 : 3;
    int titleY = static_cast<int>(m_height * 0.20f + (1.0f - std::min(1.0f, p * 2.5f)) * -40.0f);
    Graphics::RasterFont::drawStringCentered(fb, m_width / 2 + 3, titleY + 3, "HILL CLIMB RACING QT", 0xFF060A12, titleScale);
    Graphics::RasterFont::drawStringCentered(fb, m_width / 2, titleY, "HILL CLIMB RACING QT", Theme::GOLD, titleScale);

    if (p > 0.22f) {
        Graphics::RasterFont::drawStringCentered(fb, m_width / 2, titleY + 46,
                                                 "PHYSICS ARCADE EDITION  |  GET READY TO CLIMB!",
                                                 Theme::CYAN_UPGRADE, 2);
    }

    // Progress bar at bottom
    int barW = std::min(520, m_width - 240);
    int barX = 28;
    int barY = m_height - 38;
    fb.fillRect(barX, barY, barW, 10, 0xAA0A111D);
    fb.drawRect(barX, barY, barW, 10, Theme::CARD_BORDER);
    fb.fillRect(barX + 2, barY + 2, static_cast<int>((barW - 4) * p), 6, Theme::GOLD);
    Graphics::RasterFont::drawString(fb, barX, barY - 14, "LOADING ENGINE TELEMETRY...", Theme::TEXT_WHITE, 1);

    m_btnSkip.render(fb, 1);
}

} // namespace UI
