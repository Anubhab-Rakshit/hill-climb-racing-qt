#pragma once

#include "PhysicsTypes.h"
#include "SurfaceMaterial.h"
#include "TerrainConfig.h"
#include "TrackRecipe.h"
#include <string>
#include <vector>

namespace Physics {

enum class ItemType {
    COIN_BRONZE,
    COIN_SILVER,
    COIN_GOLD,
    FUEL_CANISTER
};

struct WorldItem {
    Vec2 position;
    ItemType type;
    int value = 0;
    bool collected = false;
};

struct MilestoneSign {
    Vec2 position;
    int distanceMeters = 0;
    bool isCheckpoint = false;
    std::string checkpointName;
    int checkpointIndex = 0;
    bool isFinishLine = false;
};

struct TerrainDeformation {
    float compression = 0.0f;     // physical surface depression [0.0, 0.06] meters
    float grassFlattening = 0.0f; // [0.0, 1.0] grass bent/trampled flat
    float grassTear = 0.0f;       // [0.0, 1.0] grass torn away, exposing dark fertile soil/loam
    float age = 0.0f;             // seconds since wheel contact
};

/**
 * @brief Continuous Procedural Terrain, Dynamic Difficulty, and Validated Item Generator.
 * Provides height, slope, normal vectors, dynamic terrain surface deformation, progressive fuel placement, and checkpoint gates.
 */
class Terrain {
public:
    Terrain();

    void setBiome(const std::string& biomeId, int level = 0);
    void setTestIncline(float angleDeg);
    void setTestEnvironment(float gravity, float airDensity);
    void setTestSurface(SurfaceType type);
    void clearTestSurface();
    const std::string& getBiome() const { return m_biomeId; }
    int level() const { return m_level; }
    const BiomeSpec& getBiomeSpec() const { return m_spec; }
    const TrackRecipe& getTrackRecipe() const { return m_recipe; }
    float getTrackLength() const { return m_recipe.length; }

    float getBaseHeight(float x) const;
    float getHeight(float x) const;
    float getSlope(float x) const;
    Vec2 getNormal(float x) const;

    // Dynamic Terrain Deformation API
    TerrainDeformation getDeformation(float x) const;
    void applyWheelDeformation(float wheelX, float wheelRadius, float normalForce, float slipSpeed, float dt);
    void updateDeformation(float dt, float activeMinX, float activeMaxX);
    void resetDeformation();

    float getFriction() const { return m_friction; }
    float getFrictionAt(float x) const;
    SurfaceProperties getSurfaceAt(float x) const;
    SurfaceType getSurfaceTypeAt(float x) const { return getSurfaceAt(x).type; }
    void setFriction(float f) { m_friction = f; }
    float getGravity() const { return m_gravity; }
    float getAirDensity() const { return m_airDensity; }

    const std::vector<WorldItem>& getItems() const { return m_items; }
    std::vector<WorldItem>& getItems() { return m_items; }

    const std::vector<MilestoneSign>& getMilestones() const { return m_milestones; }
    const std::vector<CheckpointInfo>& getCheckpoints() const { return m_spec.checkpoints; }
    const CheckpointInfo* getNextCheckpoint(float currentDist) const;

    void collectItem(size_t index);
    void reset();

    float getDifficultyFactor(float x) const;

private:
    std::string m_biomeId;
    int m_level = 0;
    BiomeSpec m_spec;
    TrackRecipe m_recipe;
    float m_friction;
    float m_gravity;
    float m_airDensity = 1.0f;
    bool m_hasSurfaceOverride = false;
    SurfaceType m_surfaceOverride = SurfaceType::GRASS;
    std::vector<WorldItem> m_items;
    std::vector<MilestoneSign> m_milestones;

    static constexpr float DEFORM_MIN_X = -50.0f;
    static constexpr float DEFORM_DX = 0.05f;
    static constexpr size_t DEFORM_SAMPLES = 102000;
    std::vector<TerrainDeformation> m_deformGrid;
    std::vector<float> m_baseHeightCache;
    int m_modifiedMinIdx = static_cast<int>(DEFORM_SAMPLES);
    int m_modifiedMaxIdx = -1;

    float computeRawBaseHeight(float x) const;
    void spawnItems();
};

} // namespace Physics
