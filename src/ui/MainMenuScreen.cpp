#include "MainMenuScreen.h"
#include "AccountManager.h"
#include "LocalizationManager.h"
#include "RasterFont.h"
#include "UITheme.h"
#include "UIComponents.h"
#include "Sprite.h"
#include "VehicleConfig.h"
#include <cmath>
#include <string>
#include <algorithm>
#include <QPainter>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QPainterPath>
#include <QPen>
#include <QFont>
#include <QFontMetrics>

namespace UI {

namespace {

QFont makeArcadeFont(int pixelSize, bool bold = true, bool italic = false) {
    QFont f("DejaVu Sans");
    f.setStyleHint(QFont::SansSerif);
    f.setPixelSize(pixelSize);
    f.setBold(bold);
    f.setItalic(italic);
    return f;
}

QPainterPath makeChamferedRect(const QRectF& r, qreal c) {
    QPainterPath path;
    path.moveTo(r.left() + c, r.top());
    path.lineTo(r.right() - c, r.top());
    path.lineTo(r.right(), r.top() + c);
    path.lineTo(r.right(), r.bottom() - c);
    path.lineTo(r.right() - c, r.bottom());
    path.lineTo(r.left() + c, r.bottom());
    path.lineTo(r.left(), r.bottom() - c);
    path.lineTo(r.left(), r.top() + c);
    path.closeSubpath();
    return path;
}

void drawVectorCheckeredFlag(QPainter& p, qreal x, qreal y, qreal w, qreal h, bool waveRight = true) {
    p.save();
    p.setPen(QPen(QColor(220, 232, 245), 1.6, Qt::SolidLine, Qt::RoundCap));
    if (waveRight) {
        p.drawLine(QPointF(x, y), QPointF(x - 2.0, y + h + 4.0));
    } else {
        p.drawLine(QPointF(x + w, y), QPointF(x + w + 2.0, y + h + 4.0));
    }

    const int cols = 4;
    const int rows = 3;
    const qreal cw = w / cols;
    const qreal ch = h / rows;
    p.setPen(Qt::NoPen);
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            bool isWhite = ((r + c) % 2 == 0);
            qreal wave = std::sin((c / static_cast<qreal>(cols)) * 3.14159) * 1.4;
            qreal slant = (waveRight ? -0.18 : 0.18) * r * ch;
            QPolygonF cell;
            qreal x0 = x + c * cw + slant;
            qreal y0 = y + r * ch + wave;
            cell << QPointF(x0, y0)
                 << QPointF(x0 + cw + 0.3, y0)
                 << QPointF(x0 + cw + 0.3 + (waveRight ? -0.18 : 0.18) * ch, y0 + ch + 0.3)
                 << QPointF(x0 + (waveRight ? -0.18 : 0.18) * ch, y0 + ch + 0.3);
            p.setBrush(isWhite ? QColor(245, 248, 252) : QColor(18, 24, 34));
            p.drawPolygon(cell);
        }
    }
    p.restore();
}

void drawSlantedStatBar(QPainter& p, qreal x, qreal y, qreal w, qreal h,
                        int level, int maxLevel, const QColor& activeTop, const QColor& activeBot) {
    const int segs = 7;
    const qreal gap = 2.5;
    const qreal slant = 3.2;
    const qreal segW = (w - slant - (segs - 1) * gap) / segs;
    int filled = 0;
    if (level > 0 && maxLevel > 0) {
        filled = std::clamp(static_cast<int>(std::round(static_cast<float>(level) * segs / static_cast<float>(maxLevel))), 1, segs);
    }

    for (int i = 0; i < segs; ++i) {
        qreal sx = x + i * (segW + gap);
        QPolygonF quad;
        quad << QPointF(sx + slant, y)
             << QPointF(sx + slant + segW, y)
             << QPointF(sx + segW, y + h)
             << QPointF(sx, y + h);

        if (i < filled) {
            QLinearGradient g(sx, y, sx, y + h);
            g.setColorAt(0.0, activeTop);
            g.setColorAt(1.0, activeBot);
            p.setBrush(g);
            p.setPen(QPen(activeTop.lighter(130), 0.7));
            p.drawPolygon(quad);
        } else {
            p.setBrush(QColor(38, 50, 66, 220));
            p.setPen(QPen(QColor(68, 86, 108, 160), 0.7));
            p.drawPolygon(quad);
        }
    }
}

} // namespace

MainMenuScreen::MainMenuScreen()
    : m_width(Theme::VIRTUAL_WIDTH)
    , m_height(Theme::VIRTUAL_HEIGHT)
    , m_animTime(0.0f)
    , m_btnStart(540, 95, 340, 40, "RACE", Theme::GREEN_GAS)
    , m_btnMultiplayer(540, 140, 340, 40, "LOCAL 2P RACE", 0xFFFF5722)
    , m_btnOnline(540, 185, 340, 40, "ONLINE MULTIPLAYER", 0xFF00BCD4)
    , m_btnGrandPrix(540, 230, 340, 40, "GRAND PRIX CHALLENGE", Theme::GOLD)
    , m_btnGarage(540, 230, 340, 38, "GARAGE & TUNING", 0xFFFFB300)
    , m_btnStages(540, 273, 340, 38, "STAGE SELECT", Theme::CYAN_UPGRADE)
    , m_btnAccount(540, 316, 340, 38, "RACER PROFILE & LEVEL", 0xFF7C4DFF)
    , m_btnAchievements(540, 359, 340, 38, "ACHIEVEMENTS", 0xFF00E5FF)
    , m_btnEvaluator(540, 402, 340, 38, "VIP EVALUATOR MODE", 0xFF00B0FF)
    , m_btnQuit(540, 445, 340, 34, "QUIT GAME", 0xFF2A3A4E)
    , m_btnMore(540, 402, 340, 38, "MORE OPTIONS >", 0xFF7C4DFF)
{
    m_btnStart.setKeyHint("ENTER");
    m_btnMultiplayer.setKeyHint("M");
    m_btnOnline.setKeyHint("N");
    m_btnGrandPrix.setKeyHint("C");
    m_btnGarage.setKeyHint("G");
    m_btnStages.setKeyHint("S");
    m_btnAccount.setKeyHint("P");
    m_btnAchievements.setKeyHint("A");
    m_btnEvaluator.setKeyHint("E");
    m_btnQuit.setKeyHint("ESC");
    setDimensions(m_width, m_height);
}

