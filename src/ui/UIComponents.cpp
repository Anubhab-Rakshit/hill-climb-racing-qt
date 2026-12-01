#include "UIComponents.h"
#include "RasterFont.h"
#include "UITheme.h"
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QPen>

namespace UI {

std::string UIComponents::formatNumber(int64_t val) {
    if (val == 0) return "0";
    bool neg = (val < 0);
    uint64_t num = neg ? static_cast<uint64_t>(-val) : static_cast<uint64_t>(val);

    std::string s = std::to_string(num);
    int insertPos = static_cast<int>(s.length()) - 3;
    while (insertPos > 0) {
        s.insert(static_cast<size_t>(insertPos), ",");
        insertPos -= 3;
    }
    return neg ? ("-" + s) : s;
}

void UIComponents::drawArcadePanel(Graphics::Framebuffer& fb,
                                   int x, int y, int w, int h,
                                   uint32_t bgCol,
                                   uint32_t borderCol,
                                   uint32_t accentCol,
                                   int accentH,
                                   bool drawBevel,
                                   bool /*drawNotches*/)
{
    if (w <= 4 || h <= 4) return;

    auto toQCol = [](uint32_t argb) {
        return QColor(static_cast<int>((argb >> 16) & 0xFF),
                      static_cast<int>((argb >> 8) & 0xFF),
                      static_cast<int>(argb & 0xFF),
                      static_cast<int>((argb >> 24) & 0xFF));
    };

    const qreal radius = std::min<qreal>(8.0, std::min(w, h) * 0.28);
    const QRectF rect(x, y, w, h);

    QPainter p(&fb.getImage());
    p.setRenderHint(QPainter::Antialiasing, true);

    // 1. Soft drop shadow
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(4, 8, 15, 115));
    p.drawRoundedRect(rect.translated(1.5, 2.5), radius, radius);

    // 2. Crisp high-contrast dark slate panel fill (richer, less faded)
    QColor base = toQCol(bgCol);
    if (base.alpha() > 200) base.setAlpha(246);
    QColor topGlass = base.lighter(114);
    QColor botGlass = base.darker(122);

    QLinearGradient bgGrad(rect.topLeft(), rect.bottomLeft());
    bgGrad.setColorAt(0.0, topGlass);
    bgGrad.setColorAt(1.0, botGlass);

    p.setBrush(bgGrad);
    p.setPen(QPen(toQCol(borderCol).lighter(120), 1.5));
    p.drawRoundedRect(rect, radius, radius);

    // 3. Clipped top accent stripe & glass sheen
    QPainterPath clip;
    clip.addRoundedRect(rect.adjusted(1.0, 1.0, -1.0, -1.0), std::max<qreal>(1.5, radius - 1.0), std::max<qreal>(1.5, radius - 1.0));
    p.save();
    p.setClipPath(clip);

    if (accentCol > 0 && accentH > 0) {
        int strH = std::min(accentH + 1, h - 4);
        QColor acc = toQCol(accentCol);
        QLinearGradient accGrad(rect.left(), rect.top(), rect.right(), rect.top());
        accGrad.setColorAt(0.0, acc.lighter(125));
        accGrad.setColorAt(0.5, acc);
        accGrad.setColorAt(1.0, acc.darker(115));
        p.setPen(Qt::NoPen);
        p.setBrush(accGrad);
        p.drawRect(QRectF(x, y, w, strH));
    }

    if (drawBevel) {
        QLinearGradient sheen(rect.left(), rect.top(), rect.left(), rect.top() + std::min<qreal>(12.0, h * 0.28));
        sheen.setColorAt(0.0, QColor(255, 255, 255, 20));
        sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(sheen);
        p.drawRect(QRectF(x, y, w, std::min<qreal>(16.0, h * 0.35)));
    }
    p.restore();

