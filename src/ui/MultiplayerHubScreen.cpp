#include "MultiplayerHubScreen.h"
#include "RasterFont.h"
#include "UITheme.h"
#include "UIComponents.h"
#include <algorithm>

namespace UI {

MultiplayerHubScreen::MultiplayerHubScreen()
    : m_btnBack(20, 14, 130, 36, "< MENU", 0xFF37474F)
    , m_btnOnline(0, 0, 260, 52, "ONLINE PLAY", 0xFF00BCD4)
    , m_btnVsAi(0, 0, 260, 52, "RACE VS AI", Theme::GOLD)
    , m_btnLocal2P(0, 0, 260, 52, "LOCAL 2P", 0xFFFF5722)
{
    m_btnBack.setKeyHint("ESC");
    m_btnOnline.setKeyHint("1");
    m_btnVsAi.setKeyHint("2");
    m_btnLocal2P.setKeyHint("3");
    setDimensions(m_width, m_height);
}

void MultiplayerHubScreen::setDimensions(int width, int height) {
    m_width = width;
    m_height = height;
    const bool hiRes = (width >= 1200 && height >= 700);

    m_btnBack.setPosition(hiRes ? 28 : 16, hiRes ? 16 : 10);
    m_btnBack.setSize(hiRes ? 142 : 114, hiRes ? 38 : 30);

    const int cardW = hiRes ? 344 : 284;
    const int cardH = hiRes ? 390 : 300;
    const int cardGap = hiRes ? 28 : 18;
    const int totalW = 3 * cardW + 2 * cardGap;
    const int startX = (m_width - totalW) / 2;
    const int cardY = hiRes ? 160 : 118;
    const int padX = hiRes ? 20 : 14;
    const int btnW = cardW - padX * 2;
    const int btnH = hiRes ? 50 : 40;
    const int btnY = cardY + cardH - btnH - (hiRes ? 22 : 16);

    m_btnOnline.setPosition(startX + padX, btnY);
    m_btnOnline.setSize(btnW, btnH);

    m_btnVsAi.setPosition(startX + cardW + cardGap + padX, btnY);
    m_btnVsAi.setSize(btnW, btnH);

    m_btnLocal2P.setPosition(startX + (cardW + cardGap) * 2 + padX, btnY);
    m_btnLocal2P.setSize(btnW, btnH);
}

void MultiplayerHubScreen::onMouseMove(int px, int py) {
    m_btnBack.onMouseMove(px, py);
    m_btnOnline.onMouseMove(px, py);
    m_btnVsAi.onMouseMove(px, py);
    m_btnLocal2P.onMouseMove(px, py);
}

bool MultiplayerHubScreen::onMouseDown(int px, int py) {
    if (m_btnBack.onMouseDown(px, py)) return true;
    if (m_btnOnline.onMouseDown(px, py)) return true;
    if (m_btnVsAi.onMouseDown(px, py)) return true;
    if (m_btnLocal2P.onMouseDown(px, py)) return true;
    return false;
}

void MultiplayerHubScreen::onMouseUp(int px, int py) {
    m_btnBack.onMouseUp(px, py);
    m_btnOnline.onMouseUp(px, py);
    m_btnVsAi.onMouseUp(px, py);
    m_btnLocal2P.onMouseUp(px, py);
}

void MultiplayerHubScreen::update(float dt) {
    m_animTime += dt;
}

void MultiplayerHubScreen::render(Graphics::Framebuffer& fb) {
    fb.fillVerticalGradient(0, 0, m_width, m_height, 0xFF0A1424, 0xFF162844);

    const bool hiRes = (m_width >= 1200 && m_height >= 700);
    const int cx = m_width / 2;

    m_btnBack.render(fb, hiRes ? 2 : 1);

    Graphics::RasterFont::drawStringCentered(fb, cx, hiRes ? 24 : 16,
                                             "MULTIPLAYER HUB", Theme::GOLD, hiRes ? 3 : 2);
    Graphics::RasterFont::drawStringCentered(fb, cx, hiRes ? 66 : 46,
                                             "5-ROUND ROTATING TERRAIN SERIES • SYNCED PAUSE",
                                             Theme::CYAN_UPGRADE, hiRes ? 2 : 1);

    const int cardW = hiRes ? 344 : 284;
    const int cardH = hiRes ? 390 : 300;
    const int cardGap = hiRes ? 28 : 18;
    const int totalW = 3 * cardW + 2 * cardGap;
    const int startX = (m_width - totalW) / 2;
    const int cardY = hiRes ? 160 : 118;

    struct HubCard {
        const char* title;
        const char* tag;
        const char* line1;
        const char* line2;
        const char* line3;
        uint32_t accent;
        RetroButton* btn;
    };

    HubCard cards[3] = {
        {
            "ONLINE MULTIPLAYER",
            "LAN / WAN ROOM",
            "Host or join friends across PCs",
            "5-round rotating terrain cup",
            "Live synchronized room pause",
            0xFF00BCD4,
            &m_btnOnline
        },
        {
            "MULTIPLAYER WITH AI",
            "HEAD-TO-HEAD BOT",
            "Race an intelligent AI rival live",
            "5 rotating terrain rounds in a row",
            "Earn championship trophy points",
            Theme::GOLD,
            &m_btnVsAi
        },
        {
            "LOCAL MULTIPLAYER",
            "2P SPLIT-SCREEN",
            "Two racers on one keyboard",
            "5 rotating terrains back-to-back",
            "Shared synced pause for both",
            0xFFFF5722,
            &m_btnLocal2P
        }
    };

    for (int i = 0; i < 3; ++i) {
        int x = startX + i * (cardW + cardGap);
        const auto& c = cards[i];
        UIComponents::drawArcadePanel(fb, x, cardY, cardW, cardH,
                                      0xEE0F1926, c.accent, c.accent, 2, true, true);

        int cMidX = x + cardW / 2;
        Graphics::RasterFont::drawStringCentered(fb, cMidX, cardY + (hiRes ? 26 : 18),
                                                 c.title, Theme::TEXT_WHITE, hiRes ? 2 : 1);
        Graphics::RasterFont::drawStringCentered(fb, cMidX, cardY + (hiRes ? 58 : 42),
                                                 c.tag, c.accent, 1);

        fb.drawLine(x + 18, cardY + (hiRes ? 86 : 64), x + cardW - 18, cardY + (hiRes ? 86 : 64), 0x44FFFFFF);

        int bodyY = cardY + (hiRes ? 120 : 90);
        int dy = hiRes ? 42 : 32;
        Graphics::RasterFont::drawStringCentered(fb, cMidX, bodyY, c.line1, Theme::TEXT_WHITE, 1);
        Graphics::RasterFont::drawStringCentered(fb, cMidX, bodyY + dy, c.line2, 0xFFB0BEC5, 1);
        Graphics::RasterFont::drawStringCentered(fb, cMidX, bodyY + dy * 2, c.line3, 0xFFB0BEC5, 1);

        c.btn->render(fb, hiRes ? 2 : 1);
    }
}

} // namespace UI