void MainMenuScreen::setDimensions(int width, int height) {
    m_width = width;
    m_height = height;

    const bool compact = (width <= 760);
    if (compact) {
        const int panelX = std::max(330, width - 368);
        const int panelW = width - panelX - 12;
        const int halfW = (panelW - 7) / 2;
        const auto hide = [](RetroButton& b) {
            b.setPosition(-1000, -1000);
            b.setSize(10, 10);
        };

        if (m_mobilePage == 0) {
            hide(m_btnAccount);
            hide(m_btnAchievements);
            hide(m_btnGrandPrix);
            hide(m_btnEvaluator);

            m_btnStart.setPosition(panelX, 58);
            m_btnStart.setSize(panelW, 42);

            m_btnMultiplayer.setPosition(panelX, 108);
            m_btnMultiplayer.setSize(halfW, 38);
            m_btnOnline.setPosition(panelX + halfW + 7, 108);
            m_btnOnline.setSize(halfW, 38);

            m_btnGarage.setPosition(panelX, 153);
            m_btnGarage.setSize(halfW, 38);
            m_btnStages.setPosition(panelX + halfW + 7, 153);
            m_btnStages.setSize(halfW, 38);

            m_btnMore.setPosition(panelX, 198);
            m_btnMore.setSize(halfW, 38);
            m_btnQuit.setPosition(panelX + halfW + 7, 198);
            m_btnQuit.setSize(halfW, 38);
        } else {
            hide(m_btnStart);
            hide(m_btnMultiplayer);
            hide(m_btnOnline);
            hide(m_btnGarage);
            hide(m_btnStages);
            hide(m_btnQuit);

            m_btnAccount.setPosition(panelX, 58);
            m_btnAccount.setSize(panelW, 40);
            m_btnAchievements.setPosition(panelX, 106);
            m_btnAchievements.setSize(panelW, 40);
            m_btnGrandPrix.setPosition(panelX, 154);
            m_btnGrandPrix.setSize(panelW, 40);
            m_btnEvaluator.setPosition(panelX, 202);
            m_btnEvaluator.setSize(panelW, 40);
            m_btnMore.setPosition(panelX, 250);
            m_btnMore.setSize(panelW, 36);
        }

        m_btnMore.setText(m_mobilePage == 0 ? "MORE OPTIONS >" : "< BACK");
        m_btnMore.setBaseColor(m_mobilePage == 0 ? 0xFF7C4DFF : 0xFF37474F);
        const char* hints[] = {"", "", "", "", "", "", "", "", "", "", ""};
        m_btnStart.setKeyHint(hints[0]);
        m_btnMultiplayer.setKeyHint(hints[1]);
        m_btnOnline.setKeyHint(hints[2]);
        m_btnGrandPrix.setKeyHint(hints[3]);
        m_btnGarage.setKeyHint(hints[4]);
        m_btnStages.setKeyHint(hints[5]);
        m_btnAccount.setKeyHint(hints[6]);
        m_btnAchievements.setKeyHint(hints[7]);
        m_btnEvaluator.setKeyHint(hints[8]);
        m_btnQuit.setKeyHint(hints[9]);
        m_btnMore.setKeyHint(hints[10]);
        return;
    }

    const bool hiRes = (width >= 1200 && height >= 700);
    int btnW = hiRes ? 430 : 330;
    int btnX = width - btnW - (hiRes ? 30 : 24);
    int startY = hiRes ? 112 : 84;
    int btnH = hiRes ? 39 : 31;
    int gap = hiRes ? 41 : 33;

    m_btnStart.setPosition(btnX, startY);
    m_btnStart.setSize(btnW, btnH);

    m_btnMultiplayer.setPosition(btnX, startY + gap);
    m_btnMultiplayer.setSize(btnW, btnH);

    m_btnOnline.setPosition(btnX, startY + gap * 2);
    m_btnOnline.setSize(btnW, btnH);

    m_btnGrandPrix.setPosition(btnX, startY + gap * 3);
    m_btnGrandPrix.setSize(btnW, btnH);

    m_btnGarage.setPosition(btnX, startY + gap * 4);
    m_btnGarage.setSize(btnW, btnH);

    m_btnStages.setPosition(btnX, startY + gap * 5);
    m_btnStages.setSize(btnW, btnH);

    m_btnAccount.setPosition(btnX, startY + gap * 6);
    m_btnAccount.setSize(btnW, btnH);

    m_btnAchievements.setPosition(btnX, startY + gap * 7);
    m_btnAchievements.setSize(btnW, btnH);

    m_btnEvaluator.setPosition(btnX, startY + gap * 8);
    m_btnEvaluator.setSize(btnW, btnH);

    m_btnQuit.setPosition(btnX, startY + gap * 9);
    m_btnQuit.setSize(btnW, btnH);

    m_btnMore.setPosition(-1000, -1000);
    m_btnMore.setSize(10, 10);
    m_btnStart.setKeyHint("ENTER");
    m_btnMultiplayer.setKeyHint("M");
    m_btnOnline.setKeyHint("N");
    m_btnGrandPrix.setKeyHint("C");
    m_btnGarage.setKeyHint("G");
    m_btnStages.setKeyHint("S");
    m_btnAccount.setKeyHint("P");
    m_btnAchievements.setKeyHint("A");
    m_btnEvaluator.setKeyHint("E");
    m_btnQuit.setKeyHint("ESC");
}

const RetroButton& MainMenuScreen::button(int index) const {
    switch (index) {
        case 0: return m_btnStart;
        case 1: return m_btnMultiplayer;
        case 2: return m_btnOnline;
        case 3: return m_btnGrandPrix;
        case 4: return m_btnGarage;
        case 5: return m_btnStages;
        case 6: return m_btnAccount;
        case 7: return m_btnAchievements;
        case 8: return m_btnEvaluator;
        case 9: return m_btnQuit;
        default: return m_btnMore;
    }
}

void MainMenuScreen::onMouseMove(int px, int py) {
    m_btnStart.onMouseMove(px, py);
    m_btnMultiplayer.onMouseMove(px, py);
    m_btnOnline.onMouseMove(px, py);
    m_btnGrandPrix.onMouseMove(px, py);
    m_btnGarage.onMouseMove(px, py);
    m_btnStages.onMouseMove(px, py);
    m_btnAccount.onMouseMove(px, py);
    m_btnAchievements.onMouseMove(px, py);
    m_btnEvaluator.onMouseMove(px, py);
    m_btnQuit.onMouseMove(px, py);
    m_btnMore.onMouseMove(px, py);
}

bool MainMenuScreen::onMouseDown(int px, int py) {
    if (m_btnStart.onMouseDown(px, py)) return true;
    if (m_btnMultiplayer.onMouseDown(px, py)) return true;
    if (m_btnOnline.onMouseDown(px, py)) return true;
    if (m_btnGrandPrix.onMouseDown(px, py)) return true;
    if (m_btnGarage.onMouseDown(px, py)) return true;
    if (m_btnStages.onMouseDown(px, py)) return true;
    if (m_btnAccount.onMouseDown(px, py)) return true;
    if (m_btnAchievements.onMouseDown(px, py)) return true;
    if (m_btnEvaluator.onMouseDown(px, py)) return true;
    if (m_btnQuit.onMouseDown(px, py)) return true;
    if (m_btnMore.onMouseDown(px, py)) return true;
    return false;
}

void MainMenuScreen::onMouseUp(int px, int py) {
    const bool moreClicked = compactMode() && m_btnMore.isPressed() && m_btnMore.contains(px, py);
    m_btnStart.onMouseUp(px, py);
    m_btnMultiplayer.onMouseUp(px, py);
    m_btnOnline.onMouseUp(px, py);
    m_btnGrandPrix.onMouseUp(px, py);
    m_btnGarage.onMouseUp(px, py);
    m_btnStages.onMouseUp(px, py);
    m_btnAccount.onMouseUp(px, py);
    m_btnAchievements.onMouseUp(px, py);
    m_btnEvaluator.onMouseUp(px, py);
    m_btnQuit.onMouseUp(px, py);
    m_btnMore.onMouseUp(px, py);
    if (moreClicked) {
        m_mobilePage = (m_mobilePage == 0) ? 1 : 0;
        setDimensions(m_width, m_height);
    }
}

void MainMenuScreen::update(float dt) {
    m_animTime += dt;
}

void MainMenuScreen::render(Graphics::Framebuffer& fb, int totalCoins) {
    Core::ProfileManager dummy;
    dummy.addCoins(totalCoins);
    render(fb, dummy);
}