    // 4. Crisp subtle inner rim
    p.setPen(QPen(QColor(255, 255, 255, 28), 0.9));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(rect.adjusted(1.2, 1.2, -1.2, -1.2), std::max<qreal>(1.5, radius - 1.0), std::max<qreal>(1.5, radius - 1.0));
}

void UIComponents::drawCoinBadge(Graphics::Framebuffer& fb,
                                 int x, int y, int w, int h,
                                 int coins,
                                 float animTime)
{
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        const QRectF r(x, y, w, h);
        QPainterPath frame;
        frame.addRoundedRect(r, h * 0.48, h * 0.48);

        QLinearGradient bg(r.topLeft(), r.bottomLeft());
        bg.setColorAt(0.0, QColor(32, 38, 46, 244));
        bg.setColorAt(1.0, QColor(12, 16, 22, 248));
        p.setBrush(bg);
        p.setPen(QPen(QColor(82, 102, 126, 230), 1.6));
        p.drawPath(frame);

        // Diagonal gold metallic accent slash on right
        p.save();
        p.setClipPath(frame);
        QPolygonF slash;
        slash << QPointF(x + w - 18, y) << QPointF(x + w - 12, y)
              << QPointF(x + w - 22, y + h) << QPointF(x + w - 28, y + h);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 193, 7, 230));
        p.drawPolygon(slash);
        p.restore();
    }

    // Smooth 3D spinning gold coin
    const qreal coinX = x + 18.0;
    const qreal coinY = y + h * 0.5;
    const qreal spin = std::max<qreal>(0.28, std::abs(std::cos(animTime * 3.2f)));
    const qreal rx = 9.0 * spin;
    const qreal ry = 9.0;

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        QRadialGradient coinGrad(coinX - rx * 0.25, coinY - ry * 0.3, ry * 1.15);
        coinGrad.setColorAt(0.0, QColor(255, 250, 196));
        coinGrad.setColorAt(0.55, QColor(255, 193, 7));
        coinGrad.setColorAt(1.0, QColor(214, 108, 0));

        p.setBrush(coinGrad);
        p.setPen(QPen(QColor(135, 62, 0), 1.4));
        p.drawEllipse(QPointF(coinX, coinY), rx, ry);

        if (rx > 4.0) {
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor(255, 245, 175, 175), 1.0));
            p.drawEllipse(QPointF(coinX, coinY), rx * 0.72, ry * 0.72);
        }
    }

    if (rx > 4.5) {
        Graphics::RasterFont::drawStringCentered(fb, static_cast<int>(coinX), static_cast<int>(coinY - 3), "$", 0xFF6D3B00, 1);
    }

    std::string valStr = formatNumber(coins);
    int textY = y + (h - Graphics::RasterFont::getTextHeight(2)) / 2;
    Graphics::RasterFont::drawString(fb, x + 34, textY + 1, valStr, 0xCC05080E, 2);
    Graphics::RasterFont::drawString(fb, x + 33, textY, valStr, Theme::GOLD, 2);
}

void UIComponents::drawKeycap(Graphics::Framebuffer& fb,
                              int x, int y,
                              const std::string& keyText,
                              bool pressed)
{
    int fontScale = 1;
    int textW = Graphics::RasterFont::getTextWidth(keyText, fontScale);
    int w = std::max(18, textW + 10);
    int h = 17;
    int dy = pressed ? 1 : 0;

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(8, 12, 19, 210));
        p.drawRoundedRect(QRectF(x, y + 2, w, h - 2), 4.0, 4.0);

        QLinearGradient grad(x, y + dy, x, y + dy + h - 3);
        grad.setColorAt(0.0, pressed ? QColor(32, 46, 64) : QColor(62, 82, 106));
        grad.setColorAt(1.0, pressed ? QColor(20, 30, 42) : QColor(36, 50, 68));
        p.setBrush(grad);
        p.setPen(QPen(QColor(110, 138, 168, 160), 1.0));
        p.drawRoundedRect(QRectF(x, y + dy, w, h - 3), 4.0, 4.0);
    }

    int cx = x + w / 2;
    int cy = y + dy + (h - 3 - Graphics::RasterFont::getTextHeight(fontScale)) / 2;
    Graphics::RasterFont::drawStringCentered(fb, cx + 1, cy + 1, keyText, 0xFF000000, fontScale);
    Graphics::RasterFont::drawStringCentered(fb, cx, cy, keyText, pressed ? Theme::CYAN_UPGRADE : Theme::TEXT_WHITE, fontScale);
}

