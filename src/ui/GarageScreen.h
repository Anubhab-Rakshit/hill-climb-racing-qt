#pragma once

#include "Framebuffer.h"
#include "RetroButton.h"
#include "ProfileManager.h"
#include "VehicleConfig.h"
#include <functional>
#include <algorithm>

namespace UI {

/**
 * @brief Interactive Vehicle Garage, Driver Selector & Multi-Vehicle Tuning Shop.
 * Features a 3-column workshop layout: left sidebar navigation, center vehicle turntable
 * showcase with live telemetry & driver selector, and right upgrade/tuning rows.
 */
class GarageScreen {
public:
    GarageScreen();

    void setDimensions(int width, int height);

    void setOnBack(std::function<void()> cb) { m_btnBack.setOnClick(cb); }
    void setOnDrive(std::function<void()> cb) { m_btnDrive.setOnClick(cb); }
    void setOnUpgradePurchased(std::function<void()> cb) { m_onUpgradePurchased = cb; }
    void setOnVehicleUnlocked(std::function<void()> cb) { m_onVehicleUnlocked = cb; }
    void setButtonSound(std::function<void()> cb);

    void onMouseMove(int px, int py);
    bool onMouseDown(int px, int py, Core::ProfileManager& profile);
    void onMouseUp(int px, int py, Core::ProfileManager& profile);

    void update(float dt);
    void render(Graphics::Framebuffer& fb, Core::ProfileManager& profile);

    Physics::VehicleType viewedVehicle() const { return m_viewedVehicle; }
    void setViewedVehicle(Physics::VehicleType type) { m_viewedVehicle = type; }

    void setMultiplayerMode(bool enabled) { m_multiplayerFlow = enabled; }
    bool multiplayerMode() const { return m_multiplayerFlow; }
    Physics::VehicleType p2Vehicle() const { return m_p2Vehicle; }
    Physics::DriverType p2Driver() const { return m_p2Driver; }
    void setP2Vehicle(Physics::VehicleType type) { m_p2Vehicle = type; }
    void setP2Driver(Physics::DriverType type) { m_p2Driver = type; }

    // Layout geometry accessors (used by UILayoutRegression)
    int headerX() const { return m_headerX; }
    int headerY() const { return m_headerY; }
    int headerWidth() const { return m_headerW; }
    int headerHeight() const { return m_headerH; }
    int coinBadgeX() const { return m_coinX; }
    int coinBadgeY() const { return m_coinY; }
    int coinBadgeWidth() const { return m_coinW; }
    int coinBadgeHeight() const { return m_coinH; }

    const RetroButton& backButton() const { return m_btnBack; }
    const RetroButton& driveButton() const { return m_btnDrive; }
    const RetroButton& navVehicleButton() const { return m_btnNavVehicle; }
    const RetroButton& navTuningButton() const { return m_btnNavTuning; }
    const RetroButton& navUpgradesButton() const { return m_btnNavUpgrades; }
    const RetroButton& prevVehicleButton() const { return m_btnPrevVeh; }
    const RetroButton& nextVehicleButton() const { return m_btnNextVeh; }
    const RetroButton& unlockVehicleButton() const { return m_btnUnlockVeh; }
    const RetroButton& prevDriverButton() const { return m_btnPrevDriver; }
    const RetroButton& nextDriverButton() const { return m_btnNextDriver; }
    const RetroButton& tabPowertrainButton() const { return m_btnTabPowertrain; }
    const RetroButton& tabChassisButton() const { return m_btnTabChassis; }
    const RetroButton& upgradeButton(int idx) const {
        return m_btnUpgrades[std::clamp(idx, 0, static_cast<int>(Core::ProfileManager::UPGRADE_COUNT) - 1)];
    }

private:
    int m_width;
    int m_height;
    float m_animTime;
    float m_carBounceY;
    float m_carBounceVel;
    int m_flashCardIdx;
    float m_flashTimer;

    Physics::VehicleType m_viewedVehicle;
    int m_activeTab;    // 0 = Powertrain & Traction, 1 = Handling & Chassis
    int m_navSection;   // 0 = Vehicle, 1 = Tuning, 2 = Upgrades
    bool m_multiplayerFlow = false;
    int m_activeRacer = 0;
    Physics::VehicleType m_p2Vehicle = Physics::VehicleType::OFFROADER;
    Physics::DriverType m_p2Driver = Physics::DriverType::BILL;
    std::function<void()> m_onUpgradePurchased;
    std::function<void()> m_onVehicleUnlocked;

    // Cached responsive layout metrics
    int m_headerX = 460;
    int m_headerY = 6;
    int m_headerW = 360;
    int m_headerH = 54;
    int m_coinX = 884;
    int m_coinY = 15;
    int m_coinW = 192;
    int m_coinH = 38;
    int m_showX = 174;
    int m_showY = 94;
    int m_showW = 560;
    int m_showH = 544;
    int m_rightX = 754;
    int m_rightW = 502;
    int m_rightPanelY = 130;
    int m_rightPanelH = 508;

    // Navigation & Actions
    RetroButton m_btnBack;
    RetroButton m_btnDrive;
    RetroButton m_btnToggleRacer;

    // Left Sidebar Navigation
    RetroButton m_btnNavVehicle;
    RetroButton m_btnNavTuning;
    RetroButton m_btnNavUpgrades;

    // Vehicle Carousel
    RetroButton m_btnPrevVeh;
    RetroButton m_btnNextVeh;
    RetroButton m_btnUnlockVeh;

    // Driver Carousel
    RetroButton m_btnPrevDriver;
    RetroButton m_btnNextDriver;

    // Tuning Category Tabs
    RetroButton m_btnTabPowertrain;
    RetroButton m_btnTabChassis;

    // 8 Upgrade Buttons
    RetroButton m_btnUpgrades[Core::ProfileManager::UPGRADE_COUNT];

    void drawWorkshopBackdrop(Graphics::Framebuffer& fb);
    void drawVehicleShowcase(Graphics::Framebuffer& fb, const Core::ProfileManager& profile,
                             Physics::VehicleType displayVeh, Physics::DriverType displayDriver);
    void renderMobile(Graphics::Framebuffer& fb, Core::ProfileManager& profile);
};

} // namespace UI