void MainMenuScreen::renderMobile(Graphics::Framebuffer& fb, const Core::ProfileManager& profile) {
    const bool isBn = Core::LocalizationManager::instance().isBengali();
    m_btnStart.setText(isBn ? "KHELA SHURU" : "RACE");
    m_btnMultiplayer.setText(isBn ? "STHANIYA 2P" : "LOCAL 2P");
    m_btnOnline.setText(isBn ? "ANLINE LORAI" : "ONLINE");
    m_btnGrandPrix.setText(isBn ? "SERADER CHALLENGE" : "GRAND PRIX");
    m_btnGarage.setText(isBn ? "GARIR KARKHANA" : "GARAGE");
    m_btnStages.setText(isBn ? "POHTH BACHHO" : "STAGES");
    m_btnAccount.setText(isBn ? "PILOT PROFILE" : "PROFILE");
    m_btnAchievements.setText(isBn ? "SOPHOLTA" : "ACHIEVEMENTS");
    m_btnEvaluator.setText(isBn ? "PROFESSOR BABUR PASS" : "EVALUATOR");
    m_btnQuit.setText(isBn ? "BERIYE JAWA" : "QUIT");
    m_btnMore.setText(m_mobilePage == 0 ? "MORE OPTIONS >" : "< BACK");

    fb.fillVerticalGradient(0, 0, m_width, m_height, 0xFF1565C0, 0xFFBFEAFF);

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        QRadialGradient sun(84.0, 66.0, 58.0);
        sun.setColorAt(0.0, QColor(255, 253, 215, 255));
        sun.setColorAt(0.30, QColor(255, 238, 128, 220));
        sun.setColorAt(0.60, QColor(255, 218, 105, 80));
        sun.setColorAt(1.0, QColor(255, 218, 105, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(sun);
        p.drawEllipse(QPointF(84.0, 66.0), 58.0, 58.0);

        QPainterPath far;
        far.moveTo(0, m_height);
        far.lineTo(0, 214);
        far.cubicTo(150, 172, 260, 238, 380, 206);
        far.cubicTo(500, 172, 610, 214, m_width, 186);
        far.lineTo(m_width, m_height);
        far.closeSubpath();
        QLinearGradient farGrad(0, 170, 0, m_height);
        farGrad.setColorAt(0.0, QColor(92, 150, 188));
        farGrad.setColorAt(1.0, QColor(52, 88, 116));
        p.setBrush(farGrad);
        p.drawPath(far);

        QPainterPath mid;
        mid.moveTo(0, m_height);
        mid.lineTo(0, 286);
        mid.cubicTo(120, 248, 250, 314, 390, 274);
        mid.cubicTo(520, 238, 620, 292, m_width, 254);
        mid.lineTo(m_width, m_height);
        mid.closeSubpath();
        QLinearGradient midGrad(0, 230, 0, m_height);
        midGrad.setColorAt(0.0, QColor(118, 202, 66));
        midGrad.setColorAt(1.0, QColor(38, 112, 42));
        p.setBrush(midGrad);
        p.drawPath(mid);

        QPainterPath fg;
        fg.moveTo(0, m_height);
        fg.lineTo(0, 340);
        fg.cubicTo(120, 312, 250, 358, 390, 326);
        fg.cubicTo(520, 298, 630, 338, m_width, 314);
        fg.lineTo(m_width, m_height);
        fg.closeSubpath();
        QLinearGradient fgGrad(0, 300, 0, m_height);
        fgGrad.setColorAt(0.0, QColor(138, 86, 52));
        fgGrad.setColorAt(1.0, QColor(62, 37, 22));
        p.setBrush(fgGrad);
        p.drawPath(fg);

        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(64, 168, 48), 8.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(fg);
    }

    const int vehX = 180;
    const int vehY = 258;
    const float bob = std::sin(m_animTime * 3.2f) * 1.2f;
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(22, 14, 8, 125));
        p.drawEllipse(QPointF(vehX, vehY + 36), 82.0, 9.0);
    }
    Graphics::SpriteRenderer::renderGarageVehicle(fb, vehX, vehY, bob, profile,
                                                  profile.selectedVehicle(), profile.selectedDriver(),
                                                  false);

    const int panelX = std::max(330, m_width - 368) - 8;
    const int panelW = m_width - panelX - 10;
    const int panelH = (m_mobilePage == 0) ? 204 : 254;
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const QRectF panel(panelX, 46, panelW, panelH);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(4, 8, 16, 145));
        p.drawRoundedRect(panel.translated(0.0, 3.0), 12.0, 12.0);
        QLinearGradient bg(panel.topLeft(), panel.bottomLeft());
        bg.setColorAt(0.0, QColor(30, 44, 62, 242));
        bg.setColorAt(1.0, QColor(12, 19, 30, 248));
        p.setBrush(bg);
        p.setPen(QPen(QColor(92, 120, 150, 225), 1.6));
        p.drawRoundedRect(panel, 10.0, 10.0);

        QFont titleFont = makeArcadeFont(19, true, true);
        p.setFont(titleFont);
        QFontMetrics tfm(titleFont);
        const QString part1 = isBn ? "PAHARI GARI " : "HILL CLIMB ";
        const QString part2 = "RACING";
        const qreal w1 = tfm.horizontalAdvance(part1);
        const qreal w2 = tfm.horizontalAdvance(part2);
        const qreal tx = m_width * 0.5 - (w1 + w2) * 0.5;
        p.setPen(QColor(4, 8, 14, 210));
        p.drawText(QRectF(tx + 1.5, 11.5, w1 + 6.0, 28.0), Qt::AlignLeft | Qt::AlignVCenter, part1);
        p.drawText(QRectF(tx + w1 + 1.5, 11.5, w2 + 6.0, 28.0), Qt::AlignLeft | Qt::AlignVCenter, part2);
        p.setPen(QColor(246, 250, 255));
        p.drawText(QRectF(tx, 10.0, w1 + 6.0, 28.0), Qt::AlignLeft | Qt::AlignVCenter, part1);
        p.setPen(QColor(255, 178, 22));
        p.drawText(QRectF(tx + w1, 10.0, w2 + 6.0, 28.0), Qt::AlignLeft | Qt::AlignVCenter, part2);
    }

    const int panelXBtn = panelX + 8;
    const int panelWBtn = panelW - 16;
    const int halfW = (panelWBtn - 7) / 2;
    if (m_mobilePage == 0) {
        m_btnStart.setPosition(panelXBtn, 58);       m_btnStart.setSize(panelWBtn, 42);
        m_btnMultiplayer.setPosition(panelXBtn, 108); m_btnMultiplayer.setSize(halfW, 38);
        m_btnOnline.setPosition(panelXBtn + halfW + 7, 108); m_btnOnline.setSize(halfW, 38);
        m_btnGarage.setPosition(panelXBtn, 153);      m_btnGarage.setSize(halfW, 38);
        m_btnStages.setPosition(panelXBtn + halfW + 7, 153); m_btnStages.setSize(halfW, 38);
        m_btnMore.setPosition(panelXBtn, 198);        m_btnMore.setSize(halfW, 38);
        m_btnQuit.setPosition(panelXBtn + halfW + 7, 198); m_btnQuit.setSize(halfW, 38);
        button(0).render(fb, 2);
        button(1).render(fb, 2);
        button(2).render(fb, 2);
        button(4).render(fb, 2);
        button(5).render(fb, 2);
        button(9).render(fb, 2);
        button(10).render(fb, 2);
    } else {
        m_btnAccount.setPosition(panelXBtn, 58);      m_btnAccount.setSize(panelWBtn, 40);
        m_btnAchievements.setPosition(panelXBtn, 106); m_btnAchievements.setSize(panelWBtn, 40);
        m_btnGrandPrix.setPosition(panelXBtn, 154);    m_btnGrandPrix.setSize(panelWBtn, 40);
        m_btnEvaluator.setPosition(panelXBtn, 202);    m_btnEvaluator.setSize(panelWBtn, 40);
        m_btnMore.setPosition(panelXBtn, 250);         m_btnMore.setSize(panelWBtn, 36);
        button(6).render(fb, 2);
        button(7).render(fb, 2);
        button(3).render(fb, 2);
        button(8).render(fb, 2);
        button(10).render(fb, 2);
    }

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const QRectF card(14, 320, panelX - 24, 70);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(4, 8, 14, 125));
        p.drawRoundedRect(card.translated(0.0, 2.5), 9.0, 9.0);
        QLinearGradient cg(card.topLeft(), card.bottomLeft());
        cg.setColorAt(0.0, QColor(25, 38, 55, 238));
        cg.setColorAt(1.0, QColor(11, 18, 28, 246));
        p.setBrush(cg);
        p.setPen(QPen(QColor(242, 152, 24, 220), 1.5));
        p.drawRoundedRect(card, 9.0, 9.0);

        QFont nameFont = makeArcadeFont(13, true, true);
        p.setFont(nameFont);
        p.setPen(QColor(255, 184, 28));
        QString vName = QString::fromStdString(
            Core::LocalizationManager::instance().getVehicleName(static_cast<int>(profile.selectedVehicle())));
        p.drawText(QRectF(card.left() + 12.0, card.top() + 7.0, card.width() - 24.0, 20.0),
                   Qt::AlignLeft | Qt::AlignVCenter, vName.toUpper());

        const auto& drv = Physics::VehicleRegistry::getDriver(profile.selectedDriver());
        int unlocked = 0;
        for (int v = 0; v < static_cast<int>(Physics::VehicleType::COUNT); ++v) {
            if (profile.isVehicleUnlocked(static_cast<Physics::VehicleType>(v))) unlocked++;
        }
        QFont subFont = makeArcadeFont(9, true, false);
        p.setFont(subFont);
        p.setPen(QColor(208, 222, 238));
        QString info = QString("PILOT %1   FLEET %2/%3")
                           .arg(QString::fromStdString(drv.name).toUpper())
                           .arg(unlocked)
                           .arg(static_cast<int>(Physics::VehicleType::COUNT));
        p.drawText(QRectF(card.left() + 12.0, card.top() + 29.0, card.width() - 24.0, 16.0),
                   Qt::AlignLeft | Qt::AlignVCenter, info);

        p.setPen(QColor(255, 198, 36));
        p.drawText(QRectF(card.left() + 12.0, card.top() + 45.0, card.width() - 24.0, 16.0),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QString("CHECKPOINT %1/5   %2 COINS")
                       .arg(profile.getStageCheckpointProgress("countryside"))
                       .arg(profile.coins()));
    }
}

