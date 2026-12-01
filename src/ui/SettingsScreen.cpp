#include "SettingsScreen.h"
#include "UITheme.h"
#include "UIComponents.h"
#include "RasterFont.h"
#include "VehicleSprites.h"
#include "LocalizationManager.h"
#include <QtGlobal>
#include <algorithm>
#include <cmath>

namespace UI {

const char* SettingsScreen::musicTrackLabel(int trackIdx) {
    switch (std::clamp(trackIdx, 0, 5)) {
        case 0: return "AUTO (CLASSIC HCR / NEON)";
        case 1: return "CLASSIC HILL CLIMB RACING";
        case 2: return "NEON CYBER THEME";
        case 3: return "SUPER MARIO BROS";
        case 4: return "DOOM CLASSIC ROCK";
        case 5: return "SILENT HILL AMBIENT";
        default: return "CLASSIC HILL CLIMB RACING";
    }
}

const char* SettingsScreen::driverLabel(Physics::DriverType type) {
    switch (type) {
        case Physics::DriverType::BILL:  return "BILL NEWTON (RED CAP)";
        case Physics::DriverType::SARAH: return "SARAH SWIFT (CYBER HELMET)";
        case Physics::DriverType::BOB:   return "RUSTY BOB (TRUCKER)";
        case Physics::DriverType::NEIL:  return "COSMO NEIL (ASTRONAUT)";
        default: return "BILL NEWTON";
    }
}

SettingsScreen::SettingsScreen()
    : m_btnBack(24, 18, 120, 38, "< MENU [ESC]", 0xFF37474F)
    , m_btnProfile(0, 0, 170, 38, "PROFILE", Theme::CYAN_UPGRADE)
    , m_btnAchievements(0, 0, 190, 38, "BADGES & AWARDS", Theme::GOLD)
    , m_btnDriverPrev(0, 0, 42, 34, "<", 0xFF283548)
    , m_btnDriverNext(0, 0, 42, 34, ">", 0xFF283548)
    , m_btnClearName(0, 0, 52, 34, "CLR", 0xFF37474F)
    , m_btnMusicPrev(0, 0, 42, 34, "<", 0xFF283548)
    , m_btnMusicNext(0, 0, 42, 34, ">", 0xFF283548)
    , m_btnLangToggle(0, 0, 220, 34, "LANGUAGE: ENGLISH", 0xFF2E7D32)
    , m_btnMasterMinus(0, 0, 38, 30, "-", 0xFF37474F)
    , m_btnMasterPlus(0, 0, 38, 30, "+", 0xFF2E7D32)
    , m_btnMusicVolMinus(0, 0, 38, 30, "-", 0xFF37474F)
    , m_btnMusicVolPlus(0, 0, 38, 30, "+", 0xFF2E7D32)
{
    layoutWidgets();
}

void SettingsScreen::setDimensions(int width, int height) {
    m_width = width;
    m_height = height;
    layoutWidgets();
}

void SettingsScreen::layoutWidgets() {
    m_btnBack.setPosition(24, 18);

    int cardW = std::min(780, m_width - 60);
    int cardX = (m_width - cardW) / 2;
    int cardY = 82;

    m_btnProfile.setPosition(m_width - 394, 18);
    m_btnAchievements.setPosition(m_width - 212, 18);

    int rightX = cardX + cardW - 36;
    m_nameBoxW = 270;
    m_nameBoxH = 34;
    m_nameBoxX = rightX - m_nameBoxW - 60;
    m_nameBoxY = cardY + 56;
    m_btnClearName.setPosition(rightX - 52, cardY + 56);

    m_btnDriverPrev.setPosition(rightX - 332, cardY + 124);
    m_btnDriverNext.setPosition(rightX - 42, cardY + 124);

    m_btnMusicPrev.setPosition(rightX - 332, cardY + 194);
    m_btnMusicNext.setPosition(rightX - 42, cardY + 194);

    m_btnMasterMinus.setPosition(rightX - 180, cardY + 258);
    m_btnMasterPlus.setPosition(rightX - 42, cardY + 258);

    m_btnMusicVolMinus.setPosition(rightX - 180, cardY + 302);
    m_btnMusicVolPlus.setPosition(rightX - 42, cardY + 302);

    m_btnLangToggle.setPosition(cardX + (cardW - 220) / 2, cardY + 354);
}

void SettingsScreen::syncFromProfile(const Core::ProfileManager& profile) {
    m_nameDraft = profile.customDriverName();
    m_editingName = false;
}

void SettingsScreen::setButtonSound(std::function<void()> cb) {
    m_btnBack.setOnSound(cb);
    m_btnProfile.setOnSound(cb);
    m_btnAchievements.setOnSound(cb);
    m_btnDriverPrev.setOnSound(cb);
    m_btnDriverNext.setOnSound(cb);
    m_btnClearName.setOnSound(cb);
    m_btnMusicPrev.setOnSound(cb);
    m_btnMusicNext.setOnSound(cb);
    m_btnLangToggle.setOnSound(cb);
    m_btnMasterMinus.setOnSound(cb);
    m_btnMasterPlus.setOnSound(cb);
    m_btnMusicVolMinus.setOnSound(cb);
    m_btnMusicVolPlus.setOnSound(cb);
}

void SettingsScreen::onKeyPress(int key, const std::string& text, Core::ProfileManager& profile) {
    // Allow typing anytime while Settings is open once clicked or via direct typing
    if (!m_editingName) {
        if (key == Qt::Key_Backspace || (!text.empty() && text[0] >= 32 && text[0] <= 126)) {
            m_editingName = true;
        } else {
            return;
        }
    }

    if (key == Qt::Key_Return || key == Qt::Key_Enter) {
        if (!m_nameDraft.empty()) {
            profile.setCustomDriverName(m_nameDraft);
            if (m_onDriverNameChanged) m_onDriverNameChanged(m_nameDraft);
        }
        m_editingName = false;
        return;
    }
    if (key == Qt::Key_Backspace) {
        if (!m_nameDraft.empty()) {
            m_nameDraft.pop_back();
            profile.setCustomDriverName(m_nameDraft.empty() ? "RACER" : m_nameDraft);
            if (m_onDriverNameChanged) m_onDriverNameChanged(m_nameDraft.empty() ? "RACER" : m_nameDraft);
        }
        return;
    }
    if (!text.empty() && m_nameDraft.size() < 16) {
        char ch = text[0];
        if (ch >= 32 && ch <= 126) {
            m_nameDraft.push_back(ch);
            profile.setCustomDriverName(m_nameDraft);
            if (m_onDriverNameChanged) m_onDriverNameChanged(m_nameDraft);
        }
    }
}

void SettingsScreen::onMouseMove(int px, int py) {
    m_btnBack.onMouseMove(px, py);
    m_btnProfile.onMouseMove(px, py);
    m_btnAchievements.onMouseMove(px, py);
    m_btnDriverPrev.onMouseMove(px, py);
    m_btnDriverNext.onMouseMove(px, py);
    m_btnClearName.onMouseMove(px, py);
    m_btnMusicPrev.onMouseMove(px, py);
    m_btnMusicNext.onMouseMove(px, py);
    m_btnLangToggle.onMouseMove(px, py);
    m_btnMasterMinus.onMouseMove(px, py);
    m_btnMasterPlus.onMouseMove(px, py);
    m_btnMusicVolMinus.onMouseMove(px, py);
    m_btnMusicVolPlus.onMouseMove(px, py);
}

bool SettingsScreen::onMouseDown(int px, int py, Core::ProfileManager& profile) {
    if (m_btnClearName.onMouseDown(px, py)) {
        m_nameDraft.clear();
        m_editingName = true;
        return true;
    }
    m_editingName = (px >= m_nameBoxX && px <= m_nameBoxX + m_nameBoxW &&
                     py >= m_nameBoxY && py <= m_nameBoxY + m_nameBoxH);

    if (m_btnBack.onMouseDown(px, py)) return true;
    if (m_btnProfile.onMouseDown(px, py)) return true;
    if (m_btnAchievements.onMouseDown(px, py)) return true;

    int drvCount = static_cast<int>(Physics::DriverType::COUNT);
    if (m_btnDriverPrev.onMouseDown(px, py)) {
        int nextD = (static_cast<int>(profile.selectedDriver()) - 1 + drvCount) % drvCount;
        profile.setSelectedDriver(static_cast<Physics::DriverType>(nextD));
        return true;
    }
    if (m_btnDriverNext.onMouseDown(px, py)) {
        int nextD = (static_cast<int>(profile.selectedDriver()) + 1) % drvCount;
        profile.setSelectedDriver(static_cast<Physics::DriverType>(nextD));
        return true;
    }

    if (m_btnMusicPrev.onMouseDown(px, py)) {
        int nextM = (profile.selectedMusicTrack() + 5) % 6;
        profile.setSelectedMusicTrack(nextM);
        if (m_onMusicChanged) m_onMusicChanged(nextM);
        return true;
    }
    if (m_btnMusicNext.onMouseDown(px, py)) {
        int nextM = (profile.selectedMusicTrack() + 1) % 6;
        profile.setSelectedMusicTrack(nextM);
        if (m_onMusicChanged) m_onMusicChanged(nextM);
        return true;
    }

    if (m_btnMasterMinus.onMouseDown(px, py)) {
        profile.setMasterVolume(profile.masterVolume() - 0.1f);
        if (m_onVolumeChanged) m_onVolumeChanged();
        return true;
    }
    if (m_btnMasterPlus.onMouseDown(px, py)) {
        profile.setMasterVolume(profile.masterVolume() + 0.1f);
        if (m_onVolumeChanged) m_onVolumeChanged();
        return true;
    }

    if (m_btnMusicVolMinus.onMouseDown(px, py)) {
        profile.setMusicVolume(profile.musicVolume() - 0.1f);
        if (m_onVolumeChanged) m_onVolumeChanged();
        return true;
    }
    if (m_btnMusicVolPlus.onMouseDown(px, py)) {
        profile.setMusicVolume(profile.musicVolume() + 0.1f);
        if (m_onVolumeChanged) m_onVolumeChanged();
        return true;
    }

    if (m_btnLangToggle.onMouseDown(px, py)) {
        Core::LocalizationManager::instance().toggleLanguage();
        return true;
    }

    return m_editingName;
}

void SettingsScreen::onMouseUp(int px, int py) {
    m_btnBack.onMouseUp(px, py);
    m_btnProfile.onMouseUp(px, py);
    m_btnAchievements.onMouseUp(px, py);
    m_btnDriverPrev.onMouseUp(px, py);
    m_btnDriverNext.onMouseUp(px, py);
    m_btnClearName.onMouseUp(px, py);
    m_btnMusicPrev.onMouseUp(px, py);
    m_btnMusicNext.onMouseUp(px, py);
    m_btnLangToggle.onMouseUp(px, py);
    m_btnMasterMinus.onMouseUp(px, py);
    m_btnMasterPlus.onMouseUp(px, py);
    m_btnMusicVolMinus.onMouseUp(px, py);
    m_btnMusicVolPlus.onMouseUp(px, py);
}

void SettingsScreen::update(float dt) {
    m_animTime += dt;
}

void SettingsScreen::render(Graphics::Framebuffer& fb, const Core::ProfileManager& profile) {
    fb.fillVerticalGradient(0, 0, m_width, m_height, 0xFF0A111D, 0xFF14243B);

    Graphics::RasterFont::drawStringCentered(fb, m_width / 2, 24, "SETTINGS & DRIVER SETUP", Theme::GOLD, 2);

    m_btnBack.render(fb, 1);
    m_btnProfile.render(fb, 1);
    m_btnAchievements.render(fb, 1);

    int cardW = std::min(780, m_width - 60);
    int cardH = 416;
    int cardX = (m_width - cardW) / 2;
    int cardY = 82;

    UIComponents::drawArcadePanel(fb, cardX, cardY, cardW, cardH, 0xEE0D1624, Theme::CARD_BORDER, Theme::GOLD, 2);

    // 1. Custom Driver Name Row
    Graphics::RasterFont::drawString(fb, cardX + 28, cardY + 64, "DRIVER NAME:", Theme::TEXT_WHITE, 2);
    Graphics::RasterFont::drawString(fb, cardX + 28, cardY + 86, "(CLICK BOX TO TYPE CUSTOM NAME)", Theme::TEXT_MUTED, 1);

    uint32_t boxBorder = m_editingName ? Theme::CYAN_UPGRADE : Theme::CARD_BORDER;
    UIComponents::drawArcadePanel(fb, m_nameBoxX, m_nameBoxY, m_nameBoxW, m_nameBoxH, 0xFF09101A, boxBorder, boxBorder, 0, false, true);
    std::string displayStr = m_editingName ? (m_nameDraft + (std::fmod(m_animTime, 0.8f) < 0.4f ? "_" : ""))
                                           : profile.customDriverName();
    Graphics::RasterFont::drawString(fb, m_nameBoxX + 12, m_nameBoxY + 10, displayStr, Theme::GOLD, 2);
    m_btnClearName.render(fb, 1);

    // 2. Driver Character Sprite Row
    Graphics::RasterFont::drawString(fb, cardX + 28, cardY + 128, "DRIVER SPRITE:", Theme::TEXT_WHITE, 2);
    Graphics::RasterFont::drawString(fb, cardX + 28, cardY + 150, driverLabel(profile.selectedDriver()), Theme::CYAN_UPGRADE, 1);

    const QImage& drvImg = Graphics::VehicleSprites::getDriverSprite(profile.selectedDriver());
    int previewX = cardX + cardW - 220;
    int previewY = cardY + 108;
    UIComponents::drawArcadePanel(fb, previewX - 28, previewY, 64, 58, 0xFF0A1420, Theme::CARD_BORDER, Theme::CYAN_UPGRADE, 0, false, true);
    if (!drvImg.isNull()) {
        int drawW = std::min(48, drvImg.width());
        int drawH = std::min(48, drvImg.height());
        QImage scaled = drvImg.scaled(drawW, drawH, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        int ox = previewX + 4 - scaled.width() / 2;
        int oy = previewY + 29 - scaled.height() / 2;
        for (int y = 0; y < scaled.height(); ++y) {
            for (int x = 0; x < scaled.width(); ++x) {
                uint32_t pxCol = scaled.pixel(x, y);
                if ((pxCol >> 24) > 30) {
                    fb.blendPixelFast(ox + x, oy + y, pxCol);
                }
            }
        }
    }
    m_btnDriverPrev.render(fb, 2);
    m_btnDriverNext.render(fb, 2);

    // 3. Music Track Selector Row
    Graphics::RasterFont::drawString(fb, cardX + 28, cardY + 196, "BG MUSIC:", Theme::TEXT_WHITE, 2);
    Graphics::RasterFont::drawString(fb, cardX + 28, cardY + 218, musicTrackLabel(profile.selectedMusicTrack()), Theme::GOLD, 1);
    m_btnMusicPrev.render(fb, 2);
    m_btnMusicNext.render(fb, 2);

    // 4. Master & Music Volumes
    int masterPct = static_cast<int>(std::round(profile.masterVolume() * 100.0f));
    int musicPct = static_cast<int>(std::round(profile.musicVolume() * 100.0f));
    Graphics::RasterFont::drawString(fb, cardX + 28, cardY + 264, "MASTER VOLUME:", Theme::TEXT_WHITE, 1);
    Graphics::RasterFont::drawStringCentered(fb, cardX + cardW - 110, cardY + 265, std::to_string(masterPct) + "%", Theme::GOLD, 2);
    m_btnMasterMinus.render(fb, 1);
    m_btnMasterPlus.render(fb, 1);

    Graphics::RasterFont::drawString(fb, cardX + 28, cardY + 308, "MUSIC VOLUME:", Theme::TEXT_WHITE, 1);
    Graphics::RasterFont::drawStringCentered(fb, cardX + cardW - 110, cardY + 309, std::to_string(musicPct) + "%", Theme::CYAN_UPGRADE, 2);
    m_btnMusicVolMinus.render(fb, 1);
    m_btnMusicVolPlus.render(fb, 1);

    // 5. Language Toggle
    bool isBn = (Core::LocalizationManager::instance().currentLanguage() == Core::Language::BENGALI);
    m_btnLangToggle.setText(isBn ? "LANGUAGE: BENGALI (BN)" : "LANGUAGE: ENGLISH (EN)");
    m_btnLangToggle.render(fb, 1);
}

} // namespace UI
