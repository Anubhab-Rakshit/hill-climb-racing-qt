#include "RetroButton.h"
#include "RasterFont.h"
#include "UITheme.h"

#include <QColor>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QFont>
#include <QFontMetrics>
#include <QPen>
#include <algorithm>

namespace UI {

namespace {

QColor toQColor(uint32_t argb) {
    return QColor(static_cast<int>((argb >> 16) & 0xFF),
                  static_cast<int>((argb >> 8) & 0xFF),
                  static_cast<int>(argb & 0xFF),
                  static_cast<int>((argb >> 24) & 0xFF));
}

} // namespace

RetroButton::RetroButton(int x, int y, int w, int h, const std::string& text, uint32_t baseColor)
    : m_x(x)
    , m_y(y)
    , m_w(w)
    , m_h(h)
    , m_text(text)
    , m_baseColor(baseColor)
    , m_textColor(Theme::TEXT_WHITE)
    , m_enabled(true)
    , m_hovered(false)
    , m_pressed(false)
    , m_onClick(nullptr)
    , m_onSound(nullptr)
{
}

bool RetroButton::contains(int px, int py) const {
    return (px >= m_x && px < m_x + m_w && py >= m_y && py < m_y + m_h);
}

void RetroButton::onMouseMove(int px, int py) {
    m_hovered = contains(px, py);
}

bool RetroButton::onMouseDown(int px, int py) {
    if (!m_enabled) return false;
    if (contains(px, py)) {
        m_pressed = true;
        return true;
    }
    return false;
}

void RetroButton::onMouseUp(int px, int py) {
    if (!m_enabled) {
        m_pressed = false;
        return;
    }
    if (m_pressed && contains(px, py)) {
        m_pressed = false;
        if (m_onSound) m_onSound();
        if (m_onClick) m_onClick();
    }
    m_pressed = false;
}

void RetroButton::render(Graphics::Framebuffer& fb, int fontScale) const {
    if (m_w <= 0 || m_h <= 0) return;

    const qreal radius = std::min<qreal>(10.0, m_h * 0.30);
    const int pressOffset = (m_enabled && m_pressed) ? 2 : 0;

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        const QRectF bodyRect(m_x, m_y + pressOffset, m_w, m_h - pressOffset * 0.5);

        // 1. Soft elevated drop shadow
        if (!m_pressed) {
            QRectF shadowRect(m_x + 1.0, m_y + 3.0, m_w, m_h);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(5, 9, 16, 125));
            p.drawRoundedRect(shadowRect, radius, radius);
        }

        if (!m_enabled) {
            QLinearGradient disGrad(bodyRect.topLeft(), bodyRect.bottomLeft());
            disGrad.setColorAt(0.0, QColor(36, 46, 58, 235));
            disGrad.setColorAt(1.0, QColor(22, 29, 38, 240));
            p.setBrush(disGrad);
            p.setPen(QPen(QColor(60, 75, 92, 180), 1.2));
            p.drawRoundedRect(bodyRect, radius, radius);
        } else {
            uint32_t baseCol = m_baseColor;
            if (m_hovered && !m_pressed) {
                baseCol = Theme::lighten(m_baseColor, 26);
            } else if (m_pressed) {
                baseCol = Theme::darken(m_baseColor, 26);
            }

            // Outer hover glow
            if (m_hovered && !m_pressed) {
                QColor glow = toQColor(Theme::lighten(m_baseColor, 60));
                glow.setAlpha(115);
                p.setPen(QPen(glow, 2.5));
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(bodyRect.adjusted(-1.2, -1.2, 1.2, 1.2), radius + 1.5, radius + 1.5);
            }

            // Rich high-contrast Play Store button gradient (vivid, non-faded)
            QColor topCol = toQColor(Theme::lighten(baseCol, 28));
            QColor midCol = toQColor(baseCol);
            QColor botCol = toQColor(Theme::darken(baseCol, 55));
            topCol.setAlpha(255);
            midCol.setAlpha(255);
            botCol.setAlpha(255);

            QLinearGradient grad(bodyRect.topLeft(), bodyRect.bottomLeft());
            if (m_pressed) {
                grad.setColorAt(0.0, botCol);
                grad.setColorAt(0.5, midCol);
                grad.setColorAt(1.0, topCol);
            } else {
                grad.setColorAt(0.0, topCol);
                grad.setColorAt(0.48, midCol);
                grad.setColorAt(1.0, botCol);
            }

            p.setBrush(grad);
            p.setPen(QPen(QColor(8, 13, 22, 220), 1.5));
            p.drawRoundedRect(bodyRect, radius, radius);

            // Upper glass specular reflection band
            if (!m_pressed) {
                QPainterPath clipPath;
                clipPath.addRoundedRect(bodyRect.adjusted(1.5, 1.5, -1.5, -1.5), radius - 1.0, radius - 1.0);
                p.save();
                p.setClipPath(clipPath);
                QRectF glossRect(bodyRect.left() + 2.0, bodyRect.top() + 1.5,
                                 bodyRect.width() - 4.0, bodyRect.height() * 0.44);
                QLinearGradient glossGrad(glossRect.topLeft(), glossRect.bottomLeft());
                glossGrad.setColorAt(0.0, QColor(255, 255, 255, 52));
                glossGrad.setColorAt(1.0, QColor(255, 255, 255, 0));
                p.setPen(Qt::NoPen);
                p.setBrush(glossGrad);
                p.drawRoundedRect(glossRect, radius * 0.7, radius * 0.7);
                p.restore();
            }

            // Crisp inner top rim highlight
            p.setPen(QPen(QColor(255, 255, 255, m_pressed ? 30 : 95), 1.0));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(bodyRect.adjusted(1.2, 1.2, -1.2, -1.2), std::max<qreal>(2.0, radius - 1.0), std::max<qreal>(2.0, radius - 1.0));
        }