void MainMenuScreen::render(Graphics::Framebuffer& fb, const Core::ProfileManager& profile) {
    if (compactMode()) {
        renderMobile(fb, profile);
        return;
    }

    const bool hiRes = (m_width >= 1200 && m_height >= 700);

    // 1. Radiant Countryside Sky Gradient (Atmospheric daylight)
    fb.fillVerticalGradient(0, 0, m_width, m_height, 0xFF1565C0, 0xFF81D4FA);

    // 2. Smooth Antialiased Atmospheric Sun & Soft Drifting Clouds
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        const qreal sunX = hiRes ? 150.0 : 112.0;
        const qreal sunY = hiRes ? 132.0 : 96.0;
        const qreal sunR = hiRes ? 76.0 : 58.0;
        QRadialGradient sunGlow(sunX, sunY, sunR);
        sunGlow.setColorAt(0.0, QColor(255, 253, 215, 250));
        sunGlow.setColorAt(0.28, QColor(255, 238, 128, 220));
        sunGlow.setColorAt(0.55, QColor(255, 218, 105, 85));
        sunGlow.setColorAt(1.0, QColor(255, 218, 105, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(sunGlow);
        p.drawEllipse(QPointF(sunX, sunY), sunR, sunR);
    }

    auto drawPixelCloud = [&](int cx, int cy, int size) {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(175, 204, 228, 95));
        p.drawEllipse(QPointF(cx, cy + 4), size * 1.15, size * 0.60);
        p.drawEllipse(QPointF(cx + size * 0.85, cy + 6), size * 0.85, size * 0.48);
        p.drawEllipse(QPointF(cx - size * 0.85, cy + 6), size * 0.72, size * 0.44);

        QLinearGradient cGrad(cx, cy - size * 0.7, cx, cy + size * 0.6);
        cGrad.setColorAt(0.0, QColor(255, 255, 255, 240));
        cGrad.setColorAt(1.0, QColor(225, 240, 252, 215));
        p.setBrush(cGrad);
        p.drawEllipse(QPointF(cx, cy), size * 1.1, size * 0.64);
        p.drawEllipse(QPointF(cx + size * 0.8, cy + 3), size * 0.82, size * 0.50);
        p.drawEllipse(QPointF(cx - size * 0.8, cy + 4), size * 0.70, size * 0.44);
    };

    float cloud1X = std::fmod(m_animTime * 10.0f + 410.0f, static_cast<float>(m_width + 200)) - 100.0f;
    float cloud2X = std::fmod(m_animTime * 6.0f + 950.0f, static_cast<float>(m_width + 200)) - 100.0f;
    float cloud3X = std::fmod(m_animTime * 14.0f + 60.0f, static_cast<float>(m_width + 200)) - 100.0f;

    drawPixelCloud(static_cast<int>(cloud1X), hiRes ? 158 : 118, hiRes ? 28 : 22);
    drawPixelCloud(static_cast<int>(cloud2X), hiRes ? 92 : 70, hiRes ? 20 : 15);
    drawPixelCloud(static_cast<int>(cloud3X), hiRes ? 255 : 192, hiRes ? 22 : 16);

    // 4. Parallax Mountain Layers & Scenic Rolling Hills
    float peakBaseY = hiRes ? (m_height * 0.52f) : 282.0f;
    float foothillBaseY = hiRes ? (m_height * 0.61f) : 330.0f;
    float hillBaseY = hiRes ? (m_height * 0.70f) : 376.0f;

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);

        auto buildWavePath = [&](auto heightFn) {
            QPainterPath path;
            path.moveTo(0.0, m_height);
            for (int x = 0; x <= m_width; x += 6) {
                path.lineTo(static_cast<qreal>(x), static_cast<qreal>(heightFn(static_cast<float>(x))));
            }
            path.lineTo(m_width, static_cast<qreal>(heightFn(static_cast<float>(m_width))));
            path.lineTo(m_width, m_height);
            path.closeSubpath();
            return path;
        };

        auto buildRidgeStroke = [&](auto heightFn, float yOffset) {
            QPainterPath path;
            path.moveTo(0.0, static_cast<qreal>(heightFn(0.0f) + yOffset));
            for (int x = 6; x <= m_width; x += 6) {
                path.lineTo(static_cast<qreal>(x), static_cast<qreal>(heightFn(static_cast<float>(x)) + yOffset));
            }
            return path;
        };

        // Layer 1: Distant Blue-Slate Alpine Ridge
        auto alpineFn = [&](float x) { return std::sin(x * 0.0045f + 0.5f) * 38.0f + peakBaseY; };
        QLinearGradient alpineGrad(0, peakBaseY - 40.0f, 0, m_height);
        alpineGrad.setColorAt(0.0, QColor(92, 130, 168));
        alpineGrad.setColorAt(0.45, QColor(68, 98, 128));
        alpineGrad.setColorAt(1.0, QColor(42, 60, 78));
        p.setPen(Qt::NoPen);
        p.setBrush(alpineGrad);
        p.drawPath(buildWavePath(alpineFn));

        // Layer 2: Sunlit Emerald Foothills
        auto midFn = [&](float x) { return std::sin(x * 0.007f + m_animTime * 0.08f) * 28.0f + foothillBaseY; };
        QLinearGradient midGrad(0, foothillBaseY - 30.0f, 0, m_height);
        midGrad.setColorAt(0.0, QColor(112, 198, 62));
        midGrad.setColorAt(0.40, QColor(64, 152, 52));
        midGrad.setColorAt(1.0, QColor(34, 92, 34));
        p.setBrush(midGrad);
        p.drawPath(buildWavePath(midFn));

        // Layer 3: Rich Foreground Dirt & Turf Crest
        auto fgFn = [&](float x) { return std::sin(x * 0.009f + 0.9f) * 18.0f + hillBaseY; };
        QLinearGradient soilGrad(0, hillBaseY - 20.0f, 0, m_height);
        soilGrad.setColorAt(0.0, QColor(138, 86, 52));
        soilGrad.setColorAt(0.45, QColor(102, 62, 38));
        soilGrad.setColorAt(1.0, QColor(66, 39, 24));
        p.setBrush(soilGrad);
        p.drawPath(buildWavePath(fgFn));

        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(46, 98, 30), 11.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(buildRidgeStroke(fgFn, 6.0f));
        p.setPen(QPen(QColor(110, 192, 54), 7.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(buildRidgeStroke(fgFn, 2.5f));
        p.setPen(QPen(QColor(186, 232, 112), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(buildRidgeStroke(fgFn, -0.5f));
    }

    // 5. ZONE A (LEFT): Hero Vehicle Showcase on Natural Hill Crest
    int vehX = hiRes ? static_cast<int>(m_width * 0.285f) : 268;
    float hillY = std::sin(vehX * 0.009f + 0.9f) * 18.0f + hillBaseY;
    float idleBob = std::sin(m_animTime * 3.2f) * 1.4f;
    int vy = static_cast<int>(hillY - 25 + idleBob);

    // Soft tire ground contact shadows
    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(22, 14, 8, 125));
        p.drawEllipse(QPointF(vehX, hillY + 4), 72.0, 9.0);
    }

    Graphics::SpriteRenderer::renderGarageVehicle(fb, vehX, vy, idleBob, profile,
                                                  profile.selectedVehicle(), profile.selectedDriver(),
                                                  /*drawLift=*/false);

    // Subtle idle exhaust puffs (combustion engines only)
    if (profile.selectedVehicle() != Physics::VehicleType::ELECTRIC_OFFROADER) {
        float puffTimer = std::fmod(m_animTime * 2.2f, 1.0f);
        int pfx = vehX - 52 - static_cast<int>(puffTimer * 18.0f);
        int pfy = vy + 10 - static_cast<int>(puffTimer * 8.0f);
        uint32_t pA = static_cast<uint32_t>((1.0f - puffTimer) * 58.0f);
        fb.blendPixelFast(pfx, pfy, (pA << 24) | 0x00CFD8DC);
        fb.blendPixelFast(pfx + 1, pfy, ((pA / 2) << 24) | 0x00CFD8DC);
    }

    // 6. ZONE B (RIGHT): Tactical Navigation Console & LVL Tab
    bool isBn = Core::LocalizationManager::instance().isBengali();
    m_btnStart.setText(isBn ? "KHELA SHURU" : "RACE");
    m_btnMultiplayer.setText(isBn ? "STHANIYA 2P LORAI" : "LOCAL 2P RACE");
    m_btnOnline.setText(isBn ? "ANLINE LORAI" : "ONLINE MULTIPLAYER");
    m_btnGrandPrix.setText(isBn ? "SERADER CHALLENGE" : "GRAND PRIX CHALLENGE");
    m_btnGarage.setText(isBn ? "GARIR KARKHANA" : "GARAGE & TUNING");
    m_btnStages.setText(isBn ? "POHTH BACHHO" : "STAGE SELECT");
    m_btnAccount.setText(isBn ? "PILOT PROFILE" : "RACER PROFILE & LEVEL");
    m_btnAchievements.setText(isBn ? "SOPHOLTA" : "ACHIEVEMENTS");
    m_btnEvaluator.setText(isBn ? "PROFESSOR BABUR PASS" : "VIP EVALUATOR MODE");
    m_btnQuit.setText(isBn ? "BERIYE JAWA" : "QUIT GAME");

    const int conX = m_btnStart.x();
    const int conY = m_btnStart.y() - 4;
    const int conW = m_btnStart.width();
    const int conH = (m_btnQuit.y() + m_btnQuit.height()) - conY + 4;

    auto* activeAcc = Core::AccountManager::instance().activeAccount();
    int userLvl = activeAcc ? activeAcc->level : 1;

    RetroButton* navBtns[10] = {
        &m_btnStart, &m_btnMultiplayer, &m_btnOnline, &m_btnGrandPrix, &m_btnGarage,
        &m_btnStages, &m_btnAccount, &m_btnAchievements, &m_btnEvaluator, &m_btnQuit
    };

    // Determine bottom card vertical alignment (shared between left showcase card and right fleet card)
    const int footH = hiRes ? 38 : 30;
    const int footY = m_height - footH;
    const int statusCardH = hiRes ? 86 : 64;
    const int statusCardY = std::min(conY + conH + (hiRes ? 16 : 10), footY - statusCardH - (hiRes ? 18 : 12));

    {
        QPainter p(&fb.getImage());
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        // --- Bottom-Left Vehicle Showcase Card ---
        const int cardX = hiRes ? 34 : 22;
        const int cardW = std::min(hiRes ? 660 : 500, conX - cardX - (hiRes ? 44 : 28));
        const int cardH = statusCardH;
        const int cardY = statusCardY;
        const QRectF cardRect(cardX, cardY, cardW, cardH);

        // Drop shadow
        p.save();
        p.translate(0.0, 3.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(4, 8, 14, 150));
        p.drawPath(makeChamferedRect(cardRect, 9.0));
        p.restore();

        // Dark titanium gradient body + amber-orange metallic border
        QPainterPath cardFrame = makeChamferedRect(cardRect, 9.0);
        QLinearGradient cardBg(cardRect.topLeft(), cardRect.bottomLeft());
        cardBg.setColorAt(0.0, QColor(24, 37, 54, 242));
        cardBg.setColorAt(0.55, QColor(15, 24, 36, 246));
        cardBg.setColorAt(1.0, QColor(10, 16, 26, 250));
        p.setBrush(cardBg);
        p.setPen(QPen(QColor(242, 152, 24, 235), 1.8));
        p.drawPath(cardFrame);

        // Subtle inner rim highlight
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(110, 156, 200, 75), 1.0));
        p.drawPath(makeChamferedRect(cardRect.adjusted(2.0, 2.0, -2.0, -2.0), 7.5));

        // Slanted divider between vehicle info and performance stat bars
        const qreal divTopX = cardX + cardW * 0.43;
        const qreal divBotX = cardX + cardW * 0.39;
        p.setPen(QPen(QColor(58, 86, 118, 175), 1.4));
        p.drawLine(QPointF(divTopX, cardY + 7), QPointF(divBotX, cardY + cardH - 7));

        // Vehicle Name (bold italic amber-gold) & Tagline
        const std::string vName = Core::LocalizationManager::instance().getVehicleName(static_cast<int>(profile.selectedVehicle()));
        const std::string vTag = Core::LocalizationManager::instance().getVehicleTagline(static_cast<int>(profile.selectedVehicle()));
        const qreal textLeft = cardX + (hiRes ? 22.0 : 16.0);
        const qreal textW = (divBotX - textLeft) - 10.0;

        QFont nameFont = makeArcadeFont(hiRes ? 22 : 16, true, true);
        p.setFont(nameFont);
        QRectF nameRect(textLeft, cardY + (hiRes ? 10.0 : 6.0), textW, hiRes ? 28.0 : 21.0);
        p.setPen(QColor(5, 8, 14, 210));
        p.drawText(nameRect.translated(1.5, 1.5), Qt::AlignLeft | Qt::AlignVCenter, QString::fromStdString(vName));
        p.setPen(QColor(255, 178, 28));
        p.drawText(nameRect, Qt::AlignLeft | Qt::AlignVCenter, QString::fromStdString(vName));

        QFont tagFont = makeArcadeFont(hiRes ? 12 : 10, false, false);
        p.setFont(tagFont);
        QRectF tagRect(textLeft, cardY + (hiRes ? 40.0 : 28.0), textW, cardH - (hiRes ? 46.0 : 32.0));
        p.setPen(QColor(198, 212, 228));
        p.drawText(tagRect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, QString::fromStdString(vTag));

        // 3 Slanted Performance Spec Bars (ENGINE amber, TIRES cyan, SUSPENSION green)
        const qreal barsLeft = divTopX + (hiRes ? 18.0 : 12.0);
        const qreal barsRight = cardX + cardW - (hiRes ? 20.0 : 14.0);
        const qreal barGap = hiRes ? 14.0 : 10.0;
        const qreal barW = (barsRight - barsLeft - 2.0 * barGap) / 3.0;
        const qreal labelY = cardY + (hiRes ? 18.0 : 12.0);
        const qreal barY = cardY + (hiRes ? 42.0 : 32.0);
        const qreal barH = hiRes ? 18.0 : 14.0;

        const int engLvl = profile.getUpgradeLevel(profile.selectedVehicle(), Core::ProfileManager::UPGRADE_ENGINE);
        const int tireLvl = profile.getUpgradeLevel(profile.selectedVehicle(), Core::ProfileManager::UPGRADE_TIRES);
        const int suspLvl = profile.getUpgradeLevel(profile.selectedVehicle(), Core::ProfileManager::UPGRADE_SUSPENSION);

        QFont statFont = makeArcadeFont(hiRes ? 12 : 10, true, true);
        p.setFont(statFont);

        auto drawStatColumn = [&](int idx, const QString& lbl, int lvl, const QColor& cTop, const QColor& cBot) {
            qreal bx = barsLeft + idx * (barW + barGap);
            p.setPen(QColor(235, 244, 252));
            p.drawText(QRectF(bx, labelY, barW, 18.0), Qt::AlignLeft | Qt::AlignVCenter, lbl);
            drawSlantedStatBar(p, bx, barY, barW, barH, lvl, 15, cTop, cBot);
        };

        drawStatColumn(0, "ENGINE", engLvl, QColor(255, 198, 36), QColor(232, 128, 12));
        drawStatColumn(1, "TIRES", tireLvl, QColor(56, 226, 255), QColor(0, 156, 218));
        drawStatColumn(2, "SUSPENSION", suspLvl, QColor(118, 238, 64), QColor(42, 168, 36));

        // --- Right Navigation Console + Overlapping LVL Tab ---
        const qreal tabW = hiRes ? 94.0 : 76.0;
        const qreal tabH = hiRes ? 25.0 : 20.0;
        const QRectF lvlTab(conX + conW - tabW - 8.0, conY - tabH + 2.0, tabW, tabH);
        QPainterPath tabPath;
        tabPath.moveTo(lvlTab.left() + 10.0, lvlTab.top());
        tabPath.lineTo(lvlTab.right() - 8.0, lvlTab.top());
        tabPath.lineTo(lvlTab.right(), lvlTab.top() + 8.0);
        tabPath.lineTo(lvlTab.right(), lvlTab.bottom());
        tabPath.lineTo(lvlTab.left(), lvlTab.bottom());
        tabPath.closeSubpath();

        QLinearGradient tabBg(lvlTab.topLeft(), lvlTab.bottomLeft());
        tabBg.setColorAt(0.0, QColor(34, 48, 66, 248));
        tabBg.setColorAt(1.0, QColor(16, 24, 36, 250));
        p.setBrush(tabBg);
        p.setPen(QPen(QColor(246, 154, 24, 235), 1.6));
        p.drawPath(tabPath);

        p.setFont(makeArcadeFont(hiRes ? 13 : 10, true, false));
        p.setPen(QColor(255, 196, 48));
        p.drawText(lvlTab.adjusted(4, 0, -2, -1), Qt::AlignCenter, QString("LVL %1").arg(userLvl));

        // Console shadow + metallic rounded container
        const QRectF cr(conX, conY, conW, conH);
        p.save();
        p.translate(0.0, 3.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(4, 8, 16, 160));
        p.drawRoundedRect(cr, 9.0, 9.0);
        p.restore();

        QLinearGradient cbg(cr.topLeft(), cr.bottomLeft());
        cbg.setColorAt(0.0, QColor(30, 44, 62, 244));
        cbg.setColorAt(0.5, QColor(20, 31, 46, 246));
        cbg.setColorAt(1.0, QColor(13, 21, 33, 250));
        p.setBrush(cbg);
        p.setPen(QPen(QColor(88, 114, 144, 235), 1.8));
        p.drawRoundedRect(cr, 9.0, 9.0);

        // Subtle inner rim
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(150, 185, 220, 60), 1.0));
        p.drawRoundedRect(cr.adjusted(1.5, 1.5, -1.5, -1.5), 7.5, 7.5);

        // Render all 10 navigation rows
        for (int i = 0; i < 10; ++i) {
            RetroButton* b = navBtns[i];
            const bool isHero = (i == 0);
            const bool hov = b->isHovered();
            const bool prs = b->isPressed();
            const qreal bx = b->x();
            const qreal by = b->y();
            const qreal bw = b->width();
            const qreal bh = b->height();
            const QRectF rr(bx + 3.0, by + 1.0, bw - 6.0, bh - 2.0);

            if (isHero) {
                QLinearGradient g(rr.left(), rr.top(), rr.right(), rr.bottom());
                if (prs) {
                    g.setColorAt(0.0, QColor(18, 132, 46));
                    g.setColorAt(1.0, QColor(10, 86, 30));
                } else if (hov) {
                    g.setColorAt(0.0, QColor(58, 232, 88));
                    g.setColorAt(0.55, QColor(30, 188, 62));
                    g.setColorAt(1.0, QColor(16, 136, 44));
                } else {
                    g.setColorAt(0.0, QColor(42, 214, 72));
                    g.setColorAt(0.55, QColor(22, 168, 52));
                    g.setColorAt(1.0, QColor(12, 118, 38));
                }
                p.setBrush(g);
                p.setPen(QPen(QColor(178, 255, 178), 1.6));
                p.drawRoundedRect(rr, 6.0, 6.0);

                // Subtle diagonal glossy sheen bands across RACE button
                p.save();
                QPainterPath heroClip;
                heroClip.addRoundedRect(rr, 6.0, 6.0);
                p.setClipPath(heroClip);
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(255, 255, 255, 32));
                QPolygonF sheen;
                sheen << QPointF(bx + bw * 0.62, by) << QPointF(bx + bw * 0.72, by)
                      << QPointF(bx + bw * 0.65, by + bh) << QPointF(bx + bw * 0.55, by + bh);
                p.drawPolygon(sheen);
                p.restore();

                // Orange triangular pointer on outside-left edge
                QPolygonF ptr;
                ptr << QPointF(bx - 10.0, by + bh * 0.5 - 7.0)
                    << QPointF(bx - 1.0, by + bh * 0.5)
                    << QPointF(bx - 10.0, by + bh * 0.5 + 7.0);
                p.setPen(QPen(QColor(255, 230, 160), 1.0));
                p.setBrush(QColor(255, 152, 16));
                p.drawPolygon(ptr);
            } else {
                if (hov || prs) {
                    QLinearGradient hg(rr.topLeft(), rr.bottomLeft());
                    hg.setColorAt(0.0, prs ? QColor(32, 52, 76, 240) : QColor(46, 70, 98, 232));
                    hg.setColorAt(1.0, prs ? QColor(20, 34, 52, 245) : QColor(28, 44, 66, 238));
                    p.setBrush(hg);
                    p.setPen(QPen(QColor(255, 179, 28, 190), 1.2));
                    p.drawRoundedRect(rr, 5.0, 5.0);
                }
                if (i < 9) {
                    p.setPen(QPen(QColor(58, 82, 110, 155), 1.0));
                    p.drawLine(QPointF(bx + 10.0, by + bh + 0.5), QPointF(bx + bw - 10.0, by + bh + 0.5));
                }
            }

            // Crisp vector icon on left
            const qreal ix = bx + (hiRes ? 28.0 : 22.0);
            const qreal iy = by + bh * 0.5;
            p.save();
            p.setPen(QPen(QColor(238, 246, 255), 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            if (i == 0) {
                drawVectorCheckeredFlag(p, ix - 6.0, iy - 6.0, 13.0, 9.0, true);
            } else if (i == 1) {
                // Local 2P dual silhouettes
                p.setBrush(QColor(232, 240, 250));
                p.setPen(Qt::NoPen);
                p.drawEllipse(QPointF(ix - 3.5, iy - 3.2), 2.8, 2.8);
                p.drawChord(QRectF(ix - 8.5, iy, 10.0, 9.0), 0, 180 * 16);
                p.drawEllipse(QPointF(ix + 3.8, iy - 2.4), 2.4, 2.4);
                p.drawChord(QRectF(ix - 0.5, iy + 0.8, 8.6, 8.2), 0, 180 * 16);
            } else if (i == 2) {
                // Globe with meridian & equator
                p.drawEllipse(QPointF(ix, iy), 6.2, 6.2);
                p.drawEllipse(QPointF(ix, iy), 2.8, 6.2);
                p.drawLine(QPointF(ix - 6.2, iy), QPointF(ix + 6.2, iy));
            } else if (i == 3) {
                // Trophy cup
                p.setBrush(QColor(232, 240, 250));
                p.drawRoundedRect(QRectF(ix - 4.5, iy - 5.5, 9.0, 6.5), 2.0, 2.0);
                p.drawLine(QPointF(ix, iy + 1.0), QPointF(ix, iy + 5.2));
                p.drawLine(QPointF(ix - 4.0, iy + 5.5), QPointF(ix + 4.0, iy + 5.5));
            } else if (i == 4) {
                // Wrench
                p.setPen(QPen(QColor(232, 240, 250), 2.2, Qt::SolidLine, Qt::RoundCap));
                p.drawLine(QPointF(ix - 4.8, iy + 4.8), QPointF(ix + 3.2, iy - 3.2));
                p.setBrush(QColor(232, 240, 250));
                p.drawEllipse(QPointF(ix + 4.2, iy - 4.2), 3.0, 3.0);
                p.setBrush(QColor(20, 31, 46));
                p.setPen(Qt::NoPen);
                p.drawEllipse(QPointF(ix + 5.2, iy - 5.2), 1.6, 1.6);
            } else if (i == 5) {
                // Twin mountain peaks
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(232, 240, 250));
                QPolygonF mt;
                mt << QPointF(ix - 7.5, iy + 5.0) << QPointF(ix - 2.0, iy - 5.2)
                   << QPointF(ix + 1.5, iy + 1.2) << QPointF(ix + 4.2, iy - 2.8)
                   << QPointF(ix + 8.0, iy + 5.0);
                p.drawPolygon(mt);
            } else if (i == 6) {
                // Profile silhouette
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(232, 240, 250));
                p.drawEllipse(QPointF(ix, iy - 3.2), 3.2, 3.2);
                p.drawChord(QRectF(ix - 6.0, iy + 0.5, 12.0, 10.0), 0, 180 * 16);
            } else if (i == 7) {
                // Ribbon star medal
                p.drawEllipse(QPointF(ix, iy - 1.8), 4.6, 4.6);
                p.drawLine(QPointF(ix - 2.2, iy + 2.8), QPointF(ix - 3.5, iy + 6.5));
                p.drawLine(QPointF(ix + 2.2, iy + 2.8), QPointF(ix + 3.5, iy + 6.5));
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(238, 246, 255));
                p.drawEllipse(QPointF(ix, iy - 1.8), 1.6, 1.6);
            } else if (i == 8) {
                // VIP Crown
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(238, 246, 255));
                QPolygonF cr;
                cr << QPointF(ix - 6.0, iy + 4.2) << QPointF(ix - 6.5, iy - 3.0) << QPointF(ix - 2.4, iy + 0.5)
                   << QPointF(ix, iy - 4.8) << QPointF(ix + 2.4, iy + 0.5) << QPointF(ix + 6.5, iy - 3.0)
                   << QPointF(ix + 6.0, iy + 4.2);
                p.drawPolygon(cr);
            } else {
                // Power icon
                p.setPen(QPen(QColor(238, 246, 255), 1.8, Qt::SolidLine, Qt::RoundCap));
                p.drawArc(QRectF(ix - 5.2, iy - 5.2, 10.4, 10.4), 125 * 16, 290 * 16);
                p.drawLine(QPointF(ix, iy - 6.5), QPointF(ix, iy - 0.5));
            }
            p.restore();

            // Row title text
            QFont rowFont = makeArcadeFont(isHero ? (hiRes ? 16 : 13) : (hiRes ? 14 : 11), true, false);
            p.setFont(rowFont);
            const qreal textX = bx + (hiRes ? 50.0 : 40.0);
            const QRectF txtRect(textX, by, bw - (hiRes ? 125.0 : 102.0), bh);
            p.setPen(QColor(5, 8, 14, 195));
            p.drawText(txtRect.translated(1.0, 1.0), Qt::AlignLeft | Qt::AlignVCenter, QString::fromStdString(b->text()));
            p.setPen(isHero ? QColor(255, 255, 255) : QColor(234, 242, 252));
            p.drawText(txtRect, Qt::AlignLeft | Qt::AlignVCenter, QString::fromStdString(b->text()));

            // Right-aligned hotkey badge pill
            if (!b->keyHint().empty()) {
                QString keyQ = QString::fromStdString(b->keyHint());
                QFont keyFont = makeArcadeFont(hiRes ? 11 : 9, true, false);
                p.setFont(keyFont);
                QFontMetrics fm(keyFont);
                const qreal kw = std::max<qreal>(hiRes ? 30.0 : 24.0, fm.horizontalAdvance(keyQ) + (hiRes ? 16.0 : 12.0));
                const qreal kh = hiRes ? 22.0 : 18.0;
                const QRectF kr(bx + bw - kw - (hiRes ? 14.0 : 10.0), by + (bh - kh) * 0.5, kw, kh);

                p.setBrush(QColor(12, 19, 30, 235));
                p.setPen(QPen(QColor(246, 168, 36, isHero ? 255 : 215), 1.3));
                p.drawRoundedRect(kr, 4.0, 4.0);

                p.setPen(QColor(244, 248, 252));
                p.drawText(kr, Qt::AlignCenter, keyQ);
            }
        }

        // --- Bottom-Right Fleet & Progress Status Card ---
        int unlockedCount = 0;
        for (int v = 0; v < static_cast<int>(Physics::VehicleType::COUNT); ++v) {
            if (profile.isVehicleUnlocked(static_cast<Physics::VehicleType>(v))) unlockedCount++;
        }
        int cps = profile.getStageCheckpointProgress("countryside");

        const QRectF stRect(conX, statusCardY, conW, statusCardH);
        p.save();
        p.translate(0.0, 3.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(4, 8, 14, 150));
        p.drawPath(makeChamferedRect(stRect, 8.0));
        p.restore();

        QLinearGradient stBg(stRect.topLeft(), stRect.bottomLeft());
        stBg.setColorAt(0.0, QColor(24, 37, 54, 242));
        stBg.setColorAt(1.0, QColor(11, 18, 28, 250));
        p.setBrush(stBg);
        p.setPen(QPen(QColor(242, 152, 24, 235), 1.8));
        p.drawPath(makeChamferedRect(stRect, 8.0));

        // Horizontal divider inside status card
        const qreal midStY = stRect.center().y();
        p.setPen(QPen(QColor(62, 86, 114, 165), 1.0));
        p.drawLine(QPointF(conX + 14.0, midStY), QPointF(conX + conW - 14.0, midStY));

        // Row 1 icon: gold car silhouette
        const qreal r1Y = stRect.top() + stRect.height() * 0.27;
        const qreal icX = conX + (hiRes ? 24.0 : 18.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 188, 24));
        p.drawRoundedRect(QRectF(icX - 8.0, r1Y - 2.0, 18.0, 6.0), 2.0, 2.0);
        QPolygonF cab;
        cab << QPointF(icX - 4.5, r1Y - 2.0) << QPointF(icX - 2.0, r1Y - 6.0)
            << QPointF(icX + 5.0, r1Y - 6.0) << QPointF(icX + 7.5, r1Y - 2.0);
        p.drawPolygon(cab);
        p.setBrush(QColor(18, 24, 34));
        p.drawEllipse(QPointF(icX - 4.0, r1Y + 4.2), 2.6, 2.6);
        p.drawEllipse(QPointF(icX + 6.0, r1Y + 4.2), 2.6, 2.6);

        // Row 2 icon: checkered flag
        const qreal r2Y = stRect.top() + stRect.height() * 0.74;
        drawVectorCheckeredFlag(p, icX - 6.0, r2Y - 6.0, 14.0, 9.0, true);

        // Row 1 & Row 2 two-tone text
        QFont stFont = makeArcadeFont(hiRes ? 13 : 10, true, false);
        p.setFont(stFont);
        QFontMetrics stFm(stFont);
        const qreal stTextX = conX + (hiRes ? 48.0 : 38.0);

        const QString fleetPre = "FLEET: ";
        const QString fleetNum = QString("%1/%2 ").arg(unlockedCount)
                                     .arg(static_cast<int>(Physics::VehicleType::COUNT));
        const QString fleetPost = "VEHICLES UNLOCKED";
        p.setPen(QColor(235, 242, 250));
        p.drawText(QRectF(stTextX, stRect.top(), conW - 54.0, stRect.height() * 0.5), Qt::AlignLeft | Qt::AlignVCenter, fleetPre);
        qreal x1 = stTextX + stFm.horizontalAdvance(fleetPre);
        p.setPen(QColor(255, 192, 32));
        p.drawText(QRectF(x1, stRect.top(), conW - 54.0, stRect.height() * 0.5), Qt::AlignLeft | Qt::AlignVCenter, fleetNum);
        qreal x2 = x1 + stFm.horizontalAdvance(fleetNum);
        p.setPen(QColor(235, 242, 250));
        p.drawText(QRectF(x2, stRect.top(), conW - 54.0, stRect.height() * 0.5), Qt::AlignLeft | Qt::AlignVCenter, fleetPost);

        const QString progPre = "PROGRESS: ";
        const QString progVal = QString("CHECKPOINT %1/5 CLEARED").arg(cps);
        p.setPen(QColor(235, 242, 250));
        p.drawText(QRectF(stTextX, midStY, conW - 54.0, stRect.height() * 0.5), Qt::AlignLeft | Qt::AlignVCenter, progPre);
        qreal xp = stTextX + stFm.horizontalAdvance(progPre);
        p.setPen(QColor(255, 192, 32));
        p.drawText(QRectF(xp, midStY, conW - 54.0, stRect.height() * 0.5), Qt::AlignLeft | Qt::AlignVCenter, progVal);

        // 7. TOP BAR: Slanted Pilot Plaque + Trapezoid Title Marquee + Slanted Coin Plaque
        const auto& drvCfg = Physics::VehicleRegistry::getDriver(profile.selectedDriver());
        const qreal topY = hiRes ? 14.0 : 10.0;
        const qreal pillH = hiRes ? 38.0 : 31.0;
        const qreal pillW = hiRes ? 275.0 : 215.0;
        const qreal pillX = hiRes ? 20.0 : 14.0;

        auto drawSlantedTopPlaque = [&](qreal px, qreal py, qreal pw, qreal ph) {
            const qreal sl = 10.0;
            QPainterPath path;
            path.moveTo(px + sl, py);
            path.lineTo(px + pw, py);
            path.lineTo(px + pw - sl, py + ph);
            path.lineTo(px, py + ph);
            path.closeSubpath();

            p.save();
            p.translate(0.0, 2.5);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(4, 8, 16, 130));
            p.drawPath(path);
            p.restore();

            QLinearGradient bg(px, py, px, py + ph);
            bg.setColorAt(0.0, QColor(32, 46, 66, 245));
            bg.setColorAt(1.0, QColor(12, 19, 30, 250));
            p.setBrush(bg);
            p.setPen(QPen(QColor(138, 162, 188, 225), 1.5));
            p.drawPath(path);

            // Bold orange diagonal accent slash along the right edge
            p.save();
            p.setClipPath(path);
            QPolygonF accent;
            accent << QPointF(px + pw - 11.0, py) << QPointF(px + pw, py)
                   << QPointF(px + pw - sl, py + ph) << QPointF(px + pw - sl - 11.0, py + ph);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(248, 138, 16));
            p.drawPolygon(accent);
            p.restore();
        };

        // Left: Pilot Plaque
        drawSlantedTopPlaque(pillX, topY, pillW, pillH);

        // Racing Helmet Vector Icon
        const qreal hx = pillX + (hiRes ? 30.0 : 24.0);
        const qreal hy = topY + pillH * 0.5;
        const qreal hr = hiRes ? 11.0 : 9.0;
        QRadialGradient helmGrad(hx - 3.0, hy - 3.0, hr * 1.3);
        helmGrad.setColorAt(0.0, QColor(255, 232, 92));
        helmGrad.setColorAt(0.6, QColor(246, 174, 18));
        helmGrad.setColorAt(1.0, QColor(196, 108, 0));
        p.setBrush(helmGrad);
        p.setPen(QPen(QColor(42, 24, 4), 1.2));
        p.drawEllipse(QPointF(hx, hy), hr, hr * 0.92);
        // Dark visor cutout
        p.setBrush(QColor(22, 32, 46));
        p.setPen(Qt::NoPen);
        QPolygonF visor;
        visor << QPointF(hx + 1.0, hy - 3.5) << QPointF(hx + hr, hy - 2.0)
              << QPointF(hx + hr - 1.5, hy + 3.2) << QPointF(hx + 1.5, hy + 2.5);
        p.drawPolygon(visor);

        p.setFont(makeArcadeFont(hiRes ? 14 : 11, true, false));
        QString drvTitle = QString("PILOT: %1").arg(QString::fromStdString(drvCfg.name)).toUpper();
        QRectF pilotRect(pillX + (hiRes ? 50.0 : 40.0), topY, pillW - (hiRes ? 66.0 : 54.0), pillH);
        p.setPen(QColor(5, 8, 14, 180));
        p.drawText(pilotRect.translated(1.0, 1.0), Qt::AlignLeft | Qt::AlignVCenter, drvTitle);
        p.setPen(QColor(242, 248, 255));
        p.drawText(pilotRect, Qt::AlignLeft | Qt::AlignVCenter, drvTitle);

        // Right: Coin Plaque
        const qreal coinW = hiRes ? 215.0 : 172.0;
        const qreal coinX = m_width - coinW - (hiRes ? 20.0 : 14.0);
        drawSlantedTopPlaque(coinX, topY, coinW, pillH);

        // Gold '$' Coin Icon
        const qreal coinCx = coinX + (hiRes ? 30.0 : 24.0);
        const qreal coinCy = topY + pillH * 0.5;
        const qreal coinR = hiRes ? 11.0 : 9.0;
        const qreal spin = std::max<qreal>(0.45, std::abs(std::cos(m_animTime * 2.4f)));
        QRadialGradient cg(coinCx - 3.0, coinCy - 3.0, coinR * 1.2);
        cg.setColorAt(0.0, QColor(255, 248, 178));
        cg.setColorAt(0.55, QColor(255, 192, 20));
        cg.setColorAt(1.0, QColor(204, 108, 0));
        p.setBrush(cg);
        p.setPen(QPen(QColor(120, 56, 0), 1.3));
        p.drawEllipse(QPointF(coinCx, coinCy), coinR * spin, coinR);
        if (spin > 0.55) {
            p.setFont(makeArcadeFont(hiRes ? 13 : 10, true, false));
            p.setPen(QColor(112, 54, 0));
            p.drawText(QRectF(coinCx - coinR, coinCy - coinR, coinR * 2.0, coinR * 2.0), Qt::AlignCenter, "$");
        }

        p.setFont(makeArcadeFont(hiRes ? 18 : 14, true, false));
        QString coinStr = QString::fromStdString(UIComponents::formatNumber(profile.coins()));
        QRectF coinTxtRect(coinX + (hiRes ? 48.0 : 38.0), topY, coinW - (hiRes ? 68.0 : 54.0), pillH);
        p.setPen(QColor(5, 8, 14, 190));
        p.drawText(coinTxtRect.translated(1.0, 1.0), Qt::AlignLeft | Qt::AlignVCenter, coinStr);
        p.setPen(QColor(255, 198, 36));
        p.drawText(coinTxtRect, Qt::AlignLeft | Qt::AlignVCenter, coinStr);

        // Center: Trapezoid Title Marquee Plaque
        const qreal cx = m_width * 0.5;
        const qreal marqW = hiRes ? 490.0 : 380.0;
        const qreal marqH = hiRes ? 56.0 : 44.0;
        const qreal marqX = cx - marqW * 0.5;
        const qreal marqY = hiRes ? 8.0 : 6.0;
        const qreal taper = hiRes ? 18.0 : 14.0;

        QPainterPath trap;
        trap.moveTo(marqX, marqY);
        trap.lineTo(marqX + marqW, marqY);
        trap.lineTo(marqX + marqW - taper, marqY + marqH);
        trap.lineTo(marqX + taper, marqY + marqH);
        trap.closeSubpath();

        p.save();
        p.translate(0.0, 3.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(4, 8, 16, 155));
        p.drawPath(trap);
        p.restore();

        QLinearGradient marqBg(marqX, marqY, marqX, marqY + marqH);
        marqBg.setColorAt(0.0, QColor(34, 48, 68, 246));
        marqBg.setColorAt(0.5, QColor(19, 29, 44, 248));
        marqBg.setColorAt(1.0, QColor(11, 17, 27, 252));
        p.setBrush(marqBg);
        p.setPen(QPen(QColor(138, 164, 192, 235), 1.8));
        p.drawPath(trap);

        // Flanking checkered flags inside trapezoid
        drawVectorCheckeredFlag(p, marqX + (hiRes ? 30.0 : 22.0), marqY + (hiRes ? 14.0 : 10.0),
                                hiRes ? 22.0 : 17.0, hiRes ? 15.0 : 12.0, true);
        drawVectorCheckeredFlag(p, marqX + marqW - (hiRes ? 52.0 : 39.0), marqY + (hiRes ? 14.0 : 10.0),
                                hiRes ? 22.0 : 17.0, hiRes ? 15.0 : 12.0, false);

        // Two-tone bold italic title: "HILL CLIMB" (white) + "RACING" (gold)
        QFont titleFont = makeArcadeFont(hiRes ? 26 : 20, true, true);
        p.setFont(titleFont);
        QFontMetrics tfm(titleFont);
        const QString part1 = isBn ? "PAHARI GARI " : "HILL CLIMB ";
        const QString part2 = "RACING";
        const qreal w1 = tfm.horizontalAdvance(part1);
        const qreal w2 = tfm.horizontalAdvance(part2);
        const qreal tx0 = cx - (w1 + w2) * 0.5;
        const qreal ty0 = marqY + (hiRes ? 4.0 : 2.0);
        const qreal th0 = hiRes ? 32.0 : 25.0;

        p.setPen(QColor(4, 8, 14, 220));
        p.drawText(QRectF(tx0 + 2.0, ty0 + 2.0, w1 + 8.0, th0), Qt::AlignLeft | Qt::AlignVCenter, part1);
        p.drawText(QRectF(tx0 + w1 + 2.0, ty0 + 2.0, w2 + 8.0, th0), Qt::AlignLeft | Qt::AlignVCenter, part2);

        p.setPen(QColor(246, 250, 255));
        p.drawText(QRectF(tx0, ty0, w1 + 8.0, th0), Qt::AlignLeft | Qt::AlignVCenter, part1);
        p.setPen(QColor(255, 178, 22));
        p.drawText(QRectF(tx0 + w1, ty0, w2 + 8.0, th0), Qt::AlignLeft | Qt::AlignVCenter, part2);

        // Subtitle with subtle horizontal flanking rules
        QFont subFont = makeArcadeFont(hiRes ? 11 : 9, true, true);
        p.setFont(subFont);
        QFontMetrics sfm(subFont);
        const QString subStr = "RETRO ARCADE MOTORSPORT";
        const qreal sw = sfm.horizontalAdvance(subStr);
        const qreal subY = marqY + (hiRes ? 36.0 : 28.0);
        p.setPen(QColor(138, 220, 255));
        p.drawText(QRectF(cx - sw * 0.5 - 6.0, subY, sw + 12.0, 15.0), Qt::AlignCenter, subStr);
        p.setPen(QPen(QColor(110, 168, 210, 175), 1.2));
        p.drawLine(QPointF(cx - sw * 0.5 - 26.0, subY + 7.5), QPointF(cx - sw * 0.5 - 8.0, subY + 7.5));
        p.drawLine(QPointF(cx + sw * 0.5 + 8.0, subY + 7.5), QPointF(cx + sw * 0.5 + 26.0, subY + 7.5));

        // 8. Bottom Footer Controls Hint Bar
        QLinearGradient fbg(0, footY, 0, m_height);
        fbg.setColorAt(0.0, QColor(20, 29, 42, 248));
        fbg.setColorAt(1.0, QColor(10, 15, 24, 255));
        p.setPen(Qt::NoPen);
        p.setBrush(fbg);
        p.drawRect(QRectF(0, footY, m_width, footH));
        p.setPen(QPen(QColor(72, 96, 126, 210), 1.2));
        p.drawLine(QPointF(0, footY), QPointF(m_width, footY));

        struct FooterHint { QString key; QString label; };
        const FooterHint hints[6] = {
            {"ENTER", "SOLO"},
            {"M", "2P"},
            {"N", "ONLINE"},
            {"G", "GARAGE"},
            {"S", "STAGES"},
            {"ESC", "QUIT"}
        };

        QFont fkFont = makeArcadeFont(hiRes ? 11 : 9, true, false);
        QFont flFont = makeArcadeFont(hiRes ? 12 : 10, true, false);
        QFontMetrics fkFm(fkFont);
        QFontMetrics flFm(flFont);
        const qreal itemSep = hiRes ? 34.0 : 22.0;

        qreal totalW = 0.0;
        qreal keyWidths[6];
        qreal lblWidths[6];
        for (int i = 0; i < 6; ++i) {
            keyWidths[i] = std::max<qreal>(hiRes ? 30.0 : 24.0, fkFm.horizontalAdvance(hints[i].key) + (hiRes ? 18.0 : 12.0));
            lblWidths[i] = flFm.horizontalAdvance(hints[i].label);
            totalW += keyWidths[i] + 8.0 + lblWidths[i];
            if (i < 5) totalW += itemSep;
        }

        qreal curX = (m_width - totalW) * 0.5;
        const qreal keyH = hiRes ? 22.0 : 18.0;
        const qreal keyY = footY + (footH - keyH) * 0.5;

        for (int i = 0; i < 6; ++i) {
            QRectF kr(curX, keyY, keyWidths[i], keyH);
            p.setBrush(QColor(16, 24, 36, 240));
            p.setPen(QPen(QColor(168, 186, 206, 210), 1.2));
            p.drawRoundedRect(kr, 4.0, 4.0);

            p.setFont(fkFont);
            p.setPen(QColor(242, 246, 252));
            p.drawText(kr, Qt::AlignCenter, hints[i].key);

            curX += keyWidths[i] + 8.0;
            p.setFont(flFont);
            p.setPen(QColor(255, 192, 28));
            p.drawText(QRectF(curX, footY, lblWidths[i] + 4.0, footH), Qt::AlignLeft | Qt::AlignVCenter, hints[i].label);

            curX += lblWidths[i];
            if (i < 5) {
                qreal divX = curX + itemSep * 0.5;
                p.setPen(QPen(QColor(92, 114, 140, 170), 1.1));
                p.drawLine(QPointF(divX, footY + 7.0), QPointF(divX, m_height - 7.0));
                curX += itemSep;
            }
        }
    }
}

} // namespace UI
