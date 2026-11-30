#include "RasterFont.h"
#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <algorithm>
#include <cctype>

namespace Graphics {

namespace {

QColor argbToQColor(uint32_t argb) {
    return QColor(static_cast<int>((argb >> 16) & 0xFF),
                  static_cast<int>((argb >> 8) & 0xFF),
                  static_cast<int>(argb & 0xFF),
                  static_cast<int>((argb >> 24) & 0xFF));
}

QFont makeUiFont(int scale) {
    int s = std::max(1, scale);
    QFont font("DejaVu Sans");
    font.setStyleHint(QFont::SansSerif);
    font.setWeight(s >= 2 ? QFont::ExtraBold : QFont::Bold);
    font.setHintingPreference(QFont::PreferFullHinting);
    font.setStyleStrategy(static_cast<QFont::StyleStrategy>(QFont::PreferAntialias | QFont::ForceOutline));
    // Tuned pixel sizes so stacked 12-14px labels never touch vertically across all 18 screens
    const int pxSize = (s == 1) ? 9 : (s == 2 ? 14 : 14 + (s - 2) * 6);
    font.setPixelSize(pxSize);
    font.setLetterSpacing(QFont::PercentageSpacing, 98.0);
    return font;
}

} // namespace

void RasterFont::drawChar(Framebuffer& fb, int x, int y, char c, uint32_t color, int scale) {
    std::string s(1, c);
    drawString(fb, x, y, s, color, scale, 1);
}

void RasterFont::drawString(Framebuffer& fb, int x, int y, const std::string& text, uint32_t color, int scale, int /*letterSpacing*/) {
    if (text.empty()) return;
    if (((color >> 24) & 0xFF) == 0) return;

    QPainter painter(&fb.getImage());
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QFont font = makeUiFont(scale);
    painter.setFont(font);
    const QFontMetrics fm(font);
    const int lineHeight = std::max(7 * scale, fm.height());

    painter.setPen(argbToQColor(color));

    int curY = y;
    size_t start = 0;
    while (start <= text.size()) {
        size_t nl = text.find('\n', start);
        std::string line = (nl == std::string::npos) ? text.substr(start) : text.substr(start, nl - start);
        if (!line.empty()) {
            const int targetH = 7 * std::max(1, scale);
            const int baselineY = curY + (targetH + fm.ascent() - fm.descent()) / 2;
            painter.drawText(x, baselineY, QString::fromStdString(line));
        }
        if (nl == std::string::npos) break;
        start = nl + 1;
        curY += lineHeight + 2 * std::max(1, scale);
    }
}

void RasterFont::drawStringCentered(Framebuffer& fb, int cx, int y, const std::string& text, uint32_t color, int scale) {
    if (text.empty()) return;
    if (((color >> 24) & 0xFF) == 0) return;

    QPainter painter(&fb.getImage());
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QFont font = makeUiFont(scale);
    painter.setFont(font);
    const QFontMetrics fm(font);
    const QString qtext = QString::fromStdString(text);
    const int w = fm.horizontalAdvance(qtext);
    const int targetH = 7 * std::max(1, scale);
    const int baselineY = y + (targetH + fm.ascent() - fm.descent()) / 2;

    painter.setPen(argbToQColor(color));
    painter.drawText(cx - w / 2, baselineY, qtext);
}

int RasterFont::getTextWidth(const std::string& text, int scale, int letterSpacing) {
    if (text.empty()) return 0;
    int s = std::max(1, scale);
    const QFont font = makeUiFont(s);
    const QFontMetrics fm(font);
    int actualW = fm.horizontalAdvance(QString::fromStdString(text));
    int legacyW = static_cast<int>(text.size()) * (5 * s + letterSpacing * s) - letterSpacing * s;
    return std::max(actualW, std::min(legacyW, actualW + 8));
}

int RasterFont::getTextHeight(int scale) {
    return 7 * std::max(1, scale);
}

} // namespace Graphics