        // Optional Key Hint Pill Badge (top-right on compact buttons so icons like || never collide)
        if (!m_keyHint.empty()) {
            const bool compactBtn = (m_w < 68);
            int kw = std::max(18, Graphics::RasterFont::getTextWidth(m_keyHint, 1) + 8);
            int kh = compactBtn ? 11 : 14;
            int kx = compactBtn ? (m_x + (m_w - kw) / 2) : (m_x + m_w - kw - 6);
            int ky = compactBtn ? (m_y + 2 + pressOffset) : (m_y + (m_h - kh) / 2 + pressOffset);
            QRectF keyRect(kx, ky, kw, kh);
            p.setBrush(QColor(7, 12, 20, 225));
            p.setPen(QPen(QColor(0, 229, 255, 140), 1.0));
            p.drawRoundedRect(keyRect, 3.5, 3.5);
        }
    }

    // Auto-fitted crisp button text so labels never overflow borders or collide with key-hint pills
    const bool compactHintBtn = (!m_keyHint.empty() && m_w < 68);
    const int keyPillW = (!m_keyHint.empty() && !compactHintBtn)
                             ? (std::max(18, Graphics::RasterFont::getTextWidth(m_keyHint, 1) + 8) + 12)
                             : 0;
    const int availW = std::max(16, m_w - keyPillW - 14);
    const int textCenterX = m_x + (m_w - keyPillW) / 2;

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::TextAntialiasing, true);
        p.setRenderHint(QPainter::Antialiasing, true);

        int s = std::max(1, fontScale);
        int pxSize = (s == 1) ? 9 : (s == 2 ? 14 : 14 + (s - 2) * 6);
        QFont font("DejaVu Sans");
        font.setStyleHint(QFont::SansSerif);
        font.setWeight(s >= 2 ? QFont::ExtraBold : QFont::Bold);
        font.setHintingPreference(QFont::PreferFullHinting);

        const QString qtext = QString::fromStdString(m_text);
        font.setPixelSize(pxSize);
        while (pxSize > 8 && QFontMetrics(font).horizontalAdvance(qtext) > availW) {
            --pxSize;
            font.setPixelSize(pxSize);
        }
        p.setFont(font);
        const QFontMetrics fm(font);
        const int tw = fm.horizontalAdvance(qtext);
        const int drawX = textCenterX - tw / 2;
        const int drawY = compactHintBtn
                              ? (m_y + m_h - 6 + pressOffset)
                              : (m_y + (m_h + fm.ascent() - fm.descent()) / 2 + pressOffset);

        p.setPen(QColor(5, 8, 14, 190));
        p.drawText(drawX + 1, drawY + 1, qtext);

        uint32_t textCol = !m_enabled ? 0xFF6B7F90 : ((m_hovered && !m_pressed) ? 0xFFFFFFFF : m_textColor);
        p.setPen(toQColor(textCol));
        p.drawText(drawX, drawY, qtext);
    }

    if (!m_keyHint.empty()) {
        const bool compactBtn = (m_w < 68);
        int kw = std::max(18, Graphics::RasterFont::getTextWidth(m_keyHint, 1) + 8);
        int kh = compactBtn ? 11 : 14;
        int kx = compactBtn ? (m_x + (m_w - kw) / 2) : (m_x + m_w - kw - 6);
        int ky = compactBtn ? (m_y + 2 + pressOffset) : (m_y + (m_h - kh) / 2 + pressOffset);
        Graphics::RasterFont::drawStringCentered(fb, kx + kw / 2, ky + (compactBtn ? 2 : 3), m_keyHint, Theme::CYAN_UPGRADE, 1);
    }
}

} // namespace UI
