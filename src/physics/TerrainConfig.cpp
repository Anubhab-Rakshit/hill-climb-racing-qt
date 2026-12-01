#include "TerrainConfig.h"
#include "Terrain.h"
#include <cmath>
#include <algorithm>
#include <map>
#include <sstream>

namespace Physics {

static const std::vector<BiomeSpec> s_biomes = {
    // 1. COUNTRYSIDE (Signature Lush Green Hills)
    {
        "countryside",
        "COUNTRYSIDE",
        "Smooth Rolling Grass Hills & Scenic Meadows",
        "desert",
        0, // Free starter
        9.81f,  // 1.0G
        1.25f,  // Firm grass traction
        1.00f,  // 1.0x Earth sea-level atmosphere
        0.95f,  // Smooth approachable countryside rolling hills
        1.0f,
        // Sky & Parallax Colors
        0xFF42A5F5, 0xFFBBDEFB, 0xFF3E5062,
        // Surface & Strata Colors
        0xFF81C784, 0xFF43A047, 0xFF2E7D32, 0xFF5D4037, 0xFF3E2723,
        {
            {1, 250.0f, "THE FOOTHILLS", "Gentle Rolling Crests", 500, false},
            {2, 550.0f, "SKI JUMP MEADOWS", "High-Speed Launch Ramps", 1000, false},
            {3, 900.0f, "TECHNICAL MOGULS", "Rhythm Washboard Bumps", 1800, false},
            {4, 1300.0f, "MOUNTAIN WALL", "Steep Sustained Incline", 2800, false},
            {5, 1750.0f, "COUNTRYSIDE CLEARED", "Grand Finale & Desert Unlock!", 5000, true}
        }
    },

    // 2. DESERT DUNES (High-Friction Sand & Sharp Slip-Faces)
    {
        "desert",
        "DESERT DUNES",
        "Asymmetric Windward Sand Dunes & High-Friction Traction",
        "mountain",
        1500,
        9.81f,  // 1.0G
        1.45f,  // High sand traction as requested
        0.95f,  // Dry arid atmosphere
        1.15f,
        1.05f,
        // Sky & Parallax Colors
        0xFFC95B24, 0xFFFFB74D, 0xFFBF6E34,
        // Surface & Strata Colors
        0xFFFFF59D, 0xFFFFD54F, 0xFFFFA000, 0xFFFF8F00, 0xFFD84315,
        {
            {1, 250.0f, "SHIFTING SANDS", "Windward Dune Entry", 700, false},
            {2, 550.0f, "SLIP-FACE RIDGES", "Sharp Crest Drops", 1200, false},
            {3, 900.0f, "SAHARA CANYONS", "Deep Sandy Gullies", 2200, false},
            {4, 1300.0f, "DUST DEVIL PASS", "Long Climbing Dunes", 3200, false},
            {5, 1750.0f, "DESERT CONQUERED", "Dune Master & Mountain Unlock!", 6000, true}
        }
    },

    // 3. MOUNTAIN RIDGE (Steep Bouncy Craggy Alpine Ascents)
    {
        "mountain",
        "MOUNTAIN RIDGE",
        "Steep Rocky Crags & Bouncy Alpine Ascents",
        "moon",
        3500,
        9.81f,  // 1.0G
        1.20f,  // Rocky granite grip
        0.85f,  // Thin high-altitude alpine air
        1.40f,  // Steeper climbs
        1.15f,
        // Sky & Parallax Colors
        0xFF192532, 0xFF455A64, 0xFF263238,
        // Surface & Strata Colors
        0xFFECEFF1, 0xFF78909C, 0xFF546E7A, 0xFF37474F, 0xFF212121,
        {
            {1, 250.0f, "ROCKY FOOTHILLS", "Craggy Boulder Fields", 1000, false},
            {2, 550.0f, "TIMBERLINE CHASM", "Alpine Steps & Leaps", 1800, false},
            {3, 900.0f, "THE NEEDLE PEAK", "Jagged Vertical Climbs", 2800, false},
            {4, 1300.0f, "AVALANCHE GORGE", "Severe Boulder Steps", 4000, false},
            {5, 1750.0f, "SUMMIT CLEARED", "Mountain Legend & Moon Unlock!", 8000, true}
        }
    },

    // 5. THE MOON (Low-Gravity Floaty Craters & Stunt Launchpads)
    {
        "moon",
        "THE MOON",
        "Ultra-Low Gravity Lunar Impact Basins",
        "volcano",
        5000,
        1.62f,  // 0.16G Lunar gravity
        1.15f,  // Regolith grip
        0.00f,  // Strict 0.0x Lunar vacuum (no air resistance / no aero damping)
        1.40f,
        0.85f,  // Longer wavelengths for floaty low-g flight
        // Sky & Parallax Colors
        0xFF050811, 0xFF141C2B, 0xFF192230,
        // Surface & Strata Colors
        0xFFFFFFFF, 0xFFECEFF1, 0xFFCFD8DC, 0xFF90A4AE, 0xFF455A64,
        {
            {1, 250.0f, "SEA OF TRANQUILITY", "Gentle Lunar Rolling Dust", 1200, false},
            {2, 550.0f, "IMPACT BASIN", "Wide Zero-G Craters", 2000, false},
            {3, 900.0f, "APENNINE RIDGE", "Massive Launch Mounds", 3200, false},
            {4, 1300.0f, "FAR SIDE CANYONS", "Deep Lunar Rifts", 4500, false},
            {5, 1750.0f, "MOON BASE ALPHA", "Lunar Champion & Inferno Unlock!", 10000, true}
        }
    },

    // 5. INFERNO PEAKS (Heavy Volcanic Basalt & Magma Calderas)
    {
        "volcano",
        "INFERNO PEAKS",
        "Dense Gravitational Basalt & Molten Calderas",
        "neon",
        7000,
        11.50f, // 1.17G Dense planetary gravity
        1.30f,  // Basalt grip
        1.10f,  // Dense volcanic smog & ash
        1.45f,
        1.20f,
        // Sky & Parallax Colors
        0xFF210808, 0xFF5D1010, 0xFF3E0A0A,
        // Surface & Strata Colors
        0xFFFF8A80, 0xFFD32F2F, 0xFF7F0000, 0xFF3E0000, 0xFF1B0000,
        {
            {1, 250.0f, "OBSIDIAN TRAIL", "Hardened Basalt Floor", 1500, false},
            {2, 550.0f, "MAGMA VENT STEPS", "Thermal Shock Rises", 2500, false},
            {3, 900.0f, "CALDERA ASCENT", "Steep Heavy-Gravity Walls", 3800, false},
            {4, 1300.0f, "SULPHUR ESCARPMENT", "Irregular Basalt Ledges", 5000, false},
            {5, 1750.0f, "INFERNO CONQUERED", "Volcano Mastered!", 12000, true}
        }
    },

    // 6. NEON HIGHWAY (Synthwave Cyberpunk Grid - Hardest Boss Terrain)
    {
        "neon",
        "NEON HIGHWAY",
        "Low-Gravity High-Friction Synthwave Grid with Spikes & Thunder",
        "",
        6000,
        5.80f,  // Low gravity + high friction boss track
        1.55f,  // High-grip synth track
        0.90f,
        1.25f,
        1.10f,
        // Sky & Parallax Colors
        0xFF120024, 0xFF4A0E4E, 0xFF240038,
        // Surface & Strata Colors (Glowing Neon Cyan, Vibrant Pink, Deep Synth Violet)
        0xFF00E5FF, 0xFFFF007F, 0xFF7928CA, 0xFF1F0038, 0xFF0A0014,
        {
            {1, 250.0f, "CYBER GRID ENTRY", "Laser-Etched Highway", 1500, false},
            {2, 550.0f, "SYNTHWAVE RAMPS", "Glowing Hyperspace Launchers", 2500, false},
            {3, 900.0f, "DIGITAL CHASM", "High-Voltage Overpass", 3800, false},
            {4, 1300.0f, "NEON PEAK SKYLINE", "Downtown Cyber Ascent", 5000, false},
            {5, 1750.0f, "GRID FINALE", "Neon Grand Champion!", 14000, true}
        }
    }
};

const BiomeSpec& BiomeRegistry::getBiome(const std::string& id) {
    if (id == "lanka") {
        static const BiomeSpec s_lankaBiome = {
            "lanka",
            "GOLDEN LANKA",
            "Ramayana Special Event: Forest -> Sands -> Setu Bridge -> Fire -> Citadel",
            "",
            0,
            9.40f,
            1.28f,
            1.00f,
            1.10f,
            1.10f,
            0xFF280B12, 0xFFE65100, 0xFF4A1418,
            0xFFFFD54F, 0xFFE65100, 0xFF6D4C41, 0xFF3E2723, 0xFF1A0E0A,
            {
                {1, 400.0f,  "VANARASENA FOREST", "Crossed Pastoral Approach", 2000, false},
                {2, 800.0f,  "RAMESWARAM SHORE", "Crossed Desert Coast", 3500, false},
                {3, 1200.0f, "SETU ROCK BRIDGE", "Reached Lanka Crossing", 5000, false},
                {4, 1600.0f, "RING OF FIRE", "Passed Volcanic Citadel", 7500, false},
                {5, 2000.0f, "GOLDEN LANKA", "Mata Sita Rescued!", 25000, true}
            }
        };
        return s_lankaBiome;
    }
    for (const auto& b : s_biomes) {
        if (b.id == id) return b;
    }
    return s_biomes[0];
}

const std::vector<BiomeSpec>& BiomeRegistry::getAllBiomes() {
    return s_biomes;
}

bool BiomeRegistry::exists(const std::string& id) {
    if (id == "lanka") return true;
    for (const auto& b : s_biomes) {
        if (b.id == id) return true;
    }
    return false;
}

const LevelSpec& BiomeRegistry::getLevelSpec(const std::string& biomeId, int levelIndex) {
    static std::map<std::string, std::vector<LevelSpec>> s_levels;
    auto it = s_levels.find(biomeId);
    if (it == s_levels.end()) {
        const BiomeSpec& biome = getBiome(biomeId);
        static const float kLengths[5] = {550.0f, 750.0f, 1000.0f, 1300.0f, 1650.0f};
        std::vector<LevelSpec> levels;
        const int count = std::min(5, static_cast<int>(biome.checkpoints.size()));
        for (int level = 1; level <= count; ++level) {
            const CheckpointInfo& cp = biome.checkpoints[level - 1];
            LevelSpec spec;
            spec.levelIndex = level;
            spec.name = cp.name;
            spec.subtitle = cp.subtitle;
            spec.lengthMeters = kLengths[level - 1];
            spec.completionRewardCoins = cp.coinReward;
            spec.checkpoints.push_back({1, spec.lengthMeters * 0.34f, "CHECKPOINT 1", "First Split", 0, false});
            spec.checkpoints.push_back({2, spec.lengthMeters * 0.67f, "CHECKPOINT 2", "Second Split", 0, false});
            spec.checkpoints.push_back({3, spec.lengthMeters, cp.name, cp.subtitle, cp.coinReward, true});
            levels.push_back(spec);
        }
        it = s_levels.emplace(biomeId, std::move(levels)).first;
    }
    if (levelIndex >= 1 && levelIndex <= static_cast<int>(it->second.size())) {
        return it->second[levelIndex - 1];
    }
    static LevelSpec fallback{1, "LEVEL 1", "Stage Course", 600.0f, 2000, {}};
    return fallback;
}

TerrainValidator::ValidationResult TerrainValidator::validateBiome(const std::string& biomeId) {
    Terrain terrain;
    terrain.setBiome(biomeId);

    ValidationResult result;
    std::ostringstream ss;
    ss << "=== TERRAIN VALIDATION REPORT FOR: " << biomeId << " ===\n";

    const float trackLength = terrain.getTrackLength();
    float maxUphill = 0.0f;
    float maxDownhill = 0.0f;
    for (float x = 0.0f; x <= trackLength; x += 0.5f) {
        float slope = terrain.getSlope(x);
        float deg = std::abs(std::atan(slope) * (180.0f / 3.14159265f));
        if (slope > 0.0f && deg > maxUphill) maxUphill = deg;
        if (slope < 0.0f && deg > maxDownhill) maxDownhill = deg;
    }
    result.maxUphillSlopeDeg = maxUphill;
    result.maxDownhillSlopeDeg = maxDownhill;

    // Standard vehicle climbing threshold: max slope must not exceed 38 degrees
    if (maxUphill > 38.0f) {
        result.valid = false;
        ss << "FAIL: Max uphill slope (" << maxUphill << " deg) exceeds climb limit (38 deg)!\n";
    } else {
        ss << "PASS: Max uphill slope (" << maxUphill << " deg) is safely climbable.\n";
    }

    // 2. Scan fuel canisters
    const auto& items = terrain.getItems();
    std::vector<float> fuelXs;
    for (const auto& item : items) {
        if (item.type == ItemType::FUEL_CANISTER) {
            fuelXs.push_back(item.position.x);
            // Verify stability of fuel placement. HCR-style cans are valid on moderate
            // hills; only very steep faces (>26.6 degrees) are considered unstable.
            float slopeAtFuel = std::abs(terrain.getSlope(item.position.x));
            if (slopeAtFuel > 0.50f) {
                result.valid = false;
                ss << "FAIL: Fuel at x=" << item.position.x << " sits on steep slope (" << slopeAtFuel << ")!\n";
            }
        }
    }
    result.fuelCanisterCount = static_cast<int>(fuelXs.size());

    // 3. Verify maximum distance between consecutive fuels
    float maxInterval = 0.0f;
    float prevX = 0.0f;
    for (float fx : fuelXs) {
        float interval = fx - prevX;
        if (interval > maxInterval) maxInterval = interval;
        prevX = fx;
    }
    result.maxFuelIntervalMeters = maxInterval;

    // Fuel capacity is 100 units; at full throttle average drain is ~4.7 units/sec.
    // At minimum climbing speed 10 m/s, max safe distance is ~165 meters.
    if (maxInterval > 165.0f) {
        result.valid = false;
        ss << "FAIL: Max fuel interval (" << maxInterval << "m) exceeds safe limit (165m)!\n";
    } else {
        ss << "PASS: Max fuel interval (" << maxInterval << "m) guarantees reachability.\n";
    }

    // 4. Physical fuel consumption simulation between each fuel pair
    float simFuel = 100.0f;
    float minRemaining = 100.0f;
    float currentX = 0.0f;
    size_t fuelIdx = 0;

    while (currentX < trackLength) {
        float dt = 0.05f;
        float slope = terrain.getSlope(currentX);
        // Vehicle speed modeled by grade resistance: calibrated frame speed (~10.5 m/s flat, ~6.6 m/s on climb)
        float speed = std::clamp(10.5f - slope * 7.2f, 5.4f, 14.4f);
        currentX += speed * dt;

        // Drain rate at full throttle (calibrated to match Vehicle fuel burn per meter)
        simFuel -= (1.2f + 3.5f) * 0.60f * dt;
        if (simFuel < minRemaining) minRemaining = simFuel;

        if (simFuel <= 0.0f) {
            result.valid = false;
            ss << "FAIL: Simulated run ran out of fuel at x=" << currentX << "m!\n";
            break;
        }

        // Collect fuel
        if (fuelIdx < fuelXs.size() && currentX >= fuelXs[fuelIdx]) {
            simFuel = 100.0f;
            fuelIdx++;
        }
    }
    result.minFuelRemainingPercent = minRemaining;

    if (minRemaining > 10.0f) {
        ss << "PASS: Simulated run completed " << trackLength << "m with min fuel buffer of " << minRemaining << "%.\n";
    } else if (result.valid) {
        ss << "WARN: Low fuel buffer (" << minRemaining << "%) but reachable.\n";
    }

    result.report = ss.str();
    return result;
}

} // namespace Physics
