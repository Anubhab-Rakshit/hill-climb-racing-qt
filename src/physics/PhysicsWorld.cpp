#define _USE_MATH_DEFINES
#include "PhysicsWorld.h"
#include <cmath>
#include <algorithm>
#include <cstdio>

namespace Physics {

PhysicsWorld::PhysicsWorld()
    : m_isMultiplayer(false)
    , m_distance(0.0f)
    , m_coinsCollected(0)
    , m_flips(0)
    , m_totalAirTime(0.0f)
    , m_airTimer(0.0f)
    , m_wheelieTimer(0.0f)
    , m_cumulativeRotation(0.0f)
    , m_gameOver(false)
    , m_gameOverReason("")
    , m_distance2(0.0f)
    , m_flips2(0)
    , m_totalAirTime2(0.0f)
    , m_airTimer2(0.0f)
    , m_wheelieTimer2(0.0f)
    , m_cumulativeRotation2(0.0f)
    , m_gameOver2(false)
    , m_gameOverReason2("")
    , m_winner(0)
    , m_mpStatusMessage("")
    , m_lastClearedCheckpoint(0)
{
    m_vehicle.setUseBox2D(m_useBox2D);
    m_vehicle2.setUseBox2D(m_useBox2D);
}

void PhysicsWorld::setUseBox2D(bool enabled) {
    m_useBox2D = enabled;
    m_vehicle.setUseBox2D(enabled);
    m_vehicle2.setUseBox2D(enabled);
}

void PhysicsWorld::setCustomGravity(float g) {
    m_customGravity = g;
    m_vehicle.setCustomGravity(g);
    m_vehicle2.setCustomGravity(g);
}

void PhysicsWorld::setSuspStiffnessMultiplier(float m) {
    m_suspStiffnessMult = m;
    m_vehicle.setSuspStiffnessMultiplier(m);
    m_vehicle2.setSuspStiffnessMultiplier(m);
}

void PhysicsWorld::setSuspDampingMultiplier(float m) {
    m_suspDampingMult = m;
    m_vehicle.setSuspDampingMultiplier(m);
    m_vehicle2.setSuspDampingMultiplier(m);
}

void PhysicsWorld::setCustomTorqueMultiplier(float m) {
    m_customTorqueMult = m;
    m_vehicle.setCustomTorqueMultiplier(m);
    m_vehicle2.setCustomTorqueMultiplier(m);
}

void PhysicsWorld::setCustomFrictionMultiplier(float m) {
    m_customFrictionMult = m;
    m_vehicle.setCustomFrictionMultiplier(m);
    m_vehicle2.setCustomFrictionMultiplier(m);
}

void PhysicsWorld::setCustomAirGyroMultiplier(float m) {
    m_customAirGyroMult = m;
    m_vehicle.setCustomAirGyroMultiplier(m);
    m_vehicle2.setCustomAirGyroMultiplier(m);
}

void PhysicsWorld::setFuelBurnMultiplier(float m) {
    m_fuelBurnMult = m;
    m_vehicle.setFuelBurnMultiplier(m);
    m_vehicle2.setFuelBurnMultiplier(m);
}

void PhysicsWorld::setInfiniteFuel(bool inf) {
    m_infiniteFuel = inf;
    m_vehicle.setInfiniteFuel(inf);
    m_vehicle2.setInfiniteFuel(inf);
}

void PhysicsWorld::reset(const std::string& biomeId,
                         VehicleType vehicleType,
                         DriverType driverType,
                         bool isMultiplayer,
                         VehicleType vehicleType2,
                          DriverType driverType2,
                          float customStartX,
                          int level) {
    m_isMultiplayer = isMultiplayer;
    m_terrain.setBiome(biomeId, level);
    m_terrain.resetDeformation();
    m_itemsCollectedP1.assign(m_terrain.getItems().size(), false);
    m_itemsCollectedP2.assign(m_terrain.getItems().size(), false);

    // Player 1 Vehicle
    float startX1 = customStartX;
    float groundY1 = m_terrain.getHeight(startX1);
    m_vehicle.setVehicleType(vehicleType);
    m_vehicle.setDriverType(driverType);
    float restY1 = groundY1 + m_vehicle.suspRestLength() + m_vehicle.wheelRadius() - m_vehicle.rearMountOffset().y;
    m_vehicle.reset(startX1, restY1);
    m_vehicle.setCustomGravity(m_customGravity);
    m_vehicle.setSuspStiffnessMultiplier(m_suspStiffnessMult);
    m_vehicle.setSuspDampingMultiplier(m_suspDampingMult);
    m_vehicle.setCustomTorqueMultiplier(m_customTorqueMult);
    m_vehicle.setCustomFrictionMultiplier(m_customFrictionMult);
    m_vehicle.setCustomAirGyroMultiplier(m_customAirGyroMult);
    m_vehicle.setFuelBurnMultiplier(m_fuelBurnMult);
    m_vehicle.setInfiniteFuel(m_infiniteFuel);

    m_distance = 0.0f;
    m_coinsCollected = 0;
    m_flips = 0;
    m_totalAirTime = 0.0f;
    m_lastClearedCheckpoint = 0;
    m_airTimer = 0.0f;
    m_wheelieTimer = 0.0f;
    m_cumulativeRotation = 0.0f;
    m_lastAirAngle1 = 0.0f;
    m_wasAirborne1 = false;
    m_gameOver = false;
    m_gameOverReason = "";
    m_deformAccum = 0.0f;
    m_hazardTime = 0.0f;

    // Player 2 Vehicle (Multiplayer)
    if (m_isMultiplayer) {
        float startX2 = 8.5f;
        float groundY2 = m_terrain.getHeight(startX2);
        m_vehicle2.setVehicleType(vehicleType2);
        m_vehicle2.setDriverType(driverType2);
        float restY2 = groundY2 + m_vehicle2.suspRestLength() + m_vehicle2.wheelRadius() - m_vehicle2.rearMountOffset().y;
        m_vehicle2.reset(startX2, restY2);
        m_vehicle2.setCustomGravity(m_customGravity);
        m_vehicle2.setSuspStiffnessMultiplier(m_suspStiffnessMult);
        m_vehicle2.setSuspDampingMultiplier(m_suspDampingMult);
        m_vehicle2.setCustomTorqueMultiplier(m_customTorqueMult);
        m_vehicle2.setCustomFrictionMultiplier(m_customFrictionMult);
        m_vehicle2.setCustomAirGyroMultiplier(m_customAirGyroMult);
        m_vehicle2.setFuelBurnMultiplier(m_fuelBurnMult);
        m_vehicle2.setInfiniteFuel(m_infiniteFuel);

        m_distance2 = 0.0f;
        m_lastClearedCheckpoint2 = 0;
        m_flips2 = 0;
        m_totalAirTime2 = 0.0f;
        m_airTimer2 = 0.0f;
        m_wheelieTimer2 = 0.0f;
        m_cumulativeRotation2 = 0.0f;
        m_lastAirAngle2 = 0.0f;
        m_wasAirborne2 = false;
        m_gameOver2 = false;
        m_gameOverReason2 = "";
        m_winner = 0;
        m_mpStatusMessage = "RACE STARTED!";
    }
}

void PhysicsWorld::step(float dt, const Core::ProfileManager& profile) {
    m_hazardTime += dt;
    if (!m_isMultiplayer) {
        // --- SINGLE PLAYER SIMULATION ---
        if (m_gameOver) {
            m_vehicle.applyInput(0.0f, 0.0f);
            m_vehicle.step(dt, m_terrain, profile);
            return;
        }

        m_vehicle.step(dt, m_terrain, profile);

        if (m_vehicle.isRearOnGround()) {
            m_terrain.applyWheelDeformation(m_vehicle.rearWheelPos().x, m_vehicle.rearWheelRadius(),
                                            m_vehicle.rearNormalForce(), m_vehicle.rearSlipSpeed(), dt);
        }
        if (m_vehicle.isFrontOnGround()) {
            m_terrain.applyWheelDeformation(m_vehicle.frontWheelPos().x, m_vehicle.frontWheelRadius(),
                                            m_vehicle.frontNormalForce(), m_vehicle.frontSlipSpeed(), dt);
        }

        m_deformAccum += dt;
        if (m_deformAccum >= 0.08f) {
            m_terrain.updateDeformation(m_deformAccum, m_vehicle.chassisPos().x - 60.0f, m_vehicle.chassisPos().x + 60.0f);
            m_deformAccum = 0.0f;
        }

        float currentX = m_vehicle.chassisPos().x;
        if (currentX > m_distance) {
            m_distance = currentX;
        }

        checkItemCollisions();
        checkHazardCollisionsForVehicle(m_vehicle, true);
        checkCheckpoints();
        updateStunts(dt);

        if (m_vehicle.isDriverDown()) {
            m_gameOver = true;
            m_gameOverReason = "DRIVER DOWN!";
        } else if (m_vehicle.isOutOfFuel() && m_vehicle.getSpeedKmh() < 0.5f) {
            m_gameOver = true;
            m_gameOverReason = "OUT OF FUEL!";
        }
    } else {
        // --- MULTIPLAYER HEAD-TO-HEAD RACE SIMULATION ---
        // Step Vehicle 1
        if (m_gameOver) {
            m_vehicle.applyInput(0.0f, 0.0f);
            m_vehicle.step(dt, m_terrain, profile);
        } else {
            m_vehicle.step(dt, m_terrain, profile);
            if (m_vehicle.isRearOnGround()) {
                m_terrain.applyWheelDeformation(m_vehicle.rearWheelPos().x, m_vehicle.rearWheelRadius(),
                                                m_vehicle.rearNormalForce(), m_vehicle.rearSlipSpeed(), dt);
            }
            if (m_vehicle.isFrontOnGround()) {
                m_terrain.applyWheelDeformation(m_vehicle.frontWheelPos().x, m_vehicle.frontWheelRadius(),
                                                m_vehicle.frontNormalForce(), m_vehicle.frontSlipSpeed(), dt);
            }
        }

        // Step Vehicle 2
        if (m_gameOver2) {
            m_vehicle2.applyInput(0.0f, 0.0f);
            m_vehicle2.step(dt, m_terrain, profile);
        } else {
            m_vehicle2.step(dt, m_terrain, profile);
            if (m_vehicle2.isRearOnGround()) {
                m_terrain.applyWheelDeformation(m_vehicle2.rearWheelPos().x, m_vehicle2.rearWheelRadius(),
                                                m_vehicle2.rearNormalForce(), m_vehicle2.rearSlipSpeed(), dt);
            }
            if (m_vehicle2.isFrontOnGround()) {
                m_terrain.applyWheelDeformation(m_vehicle2.frontWheelPos().x, m_vehicle2.frontWheelRadius(),
                                                m_vehicle2.frontNormalForce(), m_vehicle2.frontSlipSpeed(), dt);
            }
        }

        // Deformations
        m_deformAccum += dt;
        if (m_deformAccum >= 0.08f) {
            float minX = std::min(m_vehicle.chassisPos().x, m_vehicle2.chassisPos().x) - 40.0f;
            float maxX = std::max(m_vehicle.chassisPos().x, m_vehicle2.chassisPos().x) + 40.0f;
            m_terrain.updateDeformation(m_deformAccum, minX, maxX);
            m_deformAccum = 0.0f;
        }

        // Track distances
        if (m_vehicle.chassisPos().x > m_distance) m_distance = m_vehicle.chassisPos().x;
        if (m_vehicle2.chassisPos().x > m_distance2) m_distance2 = m_vehicle2.chassisPos().x;

        // Pickup collisions for both vehicles
        checkItemCollisionsForVehicle(m_vehicle, true);
        checkItemCollisionsForVehicle(m_vehicle2, false);
        checkHazardCollisionsForVehicle(m_vehicle, true);
        checkHazardCollisionsForVehicle(m_vehicle2, false);

        // Stunt evaluation for both
        updateStuntsForVehicle(m_vehicle, dt, m_airTimer, m_wheelieTimer, m_totalAirTime, m_cumulativeRotation, m_flips,
                               m_lastAirAngle1, m_wasAirborne1, true);
        updateStuntsForVehicle(m_vehicle2, dt, m_airTimer2, m_wheelieTimer2, m_totalAirTime2, m_cumulativeRotation2, m_flips2,
                               m_lastAirAngle2, m_wasAirborne2, false);

        // Check crash and fuel conditions
        if (!m_gameOver) {
            if (m_vehicle.isDriverDown()) {
                m_gameOver = true;
                m_gameOverReason = "P1 CRASHED!";
            } else if (m_vehicle.isOutOfFuel() && m_vehicle.getSpeedKmh() < 0.5f) {
                m_gameOver = true;
                m_gameOverReason = "P1 OUT OF FUEL!";
            }
        }

        if (!m_gameOver2) {
            if (m_vehicle2.isDriverDown()) {
                m_gameOver2 = true;
                m_gameOverReason2 = "P2 CRASHED!";
            } else if (m_vehicle2.isOutOfFuel() && m_vehicle2.getSpeedKmh() < 0.5f) {
                m_gameOver2 = true;
                m_gameOverReason2 = "P2 OUT OF FUEL!";
            }
        }

        // Evaluate race winner rules
        updateMultiplayerRules();
    }
}

void PhysicsWorld::updateMultiplayerRules() {
    const float FINISH_DISTANCE = m_finishDistance;

    // Slipstream / Rubberbanding Catch-up Logic
    if (m_rubberbandingEnabled && m_winner == 0) {
        if (m_distance < m_distance2 - 25.0f) {
            m_vehicle.setCustomTorqueMultiplier(m_customTorqueMult * 1.25f);
            m_vehicle2.setCustomTorqueMultiplier(m_customTorqueMult);
        } else if (m_distance2 < m_distance - 25.0f) {
            m_vehicle2.setCustomTorqueMultiplier(m_customTorqueMult * 1.25f);
            m_vehicle.setCustomTorqueMultiplier(m_customTorqueMult);
        } else {
            m_vehicle.setCustomTorqueMultiplier(m_customTorqueMult);
            m_vehicle2.setCustomTorqueMultiplier(m_customTorqueMult);
        }
    }

    // Check finish line crossing
    if (m_distance >= FINISH_DISTANCE && m_winner == 0) {
        m_winner = 1;
        m_mpStatusMessage = "PLAYER 1 WINS AT FINISH LINE!";
        return;
    }
    if (m_distance2 >= FINISH_DISTANCE && m_winner == 0) {
        m_winner = 2;
        m_mpStatusMessage = "PLAYER 2 WINS AT FINISH LINE!";
        return;
    }

    // Both stopped
    if (m_gameOver && m_gameOver2) {
        if (m_winner == 0) {
            if (m_distance > m_distance2 + 1.0f) {
                m_winner = 1;
                m_mpStatusMessage = "PLAYER 1 WINS ON DISTANCE!";
            } else if (m_distance2 > m_distance + 1.0f) {
                m_winner = 2;
                m_mpStatusMessage = "PLAYER 2 WINS ON DISTANCE!";
            } else {
                m_winner = 3;
                m_mpStatusMessage = "DEAD HEAT DRAW!";
            }
        }
        return;
    }

    // P1 eliminated, P2 still alive: let P2 keep driving to maximize distance or reach finish line
    if (m_gameOver && !m_gameOver2) {
        if (m_distance2 > m_distance) {
            int lead = static_cast<int>(m_distance2 - m_distance);
            m_mpStatusMessage = "P1 STOPPED | P2 LEADS (+" + std::to_string(lead) + "m)";
        } else {
            int toBeat = static_cast<int>(m_distance - m_distance2);
            m_mpStatusMessage = "P1 STOPPED | P2 NEEDS +" + std::to_string(toBeat) + "m";
        }
        return;
    }

    // P2 eliminated, P1 still alive: let P1 keep driving to maximize distance or reach finish line
    if (!m_gameOver && m_gameOver2) {
        if (m_distance > m_distance2) {
            int lead = static_cast<int>(m_distance - m_distance2);
            m_mpStatusMessage = "P2 STOPPED | P1 LEADS (+" + std::to_string(lead) + "m)";
        } else {
            int toBeat = static_cast<int>(m_distance2 - m_distance);
            m_mpStatusMessage = "P2 STOPPED | P1 NEEDS +" + std::to_string(toBeat) + "m";
        }
        return;
    }

    // Both active: display relative leader
    float delta = m_distance - m_distance2;
    if (std::abs(delta) < 2.5f) {
        m_mpStatusMessage = "NECK AND NECK!";
    } else if (delta > 0.0f) {
        m_mpStatusMessage = "P1 LEADS (+" + std::to_string(static_cast<int>(delta)) + "m)";
    } else {
        m_mpStatusMessage = "P2 LEADS (+" + std::to_string(static_cast<int>(-delta)) + "m)";
    }
}

void PhysicsWorld::checkItemCollisions() {
    checkItemCollisionsForVehicle(m_vehicle, true);
}

void PhysicsWorld::checkItemCollisionsForVehicle(Vehicle& veh, bool isP1) {
    Vec2 carPos = veh.chassisPos();
    Vec2 rwPos = veh.rearWheelPos();
    Vec2 fwPos = veh.frontWheelPos();
    float rwR = veh.rearWheelRadius();
    float fwR = veh.frontWheelRadius();
    auto& items = m_terrain.getItems();
    auto& collected = isP1 ? m_itemsCollectedP1 : m_itemsCollectedP2;
    if (collected.size() != items.size()) {
        collected.assign(items.size(), false);
    }

    // Swept bounding envelope incorporating vehicle wheelbase and trajectory step
    float minCarX = std::min({carPos.x, rwPos.x, fwPos.x, veh.prevChassisPos().x}) - 2.4f;
    float maxCarX = std::max({carPos.x, rwPos.x, fwPos.x, veh.prevChassisPos().x}) + 2.4f;

    for (size_t i = 0; i < items.size(); ++i) {
        if (!m_isMultiplayer && items[i].collected) continue;
        if (collected[i]) continue;
        float ix = items[i].position.x;
        float iy = items[i].position.y;
        if (ix < minCarX || ix > maxCarX) continue;

        // Proximity checks against:
        // 1. Chassis center (radius 3.0m)
        float dxC = ix - carPos.x;
        float dyC = iy - carPos.y;
        bool hitChassis = (dxC * dxC + dyC * dyC) < (3.0f * 3.0f);

        // 2. Rear Wheel (radius = wheel radius + 1.8m)
        float dxR = ix - rwPos.x;
        float dyR = iy - rwPos.y;
        float rR = rwR + 1.8f;
        bool hitRear = (dxR * dxR + dyR * dyR) < (rR * rR);

        // 3. Front Wheel (radius = wheel radius + 1.8m)
        float dxF = ix - fwPos.x;
        float dyF = iy - fwPos.y;
        float rF = fwR + 1.8f;
        bool hitFront = (dxF * dxF + dyF * dyF) < (rF * rF);

        // 4. Vehicle bounding box (catches items rolling directly under chassis or in swept area)
        float minY = std::min({rwPos.y - rwR, fwPos.y - fwR, carPos.y - 1.2f}) - 0.8f;
        float maxY = std::max({carPos.y + 2.4f, rwPos.y + 2.0f, fwPos.y + 2.0f});
        bool hitBox = (ix >= minCarX && ix <= maxCarX && iy >= minY && iy <= maxY);

        if (hitChassis || hitRear || hitFront || hitBox) {
            collected[i] = true;
            if (!m_isMultiplayer) {
                items[i].collected = true;
            }

            if (items[i].type == ItemType::FUEL_CANISTER) {
                veh.addFuel(100.0f);
                veh.addNitro(50.0f);
            } else {
                if (isP1) {
                    m_coinsCollected += items[i].value;
                }
            }
            if (m_isMultiplayer) {
                if (m_onLocalItem) {
                    m_onLocalItem(items[i].type, items[i].value, isP1);
                }
            } else if (m_onItem && isP1) {
                m_onItem(items[i].type, items[i].value, static_cast<int>(i));
            }
        }
    }
}

void PhysicsWorld::checkHazardCollisionsForVehicle(Vehicle& veh, bool isP1) {
    if (veh.isDriverDown() || veh.hazardCooldown() > 0.0f) return;
    const auto& hazards = m_terrain.hazards();
    if (hazards.empty()) return;

    const float carX = veh.chassisPos().x;
    const float carY = veh.chassisPos().y;
    const float groundY = m_terrain.getHeight(carX);
    const float clearance = carY - groundY;

    for (const auto& h : hazards) {
        if (std::abs(carX - h.x) > (h.width * 0.55f + 0.9f)) continue;
        bool warning = false;
        bool active = false;
        float intensity = 0.0f;
        h.evalState(m_hazardTime, warning, active, intensity);
        if (!active) continue;

        if (h.type == HazardType::VOLCANO_ERUPTION) {
            float plumeTop = h.height * std::max(0.25f, intensity);
            if (clearance <= plumeTop + 0.8f) {
                veh.applyHazardStrike(4.0f, 18.0f, 4.2f, 1.8f);
                if (isP1 && m_onStunt) {
                    m_onStunt("CHARRED BY LAVA ERUPTION!", 0);
                }
                return;
            }
        } else if (h.type == HazardType::NEON_SPIKES) {
            if (clearance <= 1.35f) {
                veh.applyHazardStrike(2.2f, 14.0f, 4.8f, -2.6f);
                if (isP1 && m_onStunt) {
                    m_onStunt("CYBER SPIKE HIT!", 0);
                }
                return;
            }
        } else if (h.type == HazardType::NEON_THUNDER) {
            veh.applyHazardStrike(3.5f, 16.0f, 2.5f, 3.2f);
            if (isP1 && m_onStunt) {
                m_onStunt("THUNDERBOLT SHOCK!", 0);
            }
            return;
        }
    }
}

void PhysicsWorld::checkCheckpoints() {
    checkCheckpointsForVehicle(m_vehicle, m_lastClearedCheckpoint, true);
    if (m_isMultiplayer) {
        checkCheckpointsForVehicle(m_vehicle2, m_lastClearedCheckpoint2, false);
    }

    // Trophy Competition Finish Line
    float carX = m_vehicle.chassisPos().x;
    if (carX >= m_finishDistance && !m_gameOver && m_finishDistance < 90000.0f) {
        m_gameOver = true;
        m_gameOverReason = "FINISH LINE!";
        CheckpointInfo finishCp;
        finishCp.name = "TROPHY FINISH LINE!";
        finishCp.index = 99;
        finishCp.distance = m_finishDistance;
        finishCp.coinReward = 2500;
        finishCp.isFinishLine = true;
        if (m_onCheckpoint) {
            m_onCheckpoint(finishCp);
        }
    }
}

void PhysicsWorld::checkCheckpointsForVehicle(Vehicle& veh, int& lastCp, bool isP1) {
    const auto& checkpoints = m_terrain.getCheckpoints();
    float carX = veh.chassisPos().x;

    for (const auto& cp : checkpoints) {
        if (carX >= cp.distance && lastCp < cp.index) {
            lastCp = cp.index;
            if (isP1) {
                m_coinsCollected += cp.coinReward;
                if (m_onCheckpoint) {
                    m_onCheckpoint(cp);
                }
            }
        }
    }
}

void PhysicsWorld::updateStunts(float dt) {
    updateStuntsForVehicle(m_vehicle, dt, m_airTimer, m_wheelieTimer, m_totalAirTime, m_cumulativeRotation, m_flips,
                           m_lastAirAngle1, m_wasAirborne1, true);
}

void PhysicsWorld::updateStuntsForVehicle(Vehicle& veh, float dt, float& airTimer, float& wheelieTimer,
                                         float& totalAirTime, float& cumulativeRotation, int& flips,
                                         float& lastChassisAngle, bool& wasAirborne,
                                         bool isP1) {
    bool isAirborne = veh.isAirborne();

    if (isAirborne) {
        wheelieTimer = 0.0f;
        airTimer += dt;
        totalAirTime += dt;

        float currentAngle = veh.chassisAngle();
        if (!wasAirborne) {
            // First tick becoming airborne: sync starting reference angle exactly
            lastChassisAngle = currentAngle;
            cumulativeRotation = 0.0f;
            wasAirborne = true;
        } else {
            // Compute shortest angular displacement in (-pi, pi] to track continuous rotation
            float deltaTheta = std::remainder(currentAngle - lastChassisAngle, 2.0f * static_cast<float>(M_PI));
            cumulativeRotation += deltaTheta;
            lastChassisAngle = currentAngle;
        }

        const float kTwoPi = 2.0f * static_cast<float>(M_PI);

        // Check for 360-degree Backflip (Counter-clockwise rotation in physics coordinates)
        while (cumulativeRotation >= kTwoPi) {
            flips++;
            cumulativeRotation -= kTwoPi;
            veh.addFuel(15.0f); // Bonus fuel reward for daring stunts!
            veh.addNitro(30.0f);
            if (isP1) {
                m_coinsCollected += 1000;
                if (m_onStunt) {
                    m_onStunt("BACKFLIP! +15% FUEL +30% NOS", 1000);
                }
            }
        }
        // Check for 360-degree Frontflip (Clockwise rotation in physics coordinates)
        while (cumulativeRotation <= -kTwoPi) {
            flips++;
            cumulativeRotation += kTwoPi;
            veh.addFuel(20.0f); // Bonus fuel reward for frontflip!
            veh.addNitro(40.0f);
            if (isP1) {
                m_coinsCollected += 1500;
                if (m_onStunt) {
                    m_onStunt("FRONTFLIP! +20% FUEL +40% NOS", 1500);
                }
            }
        }
    } else {
        wasAirborne = false;
        // Air Time landing bonus
        if (airTimer >= 1.2f && isP1) {
            int airBonus = static_cast<int>(airTimer * 180.0f);
            m_coinsCollected += airBonus;
            veh.addNitro(airTimer * 10.0f);
            if (m_onStunt) {
                char buf[48];
                std::snprintf(buf, sizeof(buf), "AIR TIME: %.1fs +NOS", airTimer);
                m_onStunt(buf, airBonus);
            }
        }
        airTimer = 0.0f;
        cumulativeRotation = 0.0f;

        // Wheelie Stunt Detection: driving on rear wheel only at speed
        if (veh.isRearOnGround() && !veh.isFrontOnGround() && veh.getSpeedKmh() > 18.0f) {
            wheelieTimer += dt;
            if (wheelieTimer >= 1.2f) {
                veh.addFuel(8.0f);
                veh.addNitro(20.0f);
                if (isP1) {
                    m_coinsCollected += 400;
                    if (m_onStunt) {
                        m_onStunt("WHEELIE! +8% FUEL +20% NOS", 400);
                    }
                }
                wheelieTimer = 0.0f;
            }
        } else {
            wheelieTimer = 0.0f;
        }
    }
}

} // namespace Physics