void UIComponents::drawSegmentedBar(Graphics::Framebuffer& fb,
                                    int x, int y, int w, int h,
                                    int currentVal, int maxVal,
                                    uint32_t activeCol,
                                    uint32_t inactiveCol,
                                    uint32_t hiCol)
{
    if (maxVal <= 0 || w <= 0 || h <= 0) return;

    auto toQCol = [](uint32_t argb) {
        return QColor(static_cast<int>((argb >> 16) & 0xFF),
                      static_cast<int>((argb >> 8) & 0xFF),
                      static_cast<int>(argb & 0xFF),
                      static_cast<int>((argb >> 24) & 0xFF));
    };

    const qreal gap = (maxVal > 12) ? 1.5 : 2.0;
    const qreal segW = std::max<qreal>(2.0, (w - (maxVal - 1) * gap) / static_cast<qreal>(maxVal));
    const qreal rad = std::min<qreal>(2.5, segW * 0.35);

    QPainter p(&fb.getImage());
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);

    const QColor act = toQCol(activeCol);
    const QColor inact = toQCol(inactiveCol);
    const QColor hi = (hiCol > 0) ? toQCol(hiCol) : QColor(255, 255, 255, 70);

    for (int i = 0; i < maxVal; ++i) {
        qreal sx = x + i * (segW + gap);
        QRectF segRect(sx, y, segW, h);
        if (i < currentVal) {
            p.setBrush(act);
            p.drawRoundedRect(segRect, rad, rad);
            if (h > 4) {
                p.setBrush(hi);
                p.drawRoundedRect(QRectF(sx + 0.5, y + 0.5, segW - 1.0, h * 0.36), rad * 0.7, rad * 0.7);
            }
        } else {
            p.setBrush(inact);
            p.drawRoundedRect(segRect, rad, rad);
        }
    }
}

