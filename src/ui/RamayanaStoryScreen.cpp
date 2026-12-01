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

namespace {
float smoothstep01(float x) {
    float t = std::clamp(x, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

QColor lerpCol(const QColor& a, const QColor& b, float t) {
    float u = std::clamp(t, 0.0f, 1.0f);
    return QColor(
        static_cast<int>(a.red() + (b.red() - a.red()) * u),
        static_cast<int>(a.green() + (b.green() - a.green()) * u),
        static_cast<int>(a.blue() + (b.blue() - a.blue()) * u),
        static_cast<int>(a.alpha() + (b.alpha() - a.alpha()) * u)
    );
}
} // namespace

RamayanaStoryScreen::RamayanaStoryScreen()
    : m_btnLaunch(0, 0, 260, 40, "START LANKA RESCUE >", 0xFFE65100)
    , m_btnBack(24, 14, 128, 36, "< MENU [ESC]", 0xFF37474F)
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
    m_btnBack.setPosition(24, 14);
    m_btnLaunch.setPosition(width - 284, height - 54);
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
    // 3 Cinematic Acts (each 3.8s, total 11.4s)
    const int act = (m_elapsed < 3.8f) ? 0 : ((m_elapsed < 7.6f) ? 1 : 2);
    const float actStart = act * 3.8f;
    const float localT = std::clamp((m_elapsed - actStart) / 3.8f, 0.0f, 1.0f);
    const float fadeIn = smoothstep01((m_elapsed - actStart) / 0.45f);
    const float fadeOut = smoothstep01((actStart + 3.8f - m_elapsed) / 0.35f);
    const float sceneAlpha = std::min(fadeIn, fadeOut);
    const float W = static_cast<float>(m_width);
    const float H = static_cast<float>(m_height);

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        // Smoothly blended celestial sky per act
        QLinearGradient sky(0, 0, 0, H);
        if (act == 0) {
            // Act I: Stormy crimson twilight over Panchavati Forest
            sky.setColorAt(0.0, QColor(12, 8, 28));
            sky.setColorAt(0.48, QColor(74, 16, 32));
            sky.setColorAt(0.85, QColor(168, 52, 18));
            sky.setColorAt(1.0, QColor(18, 12, 18));
        } else if (act == 1) {
            // Act II: Moonlight over the Southern Ocean & Rama Setu
            sky.setColorAt(0.0, QColor(6, 14, 38));
            sky.setColorAt(0.52, QColor(18, 48, 86));
            sky.setColorAt(0.82, QColor(36, 98, 128));
            sky.setColorAt(1.0, QColor(12, 24, 48));
        } else {
            // Act III: Fiery Dawn & Golden Citadel of Lanka
            sky.setColorAt(0.0, QColor(24, 10, 40));
            sky.setColorAt(0.45, QColor(148, 36, 18));
            sky.setColorAt(0.78, QColor(244, 142, 28));
            sky.setColorAt(1.0, QColor(255, 210, 72));
        }
        p.fillRect(0, 0, m_width, m_height, sky);

        // Twinkling celestial starfield in upper canopy
        for (int i = 0; i < 42; ++i) {
            qreal sx = std::fmod(i * 97.3 + m_elapsed * 4.0, W);
            qreal sy = H * (0.08 + 0.34 * std::fmod(i * 0.37, 1.0));
            qreal tw = 0.35 + 0.65 * std::abs(std::sin(m_elapsed * 2.2 + i * 1.3));
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 248, 220, static_cast<int>(150 * tw * sceneAlpha)));
            qreal sr = (i % 4 == 0) ? 2.1 : 1.2;
            p.drawEllipse(QPointF(sx, sy), sr, sr);
        }

        // Distant parallax mountain silhouettes
        QPainterPath backMtn;
        backMtn.moveTo(0, H);
        for (int x = 0; x <= m_width; x += 18) {
            qreal wx = x + m_elapsed * 14.0;
            qreal my = H * 0.60 - std::sin(wx * 0.008) * 38.0 - std::cos(wx * 0.021) * 18.0;
            backMtn.lineTo(x, my);
        }
        backMtn.lineTo(W, H);
        backMtn.closeSubpath();
        p.fillPath(backMtn, act == 1 ? QColor(14, 34, 58, 175) : QColor(24, 12, 22, 185));

        if (act == 0) {
            // ACT I: Abduction in Pushpaka Vimana + Jatayu interception + lightning flash
            float boltCycle = std::fmod(m_elapsed, 1.35f);
            if (boltCycle < 0.14f) {
                p.fillRect(0, 0, m_width, m_height, QColor(255, 220, 180, 32));
                p.setPen(QPen(QColor(255, 245, 200, 210), 2.4));
                qreal lx = W * 0.68;
                p.drawLine(QPointF(lx, H * 0.08), QPointF(lx - 18, H * 0.24));
                p.drawLine(QPointF(lx - 18, H * 0.24), QPointF(lx + 10, H * 0.36));
                p.drawLine(QPointF(lx + 10, H * 0.36), QPointF(lx - 8, H * 0.50));
            }

            // Panchavati Forest canopy silhouettes on left cliff (organic multi-tier crowns)
            p.setPen(Qt::NoPen);
            for (int t = 0; t < 11; ++t) {
                qreal tx = W * (0.04 + t * 0.056) - m_elapsed * 6.0;
                qreal th = 64.0 + (t % 3) * 24.0;
                qreal baseY = H * 0.72;
                p.setBrush(QColor(14, 24, 18, 240));
                p.drawRect(QRectF(tx - 3.5, baseY - th * 0.55, 7.0, th * 0.55));
                p.drawEllipse(QPointF(tx - 12, baseY - th * 0.55), 18, 14);
                p.drawEllipse(QPointF(tx + 12, baseY - th * 0.55), 17, 13);
                p.drawEllipse(QPointF(tx, baseY - th * 0.78), 22, 18);
            }

            // Pushpaka Vimana sweeping smoothly with eased arc
            float ease = smoothstep01(localT);
            qreal shipX = W * (0.14 + ease * 0.66);
            qreal shipY = H * (0.37 - ease * 0.10) + std::sin(m_elapsed * 3.8) * 7.0;

            // Radiant golden aura behind Pushpaka Vimana
            QRadialGradient aura(shipX, shipY - 8.0, 108.0);
            aura.setColorAt(0.0, QColor(255, 220, 82, static_cast<int>(195 * sceneAlpha)));
            aura.setColorAt(0.55, QColor(255, 110, 20, static_cast<int>(85 * sceneAlpha)));
            aura.setColorAt(1.0, QColor(255, 40, 0, 0));
            p.fillRect(0, 0, m_width, m_height, aura);

            // Fluttering crimson royal banner + stardust Choodamani trail dropped by Sita
            QPainterPath ribbon;
            ribbon.moveTo(shipX - 48, shipY - 12);
            for (int k = 1; k <= 8; ++k) {
                qreal rx = shipX - 48 - k * 14.0;
                qreal ry = shipY - 10 + std::sin(m_elapsed * 12.0 + k * 0.9) * (3.5 + k * 0.8);
                ribbon.lineTo(rx, ry);
            }
            p.setPen(QPen(QColor(239, 68, 68, 220), 4.0, Qt::SolidLine, Qt::RoundCap));
            p.drawPath(ribbon);

            for (int g = 0; g < 6; ++g) {
                qreal gx = shipX - 10 - g * 18.0;
                qreal gy = shipY + 20.0 + g * 18.0 + std::sin(m_elapsed * 6.0 + g) * 4.0;
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(255, 232, 115, 200 - g * 28));
                p.drawEllipse(QPointF(gx, gy), 3.8 - g * 0.4, 3.8 - g * 0.4);
            }

            // Sculpted Pushpaka Vimana hull + open colonnade pavilion + Ravan & Sita silhouettes
            p.setPen(QPen(QColor(255, 240, 155), 1.8));
            QLinearGradient hullGrad(shipX, shipY - 52, shipX, shipY + 18);
            hullGrad.setColorAt(0.0, QColor(255, 224, 86));
            hullGrad.setColorAt(1.0, QColor(180, 96, 12));
            p.setBrush(hullGrad);
            QPolygonF hull;
            hull << QPointF(shipX - 62, shipY + 2) << QPointF(shipX - 42, shipY + 17)
                 << QPointF(shipX + 44, shipY + 17) << QPointF(shipX + 68, shipY - 4)
                 << QPointF(shipX + 48, shipY - 10) << QPointF(shipX - 48, shipY - 10);
            p.drawPolygon(hull);

            // Illuminated pavilion backdrop + pillars
            p.setBrush(QColor(72, 22, 24, 210));
            p.drawRect(QRectF(shipX - 30, shipY - 32, 60, 22));
            // Ravan crowned silhouette (left) & Sita silhouette (right) inside chariot
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(24, 12, 28));
            p.drawRoundedRect(QRectF(shipX - 22, shipY - 24, 14, 14), 3, 3);
            p.drawEllipse(QPointF(shipX - 15, shipY - 26), 4.5, 4.5);
            p.setBrush(QColor(255, 210, 60)); // Ravan crown crest
            p.drawPolygon(QPolygonF() << QPointF(shipX - 21, shipY - 29) << QPointF(shipX - 15, shipY - 35) << QPointF(shipX - 9, shipY - 29));
            p.setBrush(QColor(255, 168, 76)); // Sita draped silhouette
            p.drawRoundedRect(QRectF(shipX + 8, shipY - 23, 10, 13), 3, 3);
            p.drawEllipse(QPointF(shipX + 13, shipY - 25), 3.8, 3.8);

            // Ornamental lotus spire roof
            p.setPen(QPen(QColor(255, 240, 155), 1.8));
            p.setBrush(hullGrad);
            p.drawRect(QRectF(shipX - 32, shipY - 33, 4, 23));
            p.drawRect(QRectF(shipX + 28, shipY - 33, 4, 23));
            QPolygonF spire;
            spire << QPointF(shipX - 38, shipY - 33) << QPointF(shipX, shipY - 54) << QPointF(shipX + 38, shipY - 33);
            p.drawPolygon(spire);
            p.drawEllipse(QPointF(shipX, shipY - 57), 3.5, 3.5);

            // Heroic Eagle Jatayu swooping cleanly with animated wingbeats
            qreal jx = W * (0.86 - ease * 0.46);
            qreal jy = H * (0.20 + ease * 0.14);
            qreal flap = std::sin(m_elapsed * 16.0) * 18.0;
            p.setPen(QPen(QColor(255, 198, 70), 3.0, Qt::SolidLine, Qt::RoundCap));
            QPainterPath jWings;
            jWings.moveTo(jx - 32, jy - flap);
            jWings.quadTo(jx - 12, jy - 16, jx, jy);
            jWings.quadTo(jx + 14, jy - 16, jx + 34, jy - flap * 0.9);
            p.drawPath(jWings);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(245, 158, 11));
            p.drawEllipse(QPointF(jx, jy + 2), 9, 5);
        } else if (act == 1) {
            // ACT II: True Transparent-Cutout Crescent Moon & Rama Setu Bridge Construction
            QRadialGradient moonAura(W * 0.52, H * 0.24, 115.0);
            moonAura.setColorAt(0.0, QColor(225, 244, 255, 195));
            moonAura.setColorAt(0.45, QColor(90, 175, 240, 75));
            moonAura.setColorAt(1.0, QColor(20, 60, 120, 0));
            p.fillRect(0, 0, m_width, m_height, moonAura);
            QPainterPath fullMoon;
            fullMoon.addEllipse(QPointF(W * 0.52, H * 0.24), 28, 28);
            QPainterPath cutMoon;
            cutMoon.addEllipse(QPointF(W * 0.52 + 11, H * 0.24 - 6), 24, 24);
            QPainterPath crescent = fullMoon.subtracted(cutMoon);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(246, 252, 255));
            p.drawPath(crescent);

            // Distant glowing citadel silhouette on island horizon
            qreal lx = W * 0.86;
            qreal ly = H * 0.64;
            p.setBrush(QColor(255, 190, 42, 190));
            p.drawRect(QRectF(lx - 44, ly - 38, 88, 38));
            p.drawRect(QRectF(lx - 32, ly - 54, 18, 16));
            p.drawRect(QRectF(lx + 14, ly - 54, 18, 16));
            p.drawPolygon(QPolygonF() << QPointF(lx - 20, ly - 38) << QPointF(lx, ly - 78) << QPointF(lx + 20, ly - 38));

            // Floating consecrated Setu stones snapping smoothly into the bridge span
            const int totalStones = 16;
            const qreal startX = W * 0.10;
            const qreal endX = W * 0.82;
            const qreal bridgeY = H * 0.68;
            for (int s = 0; s < totalStones; ++s) {
                float appearT = smoothstep01((localT * 1.15f - s * 0.055f) / 0.14f);
                if (appearT <= 0.01f) continue;
                qreal bx = startX + (endX - startX) * (static_cast<qreal>(s) / (totalStones - 1));
                qreal dropOffset = (1.0 - appearT) * 58.0;
                qreal archLift = std::sin(static_cast<qreal>(s) / (totalStones - 1) * 3.14159) * 18.0;
                qreal by = bridgeY - archLift - dropOffset;
                QColor stoneCol = lerpCol(QColor(148, 163, 184), QColor(255, 210, 92), appearT * 0.55f);
                p.setBrush(stoneCol);
                p.setPen(QPen(QColor(255, 236, 150, static_cast<int>(210 * appearT)), 1.4));
                p.drawRoundedRect(QRectF(bx - 16, by - 9, 32, 18), 5, 5);
                if (appearT > 0.75f && appearT < 0.99f) {
                    p.setBrush(Qt::NoBrush);
                    p.setPen(QPen(QColor(125, 211, 252, 180), 1.6));
                    p.drawEllipse(QPointF(bx, bridgeY - archLift + 10), 22.0 * appearT, 6.0);
                }
            }
        } else {
            // ACT III: Grand Golden Lanka Citadel & Shri Rama's Kodanda Comet Arrow
            qreal citX = W * 0.78;
            qreal citY = H * 0.65;

            QRadialGradient citGlow(citX, citY - 58, 145);
            citGlow.setColorAt(0.0, QColor(255, 210, 65, 195));
            citGlow.setColorAt(0.6, QColor(255, 95, 15, 70));
            citGlow.setColorAt(1.0, QColor(255, 60, 0, 0));
            p.fillRect(0, 0, m_width, m_height, citGlow);

            // Multi-tiered Golden Temple Citadel (Gopuram Spires + Ramparts + Gatehouse)
            QLinearGradient goldGrad(citX, citY - 132, citX, citY);
            goldGrad.setColorAt(0.0, QColor(255, 244, 138));
            goldGrad.setColorAt(1.0, QColor(217, 119, 6));
            p.setBrush(goldGrad);
            p.setPen(QPen(QColor(255, 251, 210), 1.6));
            p.drawRect(QRectF(citX - 84, citY - 50, 168, 54));
            // Fortress battlement crenels
            for (int c = -78; c <= 66; c += 22) {
                p.drawRect(QRectF(citX + c, citY - 58, 12, 8));
            }
            p.drawRect(QRectF(citX - 66, citY - 92, 30, 42));
            p.drawRect(QRectF(citX + 36, citY - 92, 30, 42));
            p.drawRect(QRectF(citX - 26, citY - 118, 52, 68));

            // Glowing Palace Archway & Windows
            p.setBrush(QColor(255, 120, 18, 225));
            p.drawChord(QRectF(citX - 18, citY - 34, 36, 48), 0, 180 * 16);
            p.drawRect(QRectF(citX - 55, citY - 78, 8, 14));
            p.drawRect(QPointF(citX + 47, citY - 78).x(), citY - 78, 8, 14);
            p.drawRect(QRectF(citX - 6, citY - 96, 12, 18));

            p.setBrush(goldGrad);
            auto drawSpire = [&](qreal sx, qreal sy, qreal sw, qreal sh) {
                QPainterPath sp;
                sp.moveTo(sx - sw * 0.5, sy);
                sp.quadTo(sx - sw * 0.2, sy - sh * 0.55, sx, sy - sh);
                sp.quadTo(sx + sw * 0.2, sy - sh * 0.55, sx + sw * 0.5, sy);
                sp.closeSubpath();
                p.drawPath(sp);
                p.drawEllipse(QPointF(sx, sy - sh - 4), 4.2, 4.2);
            };
            drawSpire(citX - 51, citY - 92, 34, 38);
            drawSpire(citX + 51, citY - 92, 34, 38);
            drawSpire(citX, citY - 118, 58, 56);

            // Luminous Kodanda Bow on Left Promontory + Supersonic Golden Arrow Release
            qreal bowX = W * 0.18;
            qreal bowY = H * 0.45;
            float drawPhase = std::min(1.0f, localT / 0.45f);
            float flightPhase = std::max(0.0f, (localT - 0.45f) / 0.55f);

            QRadialGradient bowAura(bowX, bowY, 110);
            bowAura.setColorAt(0.0, QColor(255, 245, 160, 215));
            bowAura.setColorAt(0.55, QColor(56, 189, 248, 85));
            bowAura.setColorAt(1.0, QColor(255, 140, 0, 0));
            p.fillRect(0, 0, m_width, m_height, bowAura);

            // Regal Shri Rama Heroic Archer Silhouette (crown knot, billowing shawl, quiver, drawn stance)
            p.setBrush(QColor(22, 14, 28));
            p.setPen(Qt::NoPen);
            // Head + royal jatamukuta crown knot
            p.drawEllipse(QPointF(bowX - 18, bowY - 27), 9.5, 9.5);
            p.drawEllipse(QPointF(bowX - 20, bowY - 37), 5.5, 5.5);
            // Quiver on back
            p.save();
            p.translate(bowX - 28, bowY - 10);
            p.rotate(-22.0);
            p.drawRoundedRect(QRectF(-4, -18, 7, 24), 2, 2);
            p.restore();
            // Leaning chest & legs stance
            QPolygonF torso;
            torso << QPointF(bowX - 30, bowY + 38) << QPointF(bowX - 24, bowY - 17)
                  << QPointF(bowX - 11, bowY - 17) << QPointF(bowX - 4, bowY + 38);
            p.drawPolygon(torso);
            // Fluttering royal cape shawl behind Shri Rama
            QPainterPath shawl;
            shawl.moveTo(bowX - 22, bowY - 12);
            shawl.quadTo(bowX - 48, bowY - 4 + std::sin(m_elapsed * 9.0) * 6.0,
                         bowX - 66, bowY + 14 + std::cos(m_elapsed * 8.0) * 5.0);
            shawl.lineTo(bowX - 26, bowY + 14);
            shawl.closeSubpath();
            p.setBrush(QColor(217, 119, 6, 210));
            p.drawPath(shawl);
            // Extended bow arm
            p.setPen(QPen(QColor(22, 14, 28), 5.0, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(bowX - 14, bowY - 10), QPointF(bowX + 12, bowY - 4));

            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor(255, 224, 92), 4.2, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(QRectF(bowX - 28, bowY - 56, 68, 112), -68 * 16, 136 * 16);

            // Bowstring flexing cleanly before arrow launch
            qreal pull = (flightPhase <= 0.0f) ? (18.0 * smoothstep01(drawPhase)) : 0.0;
            p.setPen(QPen(QColor(224, 242, 254, 220), 1.6));
            p.drawLine(QPointF(bowX - 2, bowY - 50), QPointF(bowX - 2 - pull, bowY));
            p.drawLine(QPointF(bowX - 2 - pull, bowY), QPointF(bowX - 2, bowY + 50));

            qreal ax = (flightPhase <= 0.0f)
                           ? (bowX + 18 - pull)
                           : (bowX + 18 + smoothstep01(flightPhase) * (citX - bowX - 38));
            qreal ay = bowY - std::sin(flightPhase * 3.14159f) * 26.0;
            p.setPen(QPen(QColor(125, 211, 252, 230), 3.2));
            p.drawLine(QPointF(ax - 38, ay), QPointF(ax + 12, ay));
            p.setPen(QPen(QColor(255, 245, 160), 2.2));
            p.drawLine(QPointF(ax - 18, ay), QPointF(ax + 16, ay));
        }

        // Layered Ocean Waves & Shore Foregrounds
        QPainterPath wavesBack;
        wavesBack.moveTo(0, H);
        for (int x = 0; x <= m_width; x += 14) {
            qreal y = H * 0.71 + std::sin(x * 0.025 + m_elapsed * 2.8) * 6.5;
            wavesBack.lineTo(x, y);
        }
        wavesBack.lineTo(W, H);
        wavesBack.closeSubpath();
        p.fillPath(wavesBack, (act == 1) ? QColor(18, 56, 98, 220) : QColor(14, 22, 46, 225));

        QPainterPath wavesFront;
        wavesFront.moveTo(0, H);
        for (int x = 0; x <= m_width; x += 12) {
            qreal y = H * 0.76 + std::sin(x * 0.036 - m_elapsed * 4.2) * 5.0;
            wavesFront.lineTo(x, y);
        }
        wavesFront.lineTo(W, H);
        wavesFront.closeSubpath();
        p.fillPath(wavesFront, (act == 1) ? QColor(10, 38, 72, 245) : QColor(9, 14, 28, 245));

        // Theatrical Cinemascope Letterbox Bands & Progress Bar
        p.fillRect(0, 0, m_width, 54, QColor(6, 8, 16, 225));
        p.fillRect(0, m_height - 64, m_width, 64, QColor(6, 8, 16, 235));
        p.setPen(QPen(QColor(255, 198, 70, 140), 1.5));
        p.drawLine(0, 54, m_width, 54);
        p.drawLine(0, m_height - 64, m_width, m_height - 64);

        // Timeline scrubber bar
        qreal barW = W - 340.0;
        if (barW > 120.0) {
            qreal pct = std::clamp(m_elapsed / DURATION, 0.0f, 1.0f);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 255, 255, 35));
            p.drawRoundedRect(QRectF(28, H - 36, barW, 6), 3, 3);
            p.setBrush(QColor(255, 198, 70));
            p.drawRoundedRect(QRectF(28, H - 36, barW * pct, 6), 3, 3);
        }
    }

    // Crisp Header Title & Act Pill
    std::string actLabel = (act == 0) ? "ACT I / III  :  PANCHAVATI"
                         : ((act == 1) ? "ACT II / III :  RAMA SETU"
                                       : "ACT III / III:  GOLDEN LANKA");
    Graphics::RasterFont::drawStringCentered(fb, m_width / 2, 12, "RAMAYANA SPECIAL EVENT", Theme::GOLD, 2);
    Graphics::RasterFont::drawStringCentered(fb, m_width / 2, 34, actLabel, Theme::CYAN_UPGRADE, 1);

    // Narrative Subtitle Plaque above footer bar
    int capW = std::min(780, m_width - 48);
    int capX = (m_width - capW) / 2;
    int capY = m_height - 146;
    UIComponents::drawArcadePanel(fb, capX, capY, capW, 70, 0xEC090E18, Theme::CARD_BORDER, Theme::GOLD, 2);

    if (act == 0) {
        Graphics::RasterFont::drawStringCentered(fb, m_width / 2, capY + 12,
                                                 "RAVAN HAS ABDUCTED MATA SITA TO GOLDEN LANKA!",
                                                 Theme::GOLD, 2);
        Graphics::RasterFont::drawStringCentered(fb, m_width / 2, capY + 40,
                                                 "THE PUSHPAKA VIMANA FLEES ACROSS STORMY SKIES AS JATAYU RISES IN PURSUIT.",
                                                 Theme::TEXT_WHITE, 1);
    } else if (act == 1) {
        Graphics::RasterFont::drawStringCentered(fb, m_width / 2, capY + 12,
                                                 "FORGE THE PATH ACROSS RAMA SETU!",
                                                 Theme::CYAN_UPGRADE, 2);
        Graphics::RasterFont::drawStringCentered(fb, m_width / 2, capY + 40,
                                                 "CONSECRATED BOULDERS BRIDGE THE RAGING OCEAN TOWARD THE GOLDEN CITADEL.",
                                                 Theme::TEXT_WHITE, 1);
    } else {
        Graphics::RasterFont::drawStringCentered(fb, m_width / 2, capY + 12,
                                                 "TRACK: LANKA (FOREST -> SANDS -> SETU -> LAVA -> CITADEL)",
                                                 Theme::GOLD, 2);
        Graphics::RasterFont::drawStringCentered(fb, m_width / 2, capY + 40,
                                                 "CONQUER 2000m TO LIBERATE MATA SITA AND CLAIM VICTORY!",
                                                 Theme::GREEN_GAS, 1);
    }

    m_btnBack.render(fb, 1);
    m_btnLaunch.render(fb, 1);
}

} // namespace UI
