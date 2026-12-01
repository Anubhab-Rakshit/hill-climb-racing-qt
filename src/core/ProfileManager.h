#pragma once

#include <string>
#include <map>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include "VehicleConfig.h"

namespace Core {

/**
 * @brief Manages player progression, multi-vehicle upgrades, coin economy, and persistence.
 */
class ProfileManager {
public:
    static constexpr int MAX_UPGRADE_LEVEL = 15;

    enum UpgradeType {
        UPGRADE_ENGINE = 0,
        UPGRADE_SUSPENSION,
        UPGRADE_TIRES,
        UPGRADE_COUNT
    };

    ProfileManager();
    ~ProfileManager();

    // Economy
    int coins() const { return m_isEvaluatorMode ? 999999 : m_coins; }
    void addCoins(int amount);
    bool spendCoins(int amount);

    // Vehicle Selection & Unlocking
    Physics::VehicleType selectedVehicle() const { return m_selectedVehicle; }
    void setSelectedVehicle(Physics::VehicleType type);
    bool isVehicleUnlocked(Physics::VehicleType type) const;
    void unlockVehicle(Physics::VehicleType type);
    bool unlockVehicleWithCoins(Physics::VehicleType type);
    int getVehicleUnlockCost(Physics::VehicleType type) const;

    // Driver Selection
    Physics::DriverType selectedDriver() const { return m_selectedDriver; }
    void setSelectedDriver(Physics::DriverType type);

    // Upgrades for Selected Vehicle (backward compatibility)
    int getUpgradeLevel(UpgradeType type) const;
    int getUpgradeCost(UpgradeType type) const;
    bool canAffordUpgrade(UpgradeType type) const;
    bool purchaseUpgrade(UpgradeType type);

    // Upgrades for Specific Vehicle
    int getUpgradeLevel(Physics::VehicleType vehicle, UpgradeType type) const;
    int getUpgradeCost(Physics::VehicleType vehicle, UpgradeType type) const;
    bool canAffordUpgrade(Physics::VehicleType vehicle, UpgradeType type) const;
    bool purchaseUpgrade(Physics::VehicleType vehicle, UpgradeType type);

    // In-memory baseline used by deterministic physics tests; does not touch saved profile.
    void resetUpgradesForTesting();

    // Physical Multipliers (Derived from upgrades)
    float getEngineTorqueMultiplier() const { return getEngineTorqueMultiplier(m_selectedVehicle); }
    float getEngineTorqueMultiplier(Physics::VehicleType vehicle) const;

    float getSuspensionStiffnessMultiplier() const { return getSuspensionStiffnessMultiplier(m_selectedVehicle); }
    float getSuspensionStiffnessMultiplier(Physics::VehicleType vehicle) const;

    float getTireGripMultiplier() const { return getTireGripMultiplier(m_selectedVehicle); }
    float getTireGripMultiplier(Physics::VehicleType vehicle) const;

    float get4wdTorqueSplit() const { return get4wdTorqueSplit(m_selectedVehicle); }
    float get4wdTorqueSplit(Physics::VehicleType vehicle) const;

    float getBrakingMultiplier() const { return getBrakingMultiplier(m_selectedVehicle); }
    float getBrakingMultiplier(Physics::VehicleType vehicle) const;

    float getTransmissionMultiplier() const { return getTransmissionMultiplier(m_selectedVehicle); }
    float getTransmissionMultiplier(Physics::VehicleType vehicle) const;

    float getChassisMassMultiplier() const { return getChassisMassMultiplier(m_selectedVehicle); }
    float getChassisMassMultiplier(Physics::VehicleType vehicle) const;

    float getDownforceMultiplier() const { return getDownforceMultiplier(m_selectedVehicle); }
    float getDownforceMultiplier(Physics::VehicleType vehicle) const;

    // High Scores & Stage Progression
    float getRecordDistance(const std::string& stageId) const;
    void recordDistance(const std::string& stageId, float distance);
    bool isStageUnlocked(const std::string& stageId) const;
    void unlockStage(const std::string& stageId);
    int getStageUnlockCost(const std::string& stageId) const;
    bool unlockStageWithCoins(const std::string& stageId);

    // Checkpoint & Level Progression
    int getStageCheckpointProgress(const std::string& stageId) const;
    void recordStageCheckpoint(const std::string& stageId, int checkpointIndex);
    bool isStageCompleted(const std::string& stageId) const;
    void setStageCompleted(const std::string& stageId, bool completed = true);

    int getStageLevelProgress(const std::string& stageId) const;
    void recordStageLevelCompleted(const std::string& stageId, int level);
    bool isStageLevelUnlocked(const std::string& stageId, int level) const;

    // 60-Level Solo Progression (50 normal + 10 Neon Boss)
    int soloLevel() const { return m_soloLevel; }
    void setSoloLevel(int level) { m_soloLevel = std::clamp(level, 1, 60); save(); }

    // Audio & Customization Settings
    float masterVolume() const { return m_masterVolume; }
    void setMasterVolume(float vol) { m_masterVolume = std::clamp(vol, 0.0f, 1.0f); save(); }
    float musicVolume() const { return m_musicVolume; }
    void setMusicVolume(float vol) { m_musicVolume = std::clamp(vol, 0.0f, 1.0f); save(); }
    float sfxVolume() const { return m_sfxVolume; }
    void setSfxVolume(float vol) { m_sfxVolume = std::clamp(vol, 0.0f, 1.0f); save(); }
    int selectedMusicTrack() const { return m_selectedMusicTrack; }
    void setSelectedMusicTrack(int idx) { m_selectedMusicTrack = std::clamp(idx, 0, 5); save(); }
    const std::string& customDriverName() const { return m_customDriverName; }
    void setCustomDriverName(const std::string& name);

    bool keepSignedIn() const { return m_keepSignedIn; }
    void setKeepSignedIn(bool keep) { m_keepSignedIn = keep; save(); }
    const std::string& savedAccountUser() const { return m_savedAccountUser; }
    void setSavedAccountUser(const std::string& user) { m_savedAccountUser = user; save(); }

    // Evaluator / Sandbox Showcase Mode
    bool isEvaluatorMode() const { return m_isEvaluatorMode; }
    void setEvaluatorMode(bool b);

    // Serialization
    void load();
    void save() const;
    void flushSaveNow() const;

private:
    int m_coins;
    Physics::VehicleType m_selectedVehicle;
    Physics::DriverType m_selectedDriver;
    int m_soloLevel = 1;
    bool m_isEvaluatorMode = false;

    float m_masterVolume = 1.0f;
    float m_musicVolume = 0.75f;
    float m_sfxVolume = 0.85f;
    int m_selectedMusicTrack = 0; // 0=Auto (Classic HCR + Neon), 1=Classic, 2=Neon, 3=Mario, 4=Doom, 5=Silent Hill
    std::string m_customDriverName = "DRIVER 01";
    bool m_keepSignedIn = false;
    std::string m_savedAccountUser;

    // Upgrade levels per vehicle: [VehicleType][UpgradeType]
    int m_upgradeLevels[static_cast<int>(Physics::VehicleType::COUNT)][UPGRADE_COUNT];
    bool m_vehicleUnlocked[static_cast<int>(Physics::VehicleType::COUNT)];

    std::map<std::string, float> m_stageRecords;
    std::map<std::string, bool> m_stageUnlocked;
    std::map<std::string, int> m_stageCheckpoints;
    std::map<std::string, bool> m_stageCompleted;
    std::map<std::string, int> m_stageLevelProgress;
    mutable bool m_saveDirty = false;
    mutable int64_t m_lastSaveMs = 0;
};

} // namespace Core