void UIComponents::drawStar(Graphics::Framebuffer& fb,
                            int cx, int cy, int radius,
                            bool filled,
                            uint32_t color,
                            uint32_t outlineColor)
{
    auto toQCol = [](uint32_t argb) {
        return QColor(static_cast<int>((argb >> 16) & 0xFF),
                      static_cast<int>((argb >> 8) & 0xFF),
                      static_cast<int>(argb & 0xFF),
                      static_cast<int>((argb >> 24) & 0xFF));
    };

    const qreal outerR = std::max<qreal>(4.0, static_cast<qreal>(radius));
    const qreal innerR = outerR * 0.44;
    QPolygonF poly;
    for (int i = 0; i < 10; ++i) {
        qreal r = (i % 2 == 0) ? outerR : innerR;
        qreal ang = -1.57079632679 + i * 0.62831853071;
        poly << QPointF(cx + std::cos(ang) * r, cy + std::sin(ang) * r);
    }

    QPainter p(&fb.getImage());
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(toQCol(outlineColor), 1.1, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(filled ? QBrush(toQCol(color)) : Qt::NoBrush);
    p.drawPolygon(poly);
}

void UIComponents::drawMedalBadge(Graphics::Framebuffer& fb,
                                  int cx, int cy,
                                  int tier,
                                  float animTime)
{
    // tier: 0 = Rookie, 1 = Bronze, 2 = Silver, 3 = Gold, 4 = Platinum
    uint32_t ribbonCol = (tier >= 3) ? 0xFFD32F2F : (tier == 2) ? 0xFF1976D2 : (tier == 1) ? 0xFF00796B : 0xFF455A64;
    uint32_t medalCol;
    uint32_t rimCol;
    uint32_t shineCol;

    switch (tier) {
        case 4: // Platinum Champion
            medalCol = 0xFF00E5FF;
            rimCol   = 0xFF18FFFF;
            shineCol = 0xFFE0F7FA;
            break;
        case 3: // Gold
            medalCol = 0xFFFFD700;
            rimCol   = 0xFFFFA000;
            shineCol = 0xFFFFF9C4;
            break;
        case 2: // Silver
            medalCol = 0xFFCFD8DC;
            rimCol   = 0xFF90A4AE;
            shineCol = 0xFFECEFF1;
            break;
        case 1: // Bronze
            medalCol = 0xFFCD7F32;
            rimCol   = 0xFF8D6E63;
            shineCol = 0xFFFFCC80;
            break;
        default: // Rookie
            medalCol = 0xFF78909C;
            rimCol   = 0xFF455A64;
            shineCol = 0xFFB0BEC5;
            break;
    }

    // 1. Hanging Ribbon
    int ribW = 8;
    int ribH = 14;
    // Left ribbon fold
    fb.fillRect(cx - 10, cy - 20, ribW, ribH, ribbonCol);
    fb.fillRect(cx - 10, cy - 20, 2, ribH, Theme::lighten(ribbonCol, 30));
    // Right ribbon fold
    fb.fillRect(cx + 2, cy - 20, ribW, ribH, Theme::darken(ribbonCol, 20));
    fb.fillRect(cx + 8, cy - 20, 2, ribH, Theme::lighten(ribbonCol, 30));

    // 2. Medallion Body (Radius = 14)
    int r = 14;
    fb.fillCircle(cx, cy, r + 2, 0xFF05080E); // Drop shadow / border
    fb.fillCircle(cx, cy, r, rimCol);
    fb.fillCircle(cx, cy, r - 2, medalCol);

    // Inner embossed circle
    fb.drawCircle(cx, cy, r - 4, Theme::darken(medalCol, 40));

    // Specular Shine Sweep across medal
    float glintPhase = std::fmod(animTime * 1.5f, 3.0f);
    if (glintPhase < 1.0f) {
        int gx = static_cast<int>(cx - r + glintPhase * 2.0f * r);
        for (int gy = cy - r + 3; gy <= cy + r - 3; ++gy) {
            int dx = gx - cx;
            int dy = gy - cy;
            if (dx * dx + dy * dy < (r - 2) * (r - 2)) {
                fb.setPixelFast(gx, gy, shineCol);
                fb.setPixelFast(gx + 1, gy, shineCol);
            }
        }
    }

    // 3. Center Emblem
    if (tier >= 3) {
        // Gold / Platinum 5-point star in center
        drawStar(fb, cx, cy, 5, true, (tier == 4) ? 0xFFFFFFFF : 0xFFFFF59D, rimCol);
    } else if (tier == 2) {
        // Silver Laurel / Roman numeral II
        Graphics::RasterFont::drawStringCentered(fb, cx, cy - 3, "II", 0xFF37474F, 1);
    } else if (tier == 1) {
        // Bronze numeral I
        Graphics::RasterFont::drawStringCentered(fb, cx, cy - 3, "I", 0xFF3E2723, 1);
    } else {
        // Rookie dot
        fb.fillCircle(cx, cy, 3, 0xFF37474F);
    }
}

void UIComponents::drawUpgradeIcon(Graphics::Framebuffer& fb,
                                   int x, int y,
                                   Core::ProfileManager::UpgradeType type)
{
    // Draw 18x18 pixel art icons with dark background pod
    fb.fillRect(x, y, 18, 18, 0xDD0D1624);
    fb.drawRect(x, y, 18, 18, 0xFF2A3A4E);

    switch (type) {
        case Core::ProfileManager::UPGRADE_ENGINE: {
            // V8 Engine Block & Piston
            // Cylinder block
            fb.fillRect(x + 3, y + 5, 12, 9, 0xFFE0E0E0);
            fb.fillRect(x + 5, y + 3, 8, 3, 0xFFFFB300); // Valve cover
            fb.fillRect(x + 6, y + 10, 6, 5, 0xFF424242); // Crankcase
            // Piston head spark
            fb.setPixelFast(x + 8, y + 2, 0xFFFF3D00);
            fb.setPixelFast(x + 9, y + 2, 0xFFFFD54F);
            break;
        }
        case Core::ProfileManager::UPGRADE_SUSPENSION: {
            // Coil Spring & Shock Damper
            fb.fillRect(x + 8, y + 2, 2, 14, 0xFF90A4AE); // Damper shaft
            // Coils zig-zag
            fb.fillRect(x + 4, y + 4, 10, 2, 0xFFFFB300);
            fb.fillRect(x + 4, y + 8, 10, 2, 0xFFFFB300);
            fb.fillRect(x + 4, y + 12, 10, 2, 0xFFFFB300);
            // Mount rings
            fb.drawCircle(x + 9, y + 3, 2, 0xFFCFD8DC);
            fb.drawCircle(x + 9, y + 15, 2, 0xFFCFD8DC);
            break;
        }
        case Core::ProfileManager::UPGRADE_TIRES: {
            // Chunky Mud-Terrain Radial Tire Profile
            fb.drawCircle(x + 9, y + 9, 7, 0xFF212121);
            fb.fillCircle(x + 9, y + 9, 6, 0xFF424242);
            fb.fillCircle(x + 9, y + 9, 3, 0xFFB0BEC5); // Chrome wheel rim
            // Radial tire tread blocks
            fb.fillRect(x + 8, y + 1, 2, 2, 0xFF212121);
            fb.fillRect(x + 8, y + 15, 2, 2, 0xFF212121);
            fb.fillRect(x + 1, y + 8, 2, 2, 0xFF212121);
            fb.fillRect(x + 15, y + 8, 2, 2, 0xFF212121);
            break;
        }
        case Core::ProfileManager::UPGRADE_4WD: {
            // 4WD Transfer Case & Driveshafts
            // 4 Wheels
            fb.fillRect(x + 2, y + 2, 3, 5, 0xFF424242);
            fb.fillRect(x + 13, y + 2, 3, 5, 0xFF424242);
            fb.fillRect(x + 2, y + 11, 3, 5, 0xFF424242);
            fb.fillRect(x + 13, y + 11, 3, 5, 0xFF424242);
            // Driveshafts
            fb.fillRect(x + 8, y + 4, 2, 10, 0xFF00E5FF);
            fb.fillRect(x + 4, y + 4, 10, 2, 0xFF00E5FF);
            fb.fillRect(x + 4, y + 12, 10, 2, 0xFF00E5FF);
            // Center differential
            fb.fillCircle(x + 9, y + 9, 2, 0xFFFFB300);
            break;
        }
        case Core::ProfileManager::UPGRADE_BRAKES: {
            // Ventilated Brake Disc & Red Caliper
            fb.drawCircle(x + 9, y + 9, 6, 0xFFCFD8DC);
            fb.fillCircle(x + 9, y + 9, 2, 0xFF455A64);
            // Rotor drill holes
            fb.setPixelFast(x + 9, y + 5, 0xFF263238);
            fb.setPixelFast(x + 9, y + 13, 0xFF263238);
            fb.setPixelFast(x + 5, y + 9, 0xFF263238);
            // Brembo-style red racing caliper
            fb.fillRect(x + 11, y + 4, 5, 6, 0xFFFF1744);
            fb.fillRect(x + 12, y + 5, 3, 4, 0xFFFF5252);
            break;
        }
        case Core::ProfileManager::UPGRADE_TRANSMISSION: {
            // Gearbox Mesh Teeth
            fb.drawCircle(x + 7, y + 7, 4, 0xFFFFB300);
            fb.drawCircle(x + 12, y + 11, 3, 0xFF00E5FF);
            // Gear teeth
            fb.fillRect(x + 6, y + 1, 2, 2, 0xFFFFB300);
            fb.fillRect(x + 6, y + 11, 2, 2, 0xFFFFB300);
            fb.fillRect(x + 1, y + 6, 2, 2, 0xFFFFB300);
            fb.fillRect(x + 14, y + 11, 2, 2, 0xFF00E5FF);
            break;
        }
        case Core::ProfileManager::UPGRADE_CHASSIS: {
            // Lightweight Tubular Spaceframe / Rollcage
            fb.drawLine(x + 3, y + 14, x + 15, y + 14, 0xFF00E676); // Floor
            fb.drawLine(x + 4, y + 14, x + 8, y + 5, 0xFF00E676);   // A-pillar
            fb.drawLine(x + 14, y + 14, x + 12, y + 5, 0xFF00E676); // C-pillar
            fb.drawLine(x + 8, y + 5, x + 12, y + 5, 0xFF00E676);   // Roof
            fb.drawLine(x + 8, y + 5, x + 14, y + 14, 0xFF69F0AE);  // Cross brace
            break;
        }
        case Core::ProfileManager::UPGRADE_DOWNFORCE: {
            // Aerodynamic Airfoil Wing & Downforce Vector
            fb.fillRect(x + 2, y + 4, 14, 3, 0xFFE040FB); // Carbon wing blade
            fb.fillRect(x + 5, y + 7, 2, 6, 0xFF9E9E9E);  // Left upright
            fb.fillRect(x + 11, y + 7, 2, 6, 0xFF9E9E9E); // Right upright
            // Downward aero force arrow
            fb.drawLine(x + 9, y + 1, x + 9, y + 3, 0xFF00E5FF);
            fb.setPixelFast(x + 8, y + 2, 0xFF00E5FF);
            fb.setPixelFast(x + 10, y + 2, 0xFF00E5FF);
            break;
        }
        default:
            break;
    }
}

void UIComponents::drawBiomeIcon(Graphics::Framebuffer& fb,
                                 int x, int y,
                                 int stageIdx)
{
    fb.fillRect(x, y, 16, 16, 0xEE0B121C);
    fb.drawRect(x, y, 16, 16, 0xFF2A3A4E);

    switch (stageIdx) {
        case 0: // Countryside (Green Hill + Flower)
            fb.fillCircle(x + 8, y + 14, 6, 0xFF4CAF50);
            fb.fillCircle(x + 8, y + 5, 2, 0xFFFFEB3B);
            break;
        case 1: // Desert (Pyramid Dune + Sun)
            fb.fillCircle(x + 12, y + 4, 3, 0xFFFFB300);
            fb.drawLine(x + 2, y + 14, x + 8, y + 7, 0xFFFF9800);
            fb.drawLine(x + 8, y + 7, x + 14, y + 14, 0xFFF57C00);
            break;
        case 2: // Arctic (Snowflake Ice Crystal)
            fb.drawLine(x + 8, y + 2, x + 8, y + 13, 0xFF80DEEA);
            fb.drawLine(x + 3, y + 8, x + 13, y + 8, 0xFF80DEEA);
            fb.setPixelFast(x + 5, y + 5, 0xFFFFFFFF);
            fb.setPixelFast(x + 11, y + 5, 0xFFFFFFFF);
            fb.setPixelFast(x + 5, y + 11, 0xFFFFFFFF);
            fb.setPixelFast(x + 11, y + 11, 0xFFFFFFFF);
            break;
        case 3: // Mountain (Stone Escarpment)
            fb.drawLine(x + 3, y + 14, x + 8, y + 4, 0xFF78909C);
            fb.drawLine(x + 8, y + 4, x + 14, y + 14, 0xFF546E7A);
            fb.fillRect(x + 7, y + 4, 3, 3, 0xFFECEFF1); // Snowcap
            break;
        case 4: // Moon (Crater & Earth)
            fb.fillCircle(x + 8, y + 8, 6, 0xFFB0BEC5);
            fb.drawCircle(x + 8, y + 8, 6, 0xFF78909C);
            fb.fillCircle(x + 6, y + 6, 1, 0xFF546E7A); // Crater 1
            fb.fillCircle(x + 10, y + 9, 2, 0xFF546E7A); // Crater 2
            break;
        case 5: // Volcano (Caldera & Lava)
            fb.drawLine(x + 2, y + 14, x + 6, y + 6, 0xFF3E2723);
            fb.drawLine(x + 14, y + 14, x + 10, y + 6, 0xFF3E2723);
            fb.fillRect(x + 6, y + 6, 4, 3, 0xFFFF3D00); // Lava pool
            fb.setPixelFast(x + 7, y + 3, 0xFFFFEB3B);   // Spark
            fb.setPixelFast(x + 8, y + 2, 0xFFFF5722);
            break;
        case 6: // Neon (Cyber Grid)
            fb.drawLine(x + 2, y + 13, x + 14, y + 13, 0xFF00E5FF);
            fb.drawLine(x + 4, y + 8, x + 12, y + 8, 0xFFFF007F);
            fb.drawLine(x + 8, y + 3, x + 8, y + 13, 0xFF7928CA);
            fb.setPixelFast(x + 8, y + 4, 0xFF00E5FF);
            break;
        case 7: // Super Countryside (Double Giant Peaks)
            fb.drawLine(x + 2, y + 14, x + 6, y + 5, 0xFF00E676);
            fb.drawLine(x + 6, y + 5, x + 10, y + 10, 0xFF00E676);
            fb.drawLine(x + 10, y + 10, x + 13, y + 3, 0xFF00C853);
            fb.drawLine(x + 13, y + 3, x + 15, y + 14, 0xFF00C853);
            fb.setPixelFast(x + 13, y + 2, 0xFFFFD600); // Crown star
            break;
        case 8: // Changing Seasons (4-quadrant tree)
            fb.fillRect(x + 3, y + 3, 5, 5, 0xFF81C784);  // Spring
            fb.fillRect(x + 9, y + 3, 5, 5, 0xFFFFD54F);  // Summer
            fb.fillRect(x + 3, y + 9, 5, 5, 0xFFFF7043);  // Autumn
            fb.fillRect(x + 9, y + 9, 5, 5, 0xFFFFFFFF);  // Winter
            break;
        default:
            break;
    }
}

void UIComponents::drawCheckeredFlag(Graphics::Framebuffer& fb, int x, int y, int size) {
    // Flag pole
    fb.fillRect(x, y, 2, size + 4, 0xFFECEFF1);
    // 8x6 Checkerboard
    int w = size;
    int h = (size * 3) / 4;
    int checkSize = 2;
    for (int cy = 0; cy < h; cy += checkSize) {
        for (int cx = 0; cx < w; cx += checkSize) {
            bool black = ((cx / checkSize) + (cy / checkSize)) % 2 == 0;
            fb.fillRect(x + 2 + cx, y + cy, checkSize, checkSize, black ? 0xFF05080E : 0xFFFFFFFF);
        }
    }
}

void UIComponents::drawFuelPumpIcon(Graphics::Framebuffer& fb, int x, int y, uint32_t color) {
    // Fuel pump body
    fb.fillRect(x + 2, y + 2, 7, 10, color);
    // Glass meter readout
    fb.fillRect(x + 4, y + 4, 3, 2, 0xFF102030);
    // Dispenser hose
    fb.fillRect(x + 9, y + 5, 2, 5, 0xFF424242);
    fb.fillRect(x + 11, y + 3, 2, 5, color);
    fb.fillRect(x + 10, y + 3, 2, 2, 0xFF212121); // Nozzle
    // Pump base
    fb.fillRect(x + 1, y + 12, 9, 2, Theme::darken(color, 40));
}

} // namespace UI
