#define _USE_MATH_DEFINES
#include "Vehicle.h"
#include "Box2DPhysics.h"
#include <cmath>
#include <algorithm>
#include <cstdio>

namespace Physics {


namespace {

constexpr float kPi = 3.14159265358979323846f;

inline Vec2 toVec2(const b2Vec2& v) { return Vec2(v.x, v.y); }

struct ImpactListener : public b2ContactListener {
    float maxImpact = 0.0f;

    void PreSolve(b2Contact* contact, const b2Manifold*) override {
        b2WorldManifold wm;
        contact->GetWorldManifold(&wm);

        b2Body* bodyA = contact->GetFixtureA()->GetBody();
        b2Body* bodyB = contact->GetFixtureB()->GetBody();
        b2Vec2 vA = bodyA->GetLinearVelocity();
        b2Vec2 vB = bodyB->GetLinearVelocity();
        float approach = -b2Dot(vB - vA, wm.normal);
        if (approach > maxImpact) {
            maxImpact = approach;
        }
    }
};

} // namespace

struct Vehicle::Box2DVehicleSim {
    Vehicle& owner;
    Box2DPhysics world;
    ImpactListener impactListener;

    b2Body* chassis = nullptr;
    b2Body* rearWheel = nullptr;
    b2Body* frontWheel = nullptr;
    b2WheelJoint* rearJoint = nullptr;
    b2WheelJoint* frontJoint = nullptr;
    b2Fixture* chassisHullFixture = nullptr;
    b2Fixture* driverHeadFixture = nullptr;
    b2Fixture* rearFixture = nullptr;
    b2Fixture* frontFixture = nullptr;

    float chassisCenterX = 0.0f;
    float chassisCenterY = 0.0f;
    float chassisHalfX = 0.0f;
    float chassisHalfY = 0.0f;

    float lastTerrainCenter = 0.0f;
    float terrainRebuildTimer = 0.0f;
    float appliedChassisMassMult = -1.0f;
    float appliedWheelFriction = -1.0f;
    float appliedSpringFreq = -1.0f;
    float appliedSpringDamp = -1.0f;

    explicit Box2DVehicleSim(Vehicle& v)
        : owner(v)
        , world(v.m_customGravity < -0.1f ? v.m_customGravity : -9.81f)
    {
        world.world().SetContactListener(&impactListener);
    }

    ~Box2DVehicleSim() {
        destroyBodies();
    }

    void destroyBodies() {
        if (rearJoint != nullptr) {
            world.world().DestroyJoint(rearJoint);
            rearJoint = nullptr;
        }
        if (frontJoint != nullptr) {
            world.world().DestroyJoint(frontJoint);
            frontJoint = nullptr;
        }
        if (rearWheel != nullptr) {
            world.world().DestroyBody(rearWheel);
            rearWheel = nullptr;
            rearFixture = nullptr;
        }
        if (frontWheel != nullptr) {
            world.world().DestroyBody(frontWheel);
            frontWheel = nullptr;
            frontFixture = nullptr;
        }
        if (chassis != nullptr) {
            world.world().DestroyBody(chassis);
            chassis = nullptr;
            chassisHullFixture = nullptr;
            driverHeadFixture = nullptr;
        }
        world.clearTerrain();
    }

    void buildTerrain(const Terrain& terrain, float centerX) {
        Box2DTerrainOptions options;
        options.startX = centerX - 80.0f;
        options.endX = centerX + 140.0f;
        options.sampleSpacing = 0.5f;
        options.friction = std::clamp(terrain.getFrictionAt(centerX), 0.2f, 1.5f);
        options.useMaterialFriction = true;
        world.createSolidTerrainCollider(terrain, options, 2.0f);
        lastTerrainCenter = centerX;
        terrainRebuildTimer = 0.0f;
    }

    void reset(const Terrain& terrain, float startX, float startY, float startAngle) {
        destroyBodies();
        world.resetAccumulator();
        world.setGravity(0.0f, owner.m_customGravity < -0.1f ? owner.m_customGravity : -terrain.getGravity());
        buildTerrain(terrain, startX);

        const VehicleConfig& cfg = owner.m_config;

        const float lxMin = -cfg.spriteAnchor.x / 80.25f;
        const float lxMax = (cfg.spriteWidth - cfg.spriteAnchor.x) / 80.25f;
        const float lyMax = cfg.spriteAnchor.y / 80.25f;
        const float lyMin = -(cfg.spriteHeight - cfg.spriteAnchor.y) / 80.25f;
        const float skidY = std::min(-0.06f, lyMin - 0.04f);

        chassisHalfX = std::max(0.25f, (lxMax - lxMin) * 0.5f);
        chassisHalfY = std::max(0.18f, (lyMax - skidY) * 0.5f);
        chassisCenterX = (lxMin + lxMax) * 0.5f;
        chassisCenterY = (skidY + lyMax) * 0.5f;

        b2BodyDef chassisDef;
        chassisDef.type = b2_dynamicBody;
        chassisDef.position.Set(startX, startY);
        chassisDef.angle = startAngle;
        chassisDef.allowSleep = true;
        chassisDef.bullet = true;
        chassisDef.linearDamping = 0.01f;
        chassisDef.angularDamping = 0.04f;
        chassis = world.world().CreateBody(&chassisDef);

        b2PolygonShape chassisShape;
        // Chamfered 8-vertex hull prevents flat-edge vertical balancing on nose/tail.
        const float bevelX = std::min(chassisHalfX * 0.30f, 0.28f);
        const float bevelY = std::min(chassisHalfY * 0.36f, 0.16f);
        b2Vec2 hullVerts[8] = {
            b2Vec2(chassisCenterX - chassisHalfX + bevelX, chassisCenterY - chassisHalfY),
            b2Vec2(chassisCenterX + chassisHalfX - bevelX, chassisCenterY - chassisHalfY),
            b2Vec2(chassisCenterX + chassisHalfX,          chassisCenterY - chassisHalfY + bevelY),
            b2Vec2(chassisCenterX + chassisHalfX,          chassisCenterY + chassisHalfY - bevelY),
            b2Vec2(chassisCenterX + chassisHalfX - bevelX, chassisCenterY + chassisHalfY),
            b2Vec2(chassisCenterX - chassisHalfX + bevelX, chassisCenterY + chassisHalfY),
            b2Vec2(chassisCenterX - chassisHalfX,          chassisCenterY + chassisHalfY - bevelY),
            b2Vec2(chassisCenterX - chassisHalfX,          chassisCenterY - chassisHalfY + bevelY)
        };
        chassisShape.Set(hullVerts, 8);

        b2FixtureDef chassisFixture;
        chassisFixture.shape = &chassisShape;
        chassisFixture.density = 1.0f;
        chassisFixture.friction = 0.18f;
        chassisFixture.restitution = 0.02f;
        chassisHullFixture = chassis->CreateFixture(&chassisFixture);

        // Per-vehicle driver head sensor positioned from seat/roof geometry.
        b2CircleShape headShape;
        const float headLocalY = std::max(cfg.driverSeatOffset.y + 0.20f, lyMax - 0.04f);
        headShape.m_p.Set(cfg.driverSeatOffset.x, headLocalY);
        headShape.m_radius = 0.19f;

        b2FixtureDef headFixtureDef;
        headFixtureDef.shape = &headShape;
        headFixtureDef.density = 0.0f;
        headFixtureDef.isSensor = true;
        driverHeadFixture = chassis->CreateFixture(&headFixtureDef);

        b2MassData chassisMassData;
        chassisMassData.mass = cfg.mass;
        chassisMassData.center = b2Vec2(chassisCenterX, chassisCenterY);
        chassisMassData.I = cfg.inertia;
        chassis->SetMassData(&chassisMassData);

        const float cosA = std::cos(startAngle);
        const float sinA = std::sin(startAngle);
        const b2Vec2 down(sinA, -cosA);

        auto createWheel = [&](const Vec2& mountOffset, float restLength,
                               b2Body*& wheelBody, b2Fixture*& wheelFixture) {
            const b2Vec2 mount(startX + (mountOffset.x * cosA - mountOffset.y * sinA),
                               startY + (mountOffset.x * sinA + mountOffset.y * cosA));
            const b2Vec2 wheelPos = mount + restLength * down;

            b2BodyDef wheelDef;
            wheelDef.type = b2_dynamicBody;
            wheelDef.position = wheelPos;
            wheelDef.angle = 0.0f;
            wheelDef.allowSleep = true;
            wheelDef.bullet = true;
            wheelBody = world.world().CreateBody(&wheelDef);

            b2CircleShape wheelShape;
            wheelShape.m_radius = cfg.wheelRadius;

            b2FixtureDef wheelFixtureDef;
            wheelFixtureDef.shape = &wheelShape;
            const float area = kPi * cfg.wheelRadius * cfg.wheelRadius;
            wheelFixtureDef.density = cfg.wheelMass / std::max(area, 0.0001f);
            wheelFixtureDef.friction = std::clamp(cfg.baseGrip, 0.4f, 3.0f);
            wheelFixtureDef.restitution = 0.03f;
            wheelFixture = wheelBody->CreateFixture(&wheelFixtureDef);

            b2MassData wheelMassData;
            wheelMassData.mass = cfg.wheelMass;
            wheelMassData.center.SetZero();
            wheelMassData.I = cfg.wheelInertia;
            wheelBody->SetMassData(&wheelMassData);
        };

        createWheel(cfg.rearMountOffset, cfg.suspRestLength, rearWheel, rearFixture);
        createWheel(cfg.frontMountOffset, cfg.suspRestLength, frontWheel, frontFixture);

        auto createJoint = [&](const Vec2& mountOffset, b2Body* wheelBody,
                               float springRate, float damperRate, float massEff) -> b2WheelJoint* {
            const b2Vec2 mount(startX + (mountOffset.x * cosA - mountOffset.y * sinA),
                               startY + (mountOffset.x * sinA + mountOffset.y * cosA));
            const b2Vec2 anchor = mount + cfg.suspRestLength * down;

            b2WheelJointDef jointDef;
            jointDef.Initialize(chassis, wheelBody, anchor, down);
            jointDef.enableMotor = true;
            jointDef.maxMotorTorque = 0.0f;
            jointDef.motorSpeed = 0.0f;

            const float omega = std::sqrt(std::max(springRate, 1.0f) / std::max(massEff, 1.0f));
            const float freq = std::clamp(omega / (2.0f * kPi), 0.5f, 12.0f);
            const float damp = std::clamp(damperRate / (2.0f * std::sqrt(std::max(springRate, 1.0f) * std::max(massEff, 1.0f))), 0.15f, 1.0f);
            jointDef.frequencyHz = freq;
            jointDef.dampingRatio = damp;
            return static_cast<b2WheelJoint*>(world.world().CreateJoint(&jointDef));
        };

        const float reducedMass = 1.0f / (1.0f / std::max(cfg.mass, 0.001f) + 1.0f / std::max(cfg.wheelMass, 0.001f));
        rearJoint = createJoint(cfg.rearMountOffset, rearWheel, cfg.baseSpringRate, cfg.baseDamperRate, reducedMass);
        frontJoint = createJoint(cfg.frontMountOffset, frontWheel, cfg.baseSpringRate, cfg.baseDamperRate, reducedMass);

        appliedChassisMassMult = 1.0f;
        appliedWheelFriction = -1.0f;
        appliedSpringFreq = -1.0f;
        appliedSpringDamp = -1.0f;
    }

    bool bodyHasContact(b2Body* body) const {
        for (b2ContactEdge* edge = body->GetContactList(); edge != nullptr; edge = edge->next) {
            if (edge->contact != nullptr && edge->contact->IsTouching()) {
                return true;
            }
        }
        return false;
    }

    void updateTerrainIfNeeded(const Terrain& terrain) {
        if (chassis == nullptr) {
            return;
        }

        const float centerX = chassis->GetPosition().x;
        terrainRebuildTimer += Box2DPhysics::kFixedDt;
        if (std::abs(centerX - lastTerrainCenter) > 18.0f || terrainRebuildTimer > 0.75f) {
            buildTerrain(terrain, centerX);
        }
    }

    void applyControls(float effectiveGas, float effectiveBrake, float effectiveReverse,
                       float brakePressure, const Core::ProfileManager& profile,
                       const Terrain& terrain) {
        if (chassis == nullptr || rearWheel == nullptr || frontWheel == nullptr) {
            return;
        }

        const VehicleConfig& cfg = owner.m_config;
        const float torqueMult = profile.getEngineTorqueMultiplier(owner.m_vehicleType);
        const float suspStiffnessMult = profile.getSuspensionStiffnessMultiplier(owner.m_vehicleType);
        const float tireGripMult = profile.getTireGripMultiplier(owner.m_vehicleType);
        const float fourWdAdd = profile.get4wdTorqueSplit(owner.m_vehicleType);
        const float brakeMult = profile.getBrakingMultiplier(owner.m_vehicleType);
        const float transMult = profile.getTransmissionMultiplier(owner.m_vehicleType);
        const float chassisMassMult = profile.getChassisMassMultiplier(owner.m_vehicleType);

        if (std::abs(chassisMassMult - appliedChassisMassMult) > 0.0001f) {
            b2MassData massData;
            massData.mass = cfg.mass * chassisMassMult;
            massData.center = b2Vec2(chassisCenterX, chassisCenterY);
            massData.I = cfg.inertia * chassisMassMult;
            chassis->SetMassData(&massData);
            appliedChassisMassMult = chassisMassMult;
        }

        const float wheelFriction = std::clamp(cfg.baseGrip * tireGripMult * owner.m_customFrictionMultiplier, 0.35f, 3.0f);
        if (std::abs(wheelFriction - appliedWheelFriction) > 0.0001f) {
            if (rearFixture != nullptr) rearFixture->SetFriction(wheelFriction);
            if (frontFixture != nullptr) frontFixture->SetFriction(wheelFriction);
            appliedWheelFriction = wheelFriction;
        }

        const float springRate = cfg.baseSpringRate * suspStiffnessMult * owner.m_suspStiffnessMultiplier;
        const float damperRate = cfg.baseDamperRate * std::sqrt(std::max(suspStiffnessMult, 0.01f)) * owner.m_suspDampingMultiplier;
        const float sprungMass = cfg.mass * chassisMassMult;
        const float reducedMass = 1.0f / (1.0f / std::max(sprungMass, 0.001f) + 1.0f / std::max(cfg.wheelMass, 0.001f));
        const float springFreq = std::clamp(std::sqrt(std::max(springRate, 1.0f) / std::max(reducedMass, 0.001f)) / (2.0f * kPi), 0.5f, 12.0f);
        const float springDamp = std::clamp(damperRate / (2.0f * std::sqrt(std::max(springRate, 1.0f) * std::max(reducedMass, 0.001f))), 0.15f, 1.0f);
        if (std::abs(springFreq - appliedSpringFreq) > 0.01f) {
            if (rearJoint != nullptr) rearJoint->SetSpringFrequencyHz(springFreq);
            if (frontJoint != nullptr) frontJoint->SetSpringFrequencyHz(springFreq);
            appliedSpringFreq = springFreq;
        }
        if (std::abs(springDamp - appliedSpringDamp) > 0.005f) {
            if (rearJoint != nullptr) rearJoint->SetSpringDampingRatio(springDamp);
            if (frontJoint != nullptr) frontJoint->SetSpringDampingRatio(springDamp);
            appliedSpringDamp = springDamp;
        }

        const bool anyControl = (effectiveGas > 0.01f || effectiveReverse > 0.01f ||
                                 effectiveBrake > 0.01f || owner.m_tiltLeftInput > 0.01f ||
                                 owner.m_tiltRightInput > 0.01f || owner.m_isBoosting);
        if (anyControl) {
            chassis->SetAwake(true);
            rearWheel->SetAwake(true);
            frontWheel->SetAwake(true);
        }

        const float topSpeedMs = (cfg.baseTopSpeedKmh * transMult) / (3.6f * Vehicle::SPEED_CALIBRATION);
        const float maxDriveOmega = (cfg.wheelRadius > 0.001f) ? (topSpeedMs / cfg.wheelRadius) : 100.0f;
        const float chassisOmega = chassis->GetAngularVelocity();

        float peakTorque = cfg.basePeakTorque * torqueMult * owner.m_customTorqueMultiplier * 0.72f;
        float rearTorque = 0.0f;
        float frontTorque = 0.0f;
        float motorSpeed = 0.0f;

        const b2Vec2 forwardDir(std::cos(chassis->GetAngle()), std::sin(chassis->GetAngle()));
        const float forwardSpeed = b2Dot(chassis->GetLinearVelocity(), forwardDir);
        const bool braking = (brakePressure > 0.001f && effectiveGas < 0.01f &&
                              (effectiveReverse < 0.01f || forwardSpeed > 0.6f));
        if (braking) {
            const float brakeTorque = 0.75f * cfg.baseBrakingTorque * brakeMult * brakePressure;
            rearTorque = brakeTorque;
            frontTorque = brakeTorque;
            motorSpeed = -chassisOmega;
        } else if (effectiveGas > 0.01f) {
            // Evaluate wheel slip ratio per axle so an airborne wheel spinning up does not kill grounded axle drive.
            const float rearRatio = std::clamp(-rearWheel->GetAngularVelocity() / std::max(maxDriveOmega, 0.01f), 0.0f, 1.0f);
            const float frontRatio = std::clamp(-frontWheel->GetAngularVelocity() / std::max(maxDriveOmega, 0.01f), 0.0f, 1.0f);
            const float fourWdSplit = std::clamp(cfg.base4wdSplit + fourWdAdd, 0.0f, 0.5f);
            rearTorque = peakTorque * (1.0f - rearRatio * rearRatio) * effectiveGas * (1.0f - fourWdSplit);
            frontTorque = peakTorque * (1.0f - frontRatio * frontRatio) * effectiveGas * fourWdSplit;
            motorSpeed = -maxDriveOmega - chassisOmega;
        } else if (effectiveReverse > 0.01f) {
            const float maxRevOmega = maxDriveOmega * 0.45f;
            const float rearRatio = std::clamp(rearWheel->GetAngularVelocity() / std::max(maxRevOmega, 0.01f), 0.0f, 1.0f);
            const float frontRatio = std::clamp(frontWheel->GetAngularVelocity() / std::max(maxRevOmega, 0.01f), 0.0f, 1.0f);
            const float fourWdSplit = std::clamp(cfg.base4wdSplit + fourWdAdd, 0.0f, 0.5f);
            rearTorque = peakTorque * 0.65f * (1.0f - rearRatio * rearRatio) * effectiveReverse * (1.0f - fourWdSplit);
            frontTorque = peakTorque * 0.65f * (1.0f - frontRatio * frontRatio) * effectiveReverse * fourWdSplit;
            motorSpeed = maxRevOmega - chassisOmega;
        }

        auto configureMotor = [&](b2WheelJoint* joint, b2Body* wheel, float torque) {
            if (joint == nullptr) return;
            if (torque > 0.01f) {
                joint->EnableMotor(true);
                joint->SetMaxMotorTorque(torque);
                joint->SetMotorSpeed(motorSpeed);
            } else if (effectiveGas <= 0.01f && effectiveReverse <= 0.01f &&
                       brakePressure <= 0.001f && wheel != nullptr &&
                       chassis->GetLinearVelocity().LengthSquared() < 0.04f &&
                       std::abs(wheel->GetAngularVelocity()) < 0.25f) {
                // Light parked bearing drag so idle wheels settle cleanly to zero spin.
                joint->EnableMotor(true);
                joint->SetMaxMotorTorque(14.0f);
                joint->SetMotorSpeed(0.0f);
            } else {
                joint->EnableMotor(false);
                joint->SetMaxMotorTorque(0.0f);
            }
        };
        configureMotor(rearJoint, rearWheel, rearTorque);
        configureMotor(frontJoint, frontWheel, frontTorque);

        const bool rearContact = bodyHasContact(rearWheel);
        const bool frontContact = bodyHasContact(frontWheel);

        if (effectiveGas <= 0.01f && effectiveReverse <= 0.01f && brakePressure <= 0.001f) {
            auto applyRollingResistance = [&](b2Body* wheel) {
                if (wheel == nullptr) return;
                bool contact = false;
                float slipSpeed = 0.0f;
                float normalForce = 0.0f;
                Vec2 tangent;
                readWheelTelemetry(wheel, contact, slipSpeed, normalForce, tangent);
                if (!contact || normalForce <= 0.0f) return;

                const b2Vec2 velocity = wheel->GetLinearVelocity();
                const float along = velocity.x * tangent.x + velocity.y * tangent.y;
                if (std::abs(along) < 0.05f) return;

                const SurfaceProperties surface = terrain.getSurfaceAt(wheel->GetPosition().x);
                const float force = surface.rollingResistance * normalForce;
                const float direction = (along > 0.0f) ? -1.0f : 1.0f;
                wheel->ApplyForceToCenter(b2Vec2(direction * force * tangent.x,
                                                 direction * force * tangent.y));
            };
            applyRollingResistance(rearWheel);
            applyRollingResistance(frontWheel);
        }

        const float cosPitch = std::cos(chassis->GetAngle());
        const bool driving = (effectiveGas > 0.01f || effectiveReverse > 0.01f) &&
                             brakePressure <= 0.001f;
        if (driving && (rearContact || frontContact)) {
            const float driveTorque = rearTorque + frontTorque;
            const float motorSign = (motorSpeed < 0.0f) ? -1.0f : 1.0f;
            chassis->ApplyTorque(motorSign * driveTorque * 0.85f);
        } else if (braking && (rearContact || frontContact)) {
            const float targetAngle = std::atan(terrain.getSlope(chassis->GetPosition().x));
            const float angleError = std::remainder(chassis->GetAngle() - targetAngle, 2.0f * kPi);
            if (std::cos(angleError) > 0.35f) {
                const float angularVel = chassis->GetAngularVelocity();
                chassis->ApplyTorque(-angleError * 9000.0f - angularVel * 2200.0f);
            }
        }

        const float airPitchTorque = 780.0f * cfg.baseAirAgility * profile.getDownforceMultiplier(owner.m_vehicleType) * owner.m_customAirGyroMultiplier;
        if (!rearContact && !frontContact) {
            const float pitchBack = std::max(effectiveGas, owner.m_tiltLeftInput);
            const float pitchForward = std::max(effectiveBrake, owner.m_tiltRightInput);
            if (pitchBack > 0.0f) {
                chassis->ApplyTorque(airPitchTorque * pitchBack);
            }
            if (pitchForward > 0.0f) {
                chassis->ApplyTorque(-airPitchTorque * pitchForward);
            }
        } else if (!rearContact || !frontContact || cosPitch < 0.57f) {
            // Allow explicit tilt recovery when on one wheel or steeply pitched (prevents 90-deg lockups).
            const float recoveryScale = (cosPitch < 0.57f) ? 1.10f : 0.85f;
            if (owner.m_tiltLeftInput > 0.0f) {
                chassis->ApplyTorque(airPitchTorque * recoveryScale * owner.m_tiltLeftInput);
            }
            if (owner.m_tiltRightInput > 0.0f) {
                chassis->ApplyTorque(-airPitchTorque * recoveryScale * owner.m_tiltRightInput);
            }
        }

        // High-Octane Nitro Rocket Boost (smoothly tapered near 1.45x top speed to prevent runaway seam flips)
        if (owner.m_isBoosting && !owner.m_driverDown && owner.m_fuel > 0.0f) {
            const float boostTopMs = std::max(topSpeedMs * 1.45f, 12.0f);
            const float boostTaper = std::clamp((boostTopMs - forwardSpeed) / (0.35f * boostTopMs), 0.0f, 1.0f);
            const float boostForce = 1.25f * cfg.mass * 9.81f * boostTaper;
            if (boostForce > 0.0f) {
                chassis->ApplyForceToCenter(boostForce * forwardDir);
            }
        }
    }

    void applyAerodynamics(const Terrain& terrain, const Core::ProfileManager& profile) {
        if (chassis == nullptr) return;

        const float airDensity = terrain.getAirDensity();
        if (airDensity <= 0.0001f) return;

        const VehicleConfig& cfg = owner.m_config;
        const float angle = chassis->GetAngle();
        const float cosA = std::cos(angle);
        const float sinA = std::sin(angle);
        const b2Vec2 uLong(cosA, sinA);
        const b2Vec2 uPerp(-sinA, cosA);
        const b2Vec2 vel = chassis->GetLinearVelocity();

        const float vLong = b2Dot(vel, uLong);
        const float vPerp = b2Dot(vel, uPerp);

        float dragScale = 1.0f;
        switch (owner.m_vehicleType) {
            case VehicleType::FORMULA_RACER:      dragScale = 0.70f; break;
            case VehicleType::SUPERCAR:           dragScale = 0.78f; break;
            case VehicleType::SPORTS_COUPE:       dragScale = 0.85f; break;
            case VehicleType::RALLY_CAR:          dragScale = 0.90f; break;
            case VehicleType::ELECTRIC_OFFROADER: dragScale = 1.00f; break;
            case VehicleType::OFFROADER:          dragScale = 1.10f; break;
            case VehicleType::MUSCLE_CAR:         dragScale = 1.15f; break;
            case VehicleType::DESERT_RAID:        dragScale = 1.20f; break;
            case VehicleType::PICKUP_TRUCK:       dragScale = 1.30f; break;
            case VehicleType::MONSTER_TRUCK:      dragScale = 1.45f; break;
            default:                              dragScale = 1.0f; break;
        }

        const float mass = chassis->GetMass();
        const float kLong = 0.009f * dragScale * airDensity;
        const float kPerp = 0.025f * dragScale * airDensity;
        const b2Vec2 drag = (-kLong * std::abs(vLong) * vLong * mass) * uLong
                          + (-kPerp * std::abs(vPerp) * vPerp * mass) * uPerp;
        chassis->ApplyForceToCenter(drag);

        const float downforce = cfg.baseDownforce * profile.getDownforceMultiplier(owner.m_vehicleType) *
                                vel.LengthSquared() * airDensity;
        chassis->ApplyForceToCenter(downforce * b2Vec2(sinA, -cosA));
    }

    void clampSuspension(b2WheelJoint* joint, b2Body* wheel) {
        if (joint == nullptr || wheel == nullptr) return;
        const float minT = owner.m_suspMinLength - owner.m_suspRestLength;
        const float maxT = owner.m_suspMaxLength - owner.m_suspRestLength;
        b2Body* chassisBody = joint->GetBodyA();
        const b2Vec2 axis = chassisBody->GetWorldVector(joint->GetLocalAxisA());
        const b2Vec2 anchor = chassisBody->GetWorldPoint(joint->GetLocalAnchorA());
        const b2Vec2 wheelPos = wheel->GetPosition();
        const float t = b2Dot(wheelPos - anchor, axis);
        const float clamped = std::clamp(t, minT, maxT);
        const b2Vec2 target = anchor + clamped * axis;

        if ((wheelPos - target).LengthSquared() <= 1e-8f) return;
        wheel->SetTransform(target, wheel->GetAngle());

        if (clamped != t) {
            const b2Vec2 rel = wheel->GetLinearVelocity() - chassisBody->GetLinearVelocity();
            const float along = b2Dot(rel, axis);
            wheel->SetLinearVelocity(wheel->GetLinearVelocity() - along * axis);
        }
    }

    void readWheelTelemetry(b2Body* wheel, bool& contact, float& slipSpeed,
                            float& normalForce, Vec2& tangent) {
        contact = false;
        slipSpeed = 0.0f;
        normalForce = 0.0f;
        tangent = {1.0f, 0.0f};
        if (wheel == nullptr) return;

        for (b2ContactEdge* edge = wheel->GetContactList(); edge != nullptr; edge = edge->next) {
            b2Contact* c = edge->contact;
            if (c == nullptr || !c->IsTouching()) continue;

            b2WorldManifold wm;
            c->GetWorldManifold(&wm);
            b2Vec2 normal = wm.normal;
            if (normal.y < 0.0f) normal = -normal;

            contact = true;
            tangent = {normal.y, -normal.x};

            const float surfaceSpeed = b2Dot(wheel->GetLinearVelocity(), normal.y != 0.0f ? b2Vec2(normal.y, -normal.x) : b2Vec2(1.0f, 0.0f));
            slipSpeed = surfaceSpeed - wheel->GetAngularVelocity() * owner.m_wheelRadius;

            const b2Manifold* manifold = c->GetManifold();
            for (int i = 0; i < manifold->pointCount; ++i) {
                normalForce += manifold->points[i].normalImpulse / Box2DPhysics::kFixedDt;
            }
            break;
        }

        normalForce = std::clamp(normalForce, 0.0f, 60000.0f);
    }

    bool fixtureHasSolidContact(b2Body* body, const b2Fixture* targetFixture) const {
        if (body == nullptr || targetFixture == nullptr) {
            return false;
        }
        for (b2ContactEdge* edge = body->GetContactList(); edge != nullptr; edge = edge->next) {
            const b2Contact* contact = edge->contact;
            if (contact == nullptr || !contact->IsTouching()) {
                continue;
            }
            const b2Fixture* fa = contact->GetFixtureA();
            const b2Fixture* fb = contact->GetFixtureB();
            const b2Fixture* other = (fa == targetFixture) ? fb : ((fb == targetFixture) ? fa : nullptr);
            if (other != nullptr && !other->IsSensor() &&
                other->GetBody() != rearWheel && other->GetBody() != frontWheel) {
                return true;
            }
        }
        return false;
    }

    bool readChassisContact() const {
        return fixtureHasSolidContact(chassis, chassisHullFixture);
    }

    bool readDriverHeadContact() const {
        return fixtureHasSolidContact(chassis, driverHeadFixture);
    }

    void cachePreviousState() {
        owner.m_prevChassisPos = owner.m_chassisPos;
        owner.m_prevChassisAngle = owner.m_chassisAngle;
        owner.m_prevRearWheelPos = owner.m_rearWheelPos;
        owner.m_prevRearWheelAngle = owner.m_rearWheelAngle;
        owner.m_prevFrontWheelPos = owner.m_frontWheelPos;
        owner.m_prevFrontWheelAngle = owner.m_frontWheelAngle;
        owner.m_prevDriverHeadAngle = owner.m_driverHeadAngle;
        owner.m_prevDriverHeadShiftY = owner.m_driverHeadShiftY;
    }

    void syncFromBox2D(const Terrain& terrain, float dt) {
        if (chassis == nullptr || rearWheel == nullptr || frontWheel == nullptr) return;

        owner.m_chassisPos = toVec2(chassis->GetPosition());
        owner.m_chassisVel = toVec2(chassis->GetLinearVelocity());
        owner.m_chassisAngle = chassis->GetAngle();
        owner.m_chassisAngularVel = chassis->GetAngularVelocity();
        owner.m_chassisMass = chassis->GetMass();
        owner.m_chassisInertia = chassis->GetInertia();

        const float rearLenBefore = owner.m_rearSuspensionLength;
        const float frontLenBefore = owner.m_frontSuspensionLength;

        owner.m_rearWheelPos = toVec2(rearWheel->GetPosition());
        owner.m_rearWheelAngle = rearWheel->GetAngle();
        owner.m_rearWheelAngularVel = rearWheel->GetAngularVelocity();
        owner.m_frontWheelPos = toVec2(frontWheel->GetPosition());
        owner.m_frontWheelAngle = frontWheel->GetAngle();
        owner.m_frontWheelAngularVel = frontWheel->GetAngularVelocity();

        const float syncCos = std::cos(owner.m_chassisAngle);
        const float syncSin = std::sin(owner.m_chassisAngle);
        const Vec2 syncDown(syncSin, -syncCos);
        const Vec2 rearMountWorld(owner.m_chassisPos.x +
                                      (owner.m_rearMountOffset.x * syncCos - owner.m_rearMountOffset.y * syncSin),
                                  owner.m_chassisPos.y +
                                      (owner.m_rearMountOffset.x * syncSin + owner.m_rearMountOffset.y * syncCos));
        const Vec2 frontMountWorld(owner.m_chassisPos.x +
                                       (owner.m_frontMountOffset.x * syncCos - owner.m_frontMountOffset.y * syncSin),
                                   owner.m_chassisPos.y +
                                       (owner.m_frontMountOffset.x * syncSin + owner.m_frontMountOffset.y * syncCos));
        owner.m_rearSuspensionLength = Vec2::dot(owner.m_rearWheelPos - rearMountWorld, syncDown);
        owner.m_frontSuspensionLength = Vec2::dot(owner.m_frontWheelPos - frontMountWorld, syncDown);
        owner.m_rearSuspVel = (owner.m_rearSuspensionLength - rearLenBefore) / Box2DPhysics::kFixedDt;
        owner.m_frontSuspVel = (owner.m_frontSuspensionLength - frontLenBefore) / Box2DPhysics::kFixedDt;

        readWheelTelemetry(rearWheel, owner.m_rearContact, owner.m_rearSlipSpeed,
                           owner.m_rearNormalForce, owner.m_rearContactTangent);
        readWheelTelemetry(frontWheel, owner.m_frontContact, owner.m_frontSlipSpeed,
                           owner.m_frontNormalForce, owner.m_frontContactTangent);
        owner.m_chassisContact = readChassisContact();
        owner.m_lastImpactVelocity = std::max(owner.m_lastImpactVelocity, impactListener.maxImpact);

        const bool headContact = readDriverHeadContact();
        owner.updateCrashDetection(dt, terrain, headContact);
    }

    void updateDriverRagdoll() {
        const float dt = Box2DPhysics::kFixedDt;
        const Vec2 linAcc = (owner.m_chassisVel - owner.m_prevChassisVel) / dt;
        owner.m_prevChassisVel = owner.m_chassisVel;

        const float cosA = std::cos(owner.m_chassisAngle);
        const float sinA = std::sin(owner.m_chassisAngle);
        const float aLong = linAcc.x * cosA + linAcc.y * sinA;
        const float aVert = -linAcc.x * sinA + linAcc.y * cosA;

        float targetHeadAngle = -0.045f * aLong + 0.12f * owner.m_chassisAngularVel;
        targetHeadAngle = std::clamp(targetHeadAngle, -0.65f, 0.65f);
        const float torqueRot = -90.0f * (owner.m_driverHeadAngle - targetHeadAngle) - 12.0f * owner.m_driverHeadAngularVel;
        owner.m_driverHeadAngularVel += torqueRot * dt;
        owner.m_driverHeadAngle += owner.m_driverHeadAngularVel * dt;

        float targetShiftY = -0.0035f * aVert;
        targetShiftY = std::clamp(targetShiftY, -0.08f, 0.04f);
        const float forceVert = -140.0f * (owner.m_driverHeadShiftY - targetShiftY) - 15.0f * owner.m_driverHeadShiftYVel;
        owner.m_driverHeadShiftYVel += forceVert * dt;
        owner.m_driverHeadShiftY += owner.m_driverHeadShiftYVel * dt;
        owner.m_driverHeadShiftY = std::clamp(owner.m_driverHeadShiftY, -0.08f, 0.04f);

        float targetShiftX = -0.0018f * aLong;
        targetShiftX = std::clamp(targetShiftX, -0.04f, 0.04f);
        owner.m_driverHeadShiftX += (targetShiftX - owner.m_driverHeadShiftX) * std::min(1.0f, 15.0f * dt);
    }

    void step(float dt, const Terrain& terrain, const Core::ProfileManager& profile,
              float effectiveGas, float effectiveBrake, float effectiveReverse,
              float brakePressure) {
        if (chassis == nullptr) return;

        updateTerrainIfNeeded(terrain);
        world.setGravity(0.0f, owner.m_customGravity < -0.1f ? owner.m_customGravity : -terrain.getGravity());
        impactListener.maxImpact = 0.0f;

        applyControls(effectiveGas, effectiveBrake, effectiveReverse, brakePressure, profile, terrain);
        applyAerodynamics(terrain, profile);

        cachePreviousState();
        world.step(dt);

        clampSuspension(rearJoint, rearWheel);
        clampSuspension(frontJoint, frontWheel);
        syncFromBox2D(terrain, dt);
        updateDriverRagdoll();
    }

    void applyImpulse(float jx, float jy, float angImpulse) {
        if (chassis == nullptr) return;
        chassis->SetAwake(true);
        chassis->ApplyLinearImpulse(b2Vec2(jx, jy), chassis->GetWorldCenter());
        chassis->ApplyAngularImpulse(angImpulse);
    }
};

Vehicle::Vehicle(VehicleType type, DriverType driver)
    : m_vehicleType(type)
    , m_driverType(driver)
{
    applyConfig();
    reset(5.0f, 1.20f);
}

Vehicle::~Vehicle() = default;

void Vehicle::setUseBox2D(bool enabled) {
    if (m_useBox2D == enabled) {
        return;
    }
    m_useBox2D = enabled;
    m_box2d.reset();
}

void Vehicle::ensureBox2D(const Terrain& terrain) {
    if (!m_box2d) {
        m_box2d = std::make_unique<Box2DVehicleSim>(*this);
        m_box2d->reset(terrain, m_chassisPos.x, m_chassisPos.y, m_chassisAngle);
    }
}

void Vehicle::setVehicleType(VehicleType type) {
    if (type >= VehicleType::OFFROADER && type < VehicleType::COUNT) {
        m_vehicleType = type;
        applyConfig();
        m_box2d.reset();
    }
}

void Vehicle::applyConfig() {
    m_config = VehicleRegistry::getConfig(m_vehicleType);

    m_chassisMass = m_config.mass;
    m_chassisInertia = m_config.inertia;

    m_wheelRadius = m_config.wheelRadius;
    m_wheelMass = m_config.wheelMass;
    m_wheelInertia = m_config.wheelInertia;

    m_rearMountOffset = m_config.rearMountOffset;
    m_frontMountOffset = m_config.frontMountOffset;
    m_driverSeatOffset = m_config.driverSeatOffset;

    m_suspRestLength = m_config.suspRestLength;
    m_suspMinLength = m_config.suspMinLength;
    m_suspMaxLength = m_config.suspMaxLength;
}

void Vehicle::reset(float startX, float startY, float startAngle) {
    applyConfig();
    m_box2d.reset();

    m_chassisPos = {startX, startY};
    m_chassisVel = {0.0f, 0.0f};
    m_prevChassisVel = {0.0f, 0.0f};
    m_chassisAngle = startAngle;
    m_chassisAngularVel = 0.0f;

    m_rearSuspensionLength = m_suspRestLength;
    m_frontSuspensionLength = m_suspRestLength;
    m_rearSuspVel = 0.0f;
    m_frontSuspVel = 0.0f;
    m_lastImpactVelocity = 0.0f;

    // Wheel initial positions oriented according to chassis angle
    float cosA = std::cos(startAngle);
    float sinA = std::sin(startAngle);
    auto localToWorld = [&](float lx, float ly) -> Vec2 {
        return {startX + (lx * cosA - ly * sinA),
                startY + (lx * sinA + ly * cosA)};
    };

    m_rearWheelPos = localToWorld(m_rearMountOffset.x, m_rearMountOffset.y - m_suspRestLength);
    m_rearWheelVel = {0.0f, 0.0f};
    m_rearWheelAngle = 0.0f;
    m_rearWheelAngularVel = 0.0f;

    m_frontWheelPos = localToWorld(m_frontMountOffset.x, m_frontMountOffset.y - m_suspRestLength);
    m_frontWheelVel = {0.0f, 0.0f};
    m_frontWheelAngle = 0.0f;
    m_frontWheelAngularVel = 0.0f;

    m_driverHeadAngle = 0.0f;
    m_driverHeadAngularVel = 0.0f;
    m_driverHeadShiftX = 0.0f;
    m_driverHeadShiftY = 0.0f;
    m_driverHeadShiftYVel = 0.0f;

    m_fuel = 100.0f;
    m_gasInput = 0.0f;
    m_brakeInput = 0.0f;
    m_reverseInput = 0.0f;
    m_tiltLeftInput = 0.0f;
    m_tiltRightInput = 0.0f;

    m_rearContact = true;
    m_frontContact = true;
    m_chassisContact = false;
    m_driverDown = false;
    m_crashContactTimer = 0.0f;
    m_verticalStallTimer = 0.0f;
    m_charTimer = 0.0f;
    m_hazardCooldown = 0.0f;
    m_spawnGraceTimer = 3.0f;

    m_rearSlipSpeed = 0.0f;
    m_frontSlipSpeed = 0.0f;
    m_rearContactTangent = {1.0f, 0.0f};
    m_frontContactTangent = {1.0f, 0.0f};

    // State caching initialization for smooth rendering interpolation
    m_prevChassisPos = m_chassisPos;
    m_prevChassisAngle = m_chassisAngle;
    m_prevRearWheelPos = m_rearWheelPos;
    m_prevRearWheelAngle = m_rearWheelAngle;
    m_prevFrontWheelPos = m_frontWheelPos;
    m_prevFrontWheelAngle = m_frontWheelAngle;
    m_prevDriverHeadAngle = m_driverHeadAngle;
    m_prevDriverHeadShiftY = m_driverHeadShiftY;
    m_brakePressure = 0.0f;
    m_nitro = 100.0f;
    m_isBoosting = false;
    m_boostInput = 0.0f;
}

void Vehicle::applyInput(float gas, float brake, float reverse, float tiltLeft, float tiltRight, float boost) {
    m_tiltLeftInput = std::clamp(tiltLeft, 0.0f, 1.0f);
    m_tiltRightInput = std::clamp(tiltRight, 0.0f, 1.0f);
    m_gasInput = std::clamp(gas, 0.0f, 1.0f);
    m_brakeInput = std::clamp(brake, 0.0f, 1.0f);
    m_reverseInput = std::clamp(reverse, 0.0f, 1.0f);
    m_boostInput = std::clamp(boost, 0.0f, 1.0f);
}

void Vehicle::addFuel(float amount) {
    m_fuel = std::clamp(m_fuel + amount, 0.0f, 100.0f);
}

void Vehicle::applyHazardStrike(float charDuration, float fuelLoss, float verticalJolt, float spinJolt) {
    m_charTimer = std::max(m_charTimer, charDuration);
    m_hazardCooldown = 1.65f;
    if (!m_infiniteFuel) {
        m_fuel = std::max(0.0f, m_fuel - fuelLoss);
    }
    if (m_useBox2D && m_box2d && m_box2d->chassis != nullptr) {
        float m = m_box2d->chassis->GetMass();
        float I = m_box2d->chassis->GetInertia();
        m_box2d->applyImpulse(0.0f, verticalJolt * m, spinJolt * I);
    } else {
        m_chassisVel.y += verticalJolt;
        m_chassisAngularVel += spinJolt;
    }
}

Vec2 Vehicle::driverHeadPos() const {
    float cosA = std::cos(m_chassisAngle);
    float sinA = std::sin(m_chassisAngle);
    Vec2 localHead = m_driverSeatOffset + Vec2(m_driverHeadShiftX, m_driverHeadShiftY);
    float hx = m_chassisPos.x + (localHead.x * cosA - localHead.y * sinA);
    float hy = m_chassisPos.y + (localHead.x * sinA + localHead.y * cosA);
    return {hx, hy};
}

float Vehicle::getSpeedKmh() const {
    // True calibrated speed: magnitude of velocity vector calibrated to the 0-140 km/h speedometer scale
    return m_chassisVel.length() * 3.6f * SPEED_CALIBRATION;
}

float Vehicle::getEngineRpm() const {
    float wheelRpm = (std::abs(m_rearWheelAngularVel) / (2.0f * static_cast<float>(M_PI))) * 60.0f;
    float idleRpm = 1000.0f;
    float gearRatio = 7.0f;
    float throttleBoost = std::max(m_gasInput, m_reverseInput) * 2500.0f;
    return std::clamp(idleRpm + wheelRpm * gearRatio + throttleBoost, 1000.0f, 8500.0f);
}

void Vehicle::updateCrashDetection(float dt, const Terrain& terrain, bool roofOrHeadContact) {
    if (m_spawnGraceTimer > 0.0f) {
        m_spawnGraceTimer = std::max(0.0f, m_spawnGraceTimer - dt);
        return;
    }
    if (m_driverDown) {
        return;
    }

    const float cosA = std::cos(m_chassisAngle);
    const Vec2 head = driverHeadPos();
    const float headGround = terrain.getHeight(head.x);
    const bool headNearGround = roofOrHeadContact || (head.y <= headGround + 0.04f);

    // Shape-aware head/roof rollover check (~70 deg+) and hard tilted head impact check.
    // Do not trigger on rear-bumper m_chassisContact during a steep wheelie unless truly overturned.
    const bool roofContact = (cosA < 0.35f) && (headNearGround || (cosA < -0.15f && m_chassisContact));
    const bool violentRoofImpact = (cosA < 0.35f) && headNearGround && m_chassisVel.length() > 5.0f;
    if (roofContact || violentRoofImpact) {
        m_crashContactTimer += dt;
        const float triggerTime = violentRoofImpact ? 0.08f : 0.22f;
        if (m_crashContactTimer >= triggerTime) {
            m_driverDown = true;
            return;
        }
    } else {
        m_crashContactTimer = 0.0f;
    }

    // Vertical / tipped stall failsafe: prevents any vehicle from locking steady at ~90 deg.
    const bool stalledSteep = (cosA < 0.25f) &&
                              (m_chassisVel.length() < 0.45f) &&
                              (std::abs(m_chassisAngularVel) < 0.35f);
    if (stalledSteep) {
        m_verticalStallTimer += dt;
        if (m_verticalStallTimer >= 1.25f) {
            m_driverDown = true;
        }
    } else {
        m_verticalStallTimer = 0.0f;
    }
}

void Vehicle::stepBox2D(float dt, const Terrain& terrain, const Core::ProfileManager& profile) {
    ensureBox2D(terrain);
    m_lastImpactVelocity = 0.0f;

    const float effectiveGas = (!m_driverDown && m_fuel > 0.0f) ? m_gasInput : 0.0f;
    const float effectiveReverse = (!m_driverDown && m_fuel > 0.0f) ? m_reverseInput : 0.0f;
    const float effectiveBrake = (!m_driverDown) ? m_brakeInput : 0.0f;

    if (effectiveBrake > m_brakePressure) {
        m_brakePressure = std::min(effectiveBrake, m_brakePressure + 4.5f * dt);
    } else {
        m_brakePressure = std::max(effectiveBrake, m_brakePressure - 12.0f * dt);
    }

    const float activeThrottle = std::max(effectiveGas, effectiveReverse);
    if (m_infiniteFuel) {
        m_fuel = 100.0f;
    } else if (!m_driverDown && m_fuel > 0.0f && activeThrottle > 0.0f) {
        const float transMult = profile.getTransmissionMultiplier(m_vehicleType);
        const float speedRatio = std::clamp(getSpeedKmh() / std::max(m_config.baseTopSpeedKmh * transMult, 1.0f), 0.0f, 1.2f);
        const float slope = terrain.getSlope(m_chassisPos.x);
        const float load = std::clamp(0.6f + std::abs(slope) * 1.5f + (1.0f - speedRatio * 0.35f), 0.5f, 1.5f);
        const float drainRate = activeThrottle * (3.3f + 0.9f * load) * 0.60f * m_fuelBurnMultiplier;
        m_fuel = std::max(0.0f, m_fuel - drainRate * dt);
    }

    if (m_boostInput > 0.1f && m_nitro > 0.0f && !m_driverDown && m_fuel > 0.0f) {
        m_isBoosting = true;
        m_nitro = std::max(0.0f, m_nitro - 28.0f * dt);
        m_fuel = std::max(0.0f, m_fuel - 1.2f * dt);
    } else {
        m_isBoosting = false;
    }

    m_box2d->step(dt, terrain, profile, effectiveGas, effectiveBrake,
                  effectiveReverse, m_brakePressure);

    m_isBoosting = m_boostInput > 0.1f && m_nitro > 0.0f && !m_driverDown && m_fuel > 0.0f;
}

void Vehicle::step(float dt, const Terrain& terrain, const Core::ProfileManager& profile) {
    if (m_charTimer > 0.0f) m_charTimer = std::max(0.0f, m_charTimer - dt);
    if (m_hazardCooldown > 0.0f) m_hazardCooldown = std::max(0.0f, m_hazardCooldown - dt);

    if (m_useBox2D) {
        stepBox2D(dt, terrain, profile);
        return;
    }

    m_lastImpactVelocity = 0.0f;

    // Cache previous physics tick state for rendering interpolation
    m_prevChassisPos = m_chassisPos;
    m_prevChassisAngle = m_chassisAngle;
    m_prevRearWheelPos = m_rearWheelPos;
    m_prevRearWheelAngle = m_rearWheelAngle;
    m_prevFrontWheelPos = m_frontWheelPos;
    m_prevFrontWheelAngle = m_frontWheelAngle;
    m_prevDriverHeadAngle = m_driverHeadAngle;
    m_prevDriverHeadShiftY = m_driverHeadShiftY;

    // When driver is down, engine input is cut to simulate realistic passive wreck tumbling and settling
    float effectiveGas = (!m_driverDown && m_fuel > 0.0f) ? m_gasInput : 0.0f;
    float effectiveReverse = (!m_driverDown && m_fuel > 0.0f) ? m_reverseInput : 0.0f;
    float effectiveBrake = (!m_driverDown) ? m_brakeInput : 0.0f;

    // Smooth progressive hydraulic brake pressure filter (4.5s^-1 attack, 12.0s^-1 release)
    if (effectiveBrake > m_brakePressure) {
        m_brakePressure = std::min(effectiveBrake, m_brakePressure + 4.5f * dt);
    } else {
        m_brakePressure = std::max(effectiveBrake, m_brakePressure - 12.0f * dt);
    }

    // Upgrades Multipliers
    float torqueMult = profile.getEngineTorqueMultiplier(m_vehicleType);
    float suspStiffnessMult = profile.getSuspensionStiffnessMultiplier(m_vehicleType);
    float tireGripMult = profile.getTireGripMultiplier(m_vehicleType);
    float fourWdAdd = profile.get4wdTorqueSplit(m_vehicleType);
    float brakeMult = profile.getBrakingMultiplier(m_vehicleType);
    float transMult = profile.getTransmissionMultiplier(m_vehicleType);
    float chassisMassMult = profile.getChassisMassMultiplier(m_vehicleType);
    float downforceMult = profile.getDownforceMultiplier(m_vehicleType);

    // 1. Drain Fuel
    // Strict rule: Fuel must decrease ONLY while the player actively propels the vehicle (forward throttle OR reverse drive)!
    // Stationary with throttle released: no fuel consumption.
    // Coasting downhill with throttle released: no fuel consumption.
    // Airborne with throttle released: no fuel consumption.
    // Braking with throttle released: no fuel consumption.
    // Throttle / Reverse pressed: consume fuel at a calibrated rate matching distance traveled per tank.
    float activeThrottle = std::max(effectiveGas, effectiveReverse);
    if (m_infiniteFuel) {
        m_fuel = 100.0f;
    } else if (!m_driverDown && m_fuel > 0.0f && activeThrottle > 0.0f) {
        float speedRatio = std::clamp(getSpeedKmh() / (m_config.baseTopSpeedKmh * transMult), 0.0f, 1.2f);
        float slope = terrain.getSlope(m_chassisPos.x);
        float load = std::clamp(0.6f + std::abs(slope) * 1.5f + (1.0f - speedRatio * 0.35f), 0.5f, 1.5f);
        float drainRate = activeThrottle * (3.3f + 0.9f * load) * 0.60f * m_fuelBurnMultiplier;
        m_fuel = std::max(0.0f, m_fuel - drainRate * dt);
    }

    if (m_boostInput > 0.1f && m_nitro > 0.0f && !m_driverDown && m_fuel > 0.0f) {
        m_isBoosting = true;
        m_nitro = std::max(0.0f, m_nitro - 28.0f * dt);
        m_fuel = std::max(0.0f, m_fuel - 1.2f * dt);
        float cosA = std::cos(m_chassisAngle);
        float sinA = std::sin(m_chassisAngle);
        m_chassisVel.x += cosA * 15.0f * dt;
        m_chassisVel.y += sinA * 15.0f * dt;
    } else {
        m_isBoosting = false;
    }

    // Apply mass tuning
    m_chassisMass = m_config.mass * chassisMassMult;
    m_chassisInertia = m_config.inertia * chassisMassMult;

    float gravity = (m_customGravity < -0.1f) ? -m_customGravity : terrain.getGravity();
    Vec2 gravForce(0.0f, -gravity * m_chassisMass);

    // Chassis local orientation
    float cosA = std::cos(m_chassisAngle);
    float sinA = std::sin(m_chassisAngle);

    // Unit vector pointing locally "down" from chassis
    Vec2 downDir(sinA, -cosA);

    // Mount points in world space
    auto getMount = [&](float lx, float ly) -> Vec2 {
        return {m_chassisPos.x + (lx * cosA - ly * sinA),
                m_chassisPos.y + (lx * sinA + ly * cosA)};
    };

    Vec2 rearMount = getMount(m_rearMountOffset.x, m_rearMountOffset.y);
    Vec2 frontMount = getMount(m_frontMountOffset.x, m_frontMountOffset.y);

    // Aerodynamic Downforce (Pushes chassis onto terrain at high speed, absent in vacuum)
    float speedSq = m_chassisVel.lengthSquared();
    float downforceMag = m_config.baseDownforce * downforceMult * speedSq * terrain.getAirDensity();
    m_chassisVel += downDir * (downforceMag / m_chassisMass) * dt;

    // 2. Calibrated Ground-Hugging Suspension & Traction Solver
    float k_susp = m_config.baseSpringRate * suspStiffnessMult * m_suspStiffnessMultiplier;
    float c_susp = m_config.baseDamperRate * std::sqrt(suspStiffnessMult) * m_suspDampingMultiplier;

    auto solveWheel = [&](const Vec2& mount, float& suspLen, float& suspVel,
                          Vec2& wheelPos, Vec2& wheelVel,
                          float& wheelAng, float& wheelAngVel,
                          float driveRatio, bool& contact,
                          float& outSlipSpeed, float& outNormalForce, Vec2& outTangent) {
        // Evaluate ground interaction along the telescopic suspension strut axis
        wheelPos = mount + downDir * suspLen;

        // Ground sample below current wheel position
        float groundY = terrain.getHeight(wheelPos.x);
        Vec2 normal = terrain.getNormal(wheelPos.x);
        Vec2 tangent(normal.y, -normal.x); // Forward along ground surface

        // Check if strut points downwards towards the ground surface
        float downDotNormal = Vec2::dot(-downDir, normal);
        bool pointingDown = (downDotNormal > 0.15f && downDir.y < -0.10f);

        // Geometric distance from mount point to terrain contact surface (minus tire radius)
        // mount.y + downDir.y * L = groundY + wheelRadius * normal.y
        float L_ground = m_suspMaxLength + 1.0f;
        if (pointingDown) {
            float targetWheelY = groundY + m_wheelRadius * std::max(0.4f, normal.y);
            float deltaY = mount.y - targetWheelY;
            L_ground = deltaY / (-downDir.y);
        }

        // Velocity of mount point on chassis
        Vec2 mountVel = m_chassisVel + Vec2(-m_chassisAngularVel * (mount.y - m_chassisPos.y),
                                             m_chassisAngularVel * (mount.x - m_chassisPos.x));

        // Rate of suspension compression (positive when chassis moves down toward ground)
        float v_comp = Vec2::dot(mountVel, downDir);

        if (pointingDown && L_ground <= m_suspMaxLength) {
            contact = true;

            // Target suspension stroke clamped to physical limits
            float L_target = std::clamp(L_ground, m_suspMinLength, m_suspMaxLength);

            // Dynamic suspension compliance (tracks terrain smoothly without high-frequency oscillations)
            float complianceRate = 48.0f;
            suspLen += (L_target - suspLen) * std::min(1.0f, complianceRate * dt);
            suspVel = -v_comp;

            // Physical spring compression from rest length
            float deltaX = m_suspRestLength - suspLen;
            float springForce = (deltaX > 0.0f) ? (k_susp * deltaX) : 0.0f;

            // Asymmetric damping: compliant in bump (compression), heavy on rebound (2.8x) to prevent catapulting
            float damperForce = 0.0f;
            if (v_comp >= 0.0f) {
                // Compression stroke (bump)
                damperForce = c_susp * (v_comp + 0.10f * v_comp * std::abs(v_comp));
            } else {
                // Rebound stroke: 2.8x damping dissipates stored spring energy and stops repeated bouncing
                damperForce = (2.8f * c_susp) * v_comp;
            }

            float suspForceMag = springForce + damperForce;
            suspForceMag = std::max(0.0f, suspForceMag);

            // Progressive elastomeric bump-stop when fully compressed
            if (L_ground < m_suspMinLength) {
                float bumpPen = m_suspMinLength - L_ground;
                float bumpSpring = k_susp * (2.2f * bumpPen + 25.0f * bumpPen * bumpPen);
                float bumpDamper = 3.5f * c_susp * std::max(0.0f, v_comp);
                suspForceMag += (bumpSpring + bumpDamper);
            }
            suspForceMag = std::min(suspForceMag, 38000.0f);

            // Apply normal ground force to chassis
            Vec2 normalForceVec = normal * (suspForceMag * std::max(0.35f, downDotNormal));
            m_chassisVel += (normalForceVec / m_chassisMass) * dt;
            Vec2 r = mount - m_chassisPos;
            float torqueNormal = r.x * normalForceVec.y - r.y * normalForceVec.x;
            m_chassisAngularVel += (torqueNormal / m_chassisInertia) * dt;

            // Re-evaluate wheel position and velocity
            wheelPos = mount + downDir * suspLen;
            wheelVel = mountVel + downDir * (-v_comp);

            // Drive Torque, Braking, and Calibrated Pacing (Scaled for 60% physical velocity)
            float peakTorque = m_config.basePeakTorque * torqueMult * 0.72f * m_customTorqueMultiplier;
            float topSpeedMs = (m_config.baseTopSpeedKmh * transMult) / (3.6f * SPEED_CALIBRATION);
            float maxDriveOmega = (m_wheelRadius > 0.001f) ? (topSpeedMs / m_wheelRadius) : 100.0f;
            float currentOmega = std::max(0.0f, wheelAngVel);
            float speedRatio = std::clamp(currentOmega / maxDriveOmega, 0.0f, 1.0f);
            float currentMaxTorque = peakTorque * (1.0f - speedRatio * speedRatio);

            // Forward Engine Drive
            if (effectiveGas > 0.0f) {
                float driveTorque = effectiveGas * currentMaxTorque * driveRatio;
                wheelAngVel += (driveTorque / m_wheelInertia) * dt;
                if (wheelAngVel > maxDriveOmega) {
                    wheelAngVel = maxDriveOmega;
                }
            }

            // Dedicated Reverse Engine Drive
            if (effectiveReverse > 0.0f) {
                float maxRevOmega = maxDriveOmega * 0.45f;
                float currentRevOmega = std::max(0.0f, -wheelAngVel);
                float revSpeedRatio = std::clamp(currentRevOmega / maxRevOmega, 0.0f, 1.0f);
                float currentMaxRevTorque = (peakTorque * 0.65f) * (1.0f - revSpeedRatio * revSpeedRatio);
                float revDriveTorque = effectiveReverse * currentMaxRevTorque * driveRatio;
                wheelAngVel -= (revDriveTorque / m_wheelInertia) * dt;
                if (wheelAngVel < -maxRevOmega) {
                    wheelAngVel = -maxRevOmega;
                }
            }

            // Surface velocity relative to ground tangent and slope pull
            float surfSpeed = Vec2::dot(wheelVel, tangent);
            float downslopePull = 0.5f * m_chassisMass * gravity * (-tangent.y);
            const bool braking = (m_brakePressure > 0.001f && effectiveGas < 0.01f && effectiveReverse < 0.01f);

            // Traction & Friction calculation (Pacejka Curve)
            float wheelLinSpeed = wheelAngVel * m_wheelRadius;
            float slipSpeed = surfSpeed - wheelLinSpeed;
            float targetOmega = (m_wheelRadius > 0.001f) ? (surfSpeed / m_wheelRadius) : 0.0f;

            float normalForce = suspForceMag + m_wheelMass * gravity * std::max(0.3f, normal.y);
            const SurfaceProperties wheelSurface = terrain.getSurfaceAt(wheelPos.x);
            float maxFriction = std::max(300.0f, normalForce * wheelSurface.friction * m_config.baseGrip * tireGripMult * 1.35f * m_customFrictionMultiplier);

            // Unified Physics-Based Braking & Traction Model
            // Deceleration is generated entirely through tyre-ground contact forces (tractiveForce)
            // with zero artificial velocity resets.
            float tractiveForce = 0.0f;

            if (braking) {
                // Caliper braking torque applied to this wheel
                float wheelBrakeTorque = 0.65f * m_config.baseBrakingTorque * brakeMult * m_brakePressure;
                float brakeForceDemand = (m_wheelRadius > 0.001f) ? (wheelBrakeTorque / m_wheelRadius) : 0.0f;

                // Caliper torque retards wheel rotation towards zero
                float maxOmegaDot = wheelBrakeTorque / std::max(0.02f, m_wheelInertia);
                float dOmega = maxOmegaDot * dt;
                if (wheelAngVel > 0.0f) {
                    wheelAngVel = std::max(0.0f, wheelAngVel - dOmega);
                } else if (wheelAngVel < 0.0f) {
                    wheelAngVel = std::min(0.0f, wheelAngVel + dOmega);
                }

                // Wheel lockup detection: does braking demand exceed available tyre-ground friction?
                bool wheelLocked = (brakeForceDemand > maxFriction);
                if (!wheelLocked && m_wheelRadius > 0.001f) {
                    // Contact patch reaction torque keeps the tyre rolling with realistic slip
                    float targetOmega = surfSpeed / m_wheelRadius;
                    wheelAngVel += (targetOmega - wheelAngVel) * std::min(1.0f, 25.0f * dt);
                }

                wheelLinSpeed = wheelAngVel * m_wheelRadius;
                slipSpeed = surfSpeed - wheelLinSpeed;

                // Slope holding capacity evaluation (baseline 35 deg limit, expandable with brake upgrades)
                float sinHoldMax = std::min(1.0f, 0.585f * brakeMult);
                float maxHoldForce = 0.5f * m_chassisMass * gravity * sinHoldMax * m_brakePressure;
                maxHoldForce = std::min(maxHoldForce, maxFriction);

                bool isNearRest = (std::abs(surfSpeed) < 0.25f);

                if (isNearRest) {
                    // Near-rest regime: static friction and hill-hold
                    if (std::abs(downslopePull) <= maxHoldForce) {
                        // Slope is within holding capacity: static friction exactly cancels gravity
                        float balanceForce = -downslopePull;
                        // Smoothly damp residual velocity to zero without overshoot or snapping
                        float dampForce = -0.5f * m_chassisMass * (20.0f * surfSpeed);
                        tractiveForce = balanceForce + dampForce;
                        wheelAngVel *= std::max(0.0f, 1.0f - 24.0f * dt);
                        if (std::abs(surfSpeed) < 0.005f) {
                            wheelAngVel = 0.0f;
                        }
                    } else {
                        // Slope exceeds holding capacity: brakes resist up to maximum hold capacity,
                        // producing a smooth, controlled downhill roll under excess gravity.
                        float slideDir = (downslopePull > 0.0f) ? 1.0f : -1.0f;
                        tractiveForce = -slideDir * maxHoldForce;
                        if (m_wheelRadius > 0.001f) {
                            wheelAngVel = (surfSpeed / m_wheelRadius) * 0.40f;
                        }
                    }
                } else {
                    // Dynamic braking regime: contact-patch force opposes longitudinal motion
                    float availBrakeForce = std::min(brakeForceDemand, maxFriction);
                    if (wheelLocked) {
                        // Kinetic sliding friction during wheel lockup
                        availBrakeForce = 0.82f * maxFriction;
                    }
                    // Prevent force from reversing velocity in a single physics timestep
                    float maxStopForce = (0.5f * m_chassisMass * std::abs(surfSpeed)) / dt;
                    float effectiveForce = std::min(availBrakeForce, maxStopForce);
                    tractiveForce = -std::copysign(effectiveForce, surfSpeed);
                }
            } else {
                // Non-braking regime: standard Pacejka traction curve
                float normSlip = slipSpeed / 2.0f;
                float tractiveRatio = (2.0f * normSlip) / (1.0f + normSlip * normSlip);
                if (std::abs(normSlip) > 1.0f) {
                    float sign = (normSlip > 0.0f) ? 1.0f : -1.0f;
                    tractiveRatio = sign * std::max(std::abs(tractiveRatio), 0.88f);
                }
                tractiveForce = -std::clamp(tractiveRatio * maxFriction, -maxFriction, maxFriction);
            }

            // Apply tractive force to chassis at mount point
            Vec2 tractiveVec = tangent * tractiveForce;
            m_chassisVel += (tractiveVec / m_chassisMass) * dt;
            float trqTractive = (r.x * tractiveVec.y - r.y * tractiveVec.x) * 0.16f;
            m_chassisAngularVel += (trqTractive / m_chassisInertia) * dt;

            // Rolling resistance on terrain
            float rollResist = wheelSurface.rollingResistance * normalForce;
            if (std::abs(surfSpeed) > 0.05f && effectiveGas <= 0.01f && effectiveReverse <= 0.01f && m_brakePressure <= 0.01f) {
                float rollDir = (surfSpeed > 0.0f) ? -1.0f : 1.0f;
                m_chassisVel += tangent * (rollDir * rollResist / m_chassisMass * dt);
            }

            // Wheel rotation reaction from traction (only active when not braking)
            if (!braking) {
                float frictionDeltaOmega = -(tractiveForce * m_wheelRadius / m_wheelInertia) * dt;
                float diffBefore = targetOmega - wheelAngVel;
                wheelAngVel += frictionDeltaOmega;
                float diffAfter = targetOmega - wheelAngVel;

                // Lock to rolling speed when throttle released, braking released, and near synchronous speed
                if (diffBefore * diffAfter < 0.0f && effectiveGas <= 0.05f && effectiveReverse <= 0.05f && m_brakePressure <= 0.05f) {
                    wheelAngVel = targetOmega;
                }

                // Contact friction must never push the driven wheel past the configured
                // top-speed cap; otherwise the chassis can exceed its rated velocity.
                if (effectiveGas > 0.0f && wheelAngVel > maxDriveOmega) {
                    wheelAngVel = maxDriveOmega;
                }
            }

            // Prevent continuous wheel rotation when stationary without genuine wheel spin
            if (std::abs(surfSpeed) < 0.04f && effectiveGas <= 0.0f && effectiveReverse <= 0.0f && m_brakePressure <= 0.0f && std::abs(wheelAngVel) < 0.20f) {
                wheelAngVel = 0.0f;
            }

            // Telemetry
            outSlipSpeed = surfSpeed - wheelLinSpeed;
            outNormalForce = normalForce;
            outTangent = tangent;
        } else {
            contact = false;
            outSlipSpeed = 0.0f;
            outNormalForce = 0.0f;
            outTangent = {1.0f, 0.0f};

            // Smoothly relax towards rest length in air with critical damping
            float deltaX = m_suspRestLength - suspLen;
            suspLen += deltaX * std::min(1.0f, 15.0f * dt);
            suspVel = deltaX * 15.0f;
            wheelPos = mount + downDir * suspLen;
            wheelVel = mountVel + downDir * suspVel;

            // Radial 360-degree tyre terrain collision (prevents tyre penetration when overturned or sideways)
            if (!pointingDown) {
                float wheelGroundY = terrain.getHeight(wheelPos.x);
                Vec2 wheelNormal = terrain.getNormal(wheelPos.x);
                float targetWheelY = wheelGroundY + m_wheelRadius * std::max(0.20f, wheelNormal.y);
                float pen = targetWheelY - wheelPos.y;
                if (pen > 0.0f) {
                    contact = true;
                    Vec2 r = mount - m_chassisPos;
                    Vec2 mountV = m_chassisVel + Vec2(-m_chassisAngularVel * r.y, m_chassisAngularVel * r.x);
                    float normV = Vec2::dot(mountV, wheelNormal);
                    if (normV < 0.0f) {
                        float impactSpeed = -normV;
                        if (impactSpeed > m_lastImpactVelocity) m_lastImpactVelocity = impactSpeed;
                        float rCrossN = r.x * wheelNormal.y - r.y * wheelNormal.x;
                        float Kn = (1.0f / m_chassisMass) + (rCrossN * rCrossN) / m_chassisInertia;
                        float Jn = -(1.05f * normV) / Kn;
                        Jn = std::clamp(Jn, 0.0f, m_chassisMass * 35.0f);
                        m_chassisVel += wheelNormal * (Jn / m_chassisMass);
                        m_chassisAngularVel += (rCrossN * Jn / m_chassisInertia);

                        Vec2 wheelTan(wheelNormal.y, -wheelNormal.x);
                        float tanV = Vec2::dot(mountV, wheelTan);
                        float rCrossT = r.x * wheelTan.y - r.y * wheelTan.x;
                        float Kt = (1.0f / m_chassisMass) + (rCrossT * rCrossT) / m_chassisInertia;
                        float Jt = -std::clamp(tanV / Kt, -Jn * 0.75f, Jn * 0.75f);
                        m_chassisVel += wheelTan * (Jt / m_chassisMass);
                        m_chassisAngularVel += (rCrossT * Jt / m_chassisInertia);
                    }
                    m_chassisPos += wheelNormal * (pen * 0.50f);
                    wheelPos.y = targetWheelY;
                    wheelVel = mountV;
                    outNormalForce = m_wheelMass * gravity * 1.5f;
                    outTangent = {wheelNormal.y, -wheelNormal.x};
                }
            }

            // Airborne wheel behavior: throttle spins free wheels; reverse spins backward; brake stops them; idle spins down smoothly
            if (effectiveGas > 0.0f) {
                float topSpeedMs = (m_config.baseTopSpeedKmh * transMult) / 3.6f;
                float freeWheelTorque = m_config.basePeakTorque * torqueMult * 0.35f;
                wheelAngVel += (effectiveGas * freeWheelTorque * driveRatio / m_wheelInertia) * dt;
                float maxFreeOmega = (topSpeedMs * 1.25f) / m_wheelRadius;
                wheelAngVel = std::min(wheelAngVel, maxFreeOmega);
            } else if (effectiveReverse > 0.0f) {
                float topSpeedMs = (m_config.baseTopSpeedKmh * transMult) / 3.6f;
                float freeWheelTorque = m_config.basePeakTorque * torqueMult * 0.35f;
                wheelAngVel -= (effectiveReverse * freeWheelTorque * driveRatio / m_wheelInertia) * dt;
                float maxFreeRevOmega = (topSpeedMs * 0.60f) / m_wheelRadius;
                wheelAngVel = std::max(wheelAngVel, -maxFreeRevOmega);
            } else if (effectiveBrake > 0.0f) {
                float airBrakeTorque = m_config.baseBrakingTorque * brakeMult * m_brakePressure;
                float dOmega = (airBrakeTorque / std::max(0.05f, m_wheelInertia)) * dt;
                if (wheelAngVel > 0.0f) {
                    wheelAngVel = std::max(0.0f, wheelAngVel - dOmega);
                } else if (wheelAngVel < 0.0f) {
                    wheelAngVel = std::min(0.0f, wheelAngVel + dOmega);
                }
            } else {
                wheelAngVel *= std::clamp(1.0f - 3.5f * dt, 0.0f, 1.0f);
                if (std::abs(wheelAngVel) < 0.05f) wheelAngVel = 0.0f;
            }
        }

        // Integrate wheel angle
        wheelAng += wheelAngVel * dt;
    };

    float fourWdSplit = std::clamp(m_config.base4wdSplit + fourWdAdd, 0.0f, 0.50f);
    float rearDriveRatio = 1.0f - fourWdSplit;
    float frontDriveRatio = fourWdSplit;

    solveWheel(rearMount, m_rearSuspensionLength, m_rearSuspVel,
               m_rearWheelPos, m_rearWheelVel,
               m_rearWheelAngle, m_rearWheelAngularVel,
               rearDriveRatio, m_rearContact,
               m_rearSlipSpeed, m_rearNormalForce, m_rearContactTangent);

    solveWheel(frontMount, m_frontSuspensionLength, m_frontSuspVel,
               m_frontWheelPos, m_frontWheelVel,
               m_frontWheelAngle, m_frontWheelAngularVel,
               frontDriveRatio, m_frontContact,
               m_frontSlipSpeed, m_frontNormalForce, m_frontContactTangent);

    // 3. Stunt & In-Air Pitch Controls
    if (!m_rearContact && !m_frontContact) {
        float airPitchTorque = 780.0f * m_config.baseAirAgility * downforceMult * m_customAirGyroMultiplier;
        float pitchBack = std::max(effectiveGas, m_tiltLeftInput);
        float pitchForward = std::max(effectiveBrake, m_tiltRightInput);
        if (pitchBack > 0.0f) {
            m_chassisAngularVel += (airPitchTorque * pitchBack / m_chassisInertia) * dt;
        }
        if (pitchForward > 0.0f) {
            m_chassisAngularVel -= (airPitchTorque * pitchForward / m_chassisInertia) * dt;
        }
    } else {
        // Dynamic Weight Transfer (Poki/Fingersoft authentic squat & dive)
        if (effectiveGas > 0.05f && m_rearContact && m_frontContact && m_chassisAngle < 0.35f) {
            float squatTorque = 360.0f * effectiveGas * m_customTorqueMultiplier;
            m_chassisAngularVel += (squatTorque / m_chassisInertia) * dt;
        } else if (effectiveBrake > 0.05f && getSpeedKmh() > 2.0f) {
            float diveTorque = -420.0f * effectiveBrake;
            m_chassisAngularVel += (diveTorque / m_chassisInertia) * dt;
        }

        if (m_rearContact && !m_frontContact) {
            if (m_chassisAngle > 0.40f && m_chassisAngularVel > 0.0f) {
                m_chassisAngularVel *= std::max(0.0f, 1.0f - 10.0f * dt);
            }
            if (m_chassisAngle > 0.55f) {
                m_chassisAngularVel -= (850.0f * (m_chassisAngle - 0.55f) / m_chassisInertia) * dt;
            }
            if (effectiveBrake > 0.0f) {
                m_chassisAngularVel -= (1000.0f * effectiveBrake / m_chassisInertia) * dt;
            }
        } else if (!m_rearContact && m_frontContact) {
            if (effectiveGas > 0.0f) {
                m_chassisAngularVel += (650.0f * effectiveGas / m_chassisInertia) * dt;
            }
        }

        if (!m_rearContact || !m_frontContact || std::cos(m_chassisAngle) < 0.57f) {
            float recoveryTorque = 780.0f * m_config.baseAirAgility * downforceMult * m_customAirGyroMultiplier;
            if (m_tiltLeftInput > 0.0f) {
                m_chassisAngularVel += (recoveryTorque * m_tiltLeftInput / m_chassisInertia) * dt;
            }
            if (m_tiltRightInput > 0.0f) {
                m_chassisAngularVel -= (recoveryTorque * m_tiltRightInput / m_chassisInertia) * dt;
            }
        }
    }

    // 4. Chassis Terrain Contact & 360-Degree Silhouette Collision
    m_chassisContact = false;
    float lx_min = -m_config.spriteAnchor.x / 80.25f;
    float lx_max = (m_config.spriteWidth - m_config.spriteAnchor.x) / 80.25f;
    float ly_max = m_config.spriteAnchor.y / 80.25f;
    float ly_min = -(m_config.spriteHeight - m_config.spriteAnchor.y) / 80.25f;
    float skidY = std::min(-0.06f, ly_min - 0.04f);
    float midRoofY = ly_max;
    float hoodY = skidY + (ly_max - skidY) * 0.45f;
    float trunkY = skidY + (ly_max - skidY) * 0.50f;

    struct HullPoint {
        Vec2 localPos;
        float radius;
        bool isRoof;
    };

    const HullPoint hull[14] = {
        // Front Bumper / Nose
        {{lx_max - 0.02f, skidY + 0.08f}, 0.05f, false},                     // 0. Front lower bumper
        {{lx_max, skidY + 0.20f}, 0.05f, false},                            // 1. Front nose tip
        {{lx_max - 0.10f, hoodY}, 0.05f, false},                            // 2. Front hood leading edge

        // Cabin / Roof / Pillars
        {{m_frontMountOffset.x * 0.70f, hoodY + (midRoofY - hoodY) * 0.5f}, 0.05f, true}, // 3. Windshield base
        {{m_frontMountOffset.x * 0.45f, midRoofY - 0.02f}, 0.05f, true},    // 4. Roof front / A-pillar top
        {{m_driverSeatOffset.x, midRoofY}, 0.05f, true},                    // 5. Roof peak / center
        {{m_rearMountOffset.x * 0.55f, midRoofY - 0.02f}, 0.05f, true},     // 6. Roof rear / C-pillar top
        {{m_driverSeatOffset.x + m_driverHeadShiftX, m_driverSeatOffset.y + 0.18f + m_driverHeadShiftY}, 0.06f, true}, // 7. Driver helmet

        // Rear Bumper / Tail
        {{m_rearMountOffset.x * 0.85f, trunkY}, 0.05f, false},              // 8. Rear trunk / spoiler
        {{lx_min, skidY + 0.20f}, 0.05f, false},                            // 9. Rear tail tip
        {{lx_min + 0.02f, skidY + 0.08f}, 0.05f, false},                    // 10. Rear lower bumper

        // Underbody Skidplate
        {{lx_min + 0.20f, skidY}, 0.04f, false},                            // 11. Rear overhang underbody
        {{0.0f, skidY - 0.02f}, 0.04f, false},                              // 12. Mid chassis belly plate
        {{lx_max - 0.20f, skidY}, 0.04f, false}                             // 13. Front overhang underbody
    };

    // Evaluate dynamic hull collision impulses
    for (int i = 0; i < 14; ++i) {
        Vec2 pt = getMount(hull[i].localPos.x, hull[i].localPos.y);
        float gy = terrain.getHeight(pt.x);
        float pen = gy - (pt.y - hull[i].radius);
        if (pen > 0.0f) {
            m_chassisContact = true;
            Vec2 normal = terrain.getNormal(pt.x);
            Vec2 tangent(normal.y, -normal.x);
            Vec2 r = pt - m_chassisPos;

            // Velocity of contact point
            Vec2 ptVel = m_chassisVel + Vec2(-m_chassisAngularVel * r.y, m_chassisAngularVel * r.x);
            float normVel = Vec2::dot(ptVel, normal);

            // Inward velocity impact absorption
            if (normVel < 0.0f) {
                float impactSpeed = -normVel;
                if (impactSpeed > m_lastImpactVelocity) m_lastImpactVelocity = impactSpeed;
                float rCrossN = r.x * normal.y - r.y * normal.x;
                float Kn = (1.0f / m_chassisMass) + (rCrossN * rCrossN) / m_chassisInertia;
                float e = (std::abs(normVel) > 1.2f) ? 0.08f : 0.0f; // Plastic stop for low speed, slight restitution for hard impacts
                float Jn = -(1.0f + e) * normVel / Kn;
                Jn = std::clamp(Jn, 0.0f, m_chassisMass * 35.0f);

                m_chassisVel += normal * (Jn / m_chassisMass);
                m_chassisAngularVel += (rCrossN * Jn / m_chassisInertia);

                // Tangential friction along surface
                float surfVel = Vec2::dot(ptVel, tangent);
                float rCrossT = r.x * tangent.y - r.y * tangent.x;
                float Kt = (1.0f / m_chassisMass) + (rCrossT * rCrossT) / m_chassisInertia;
                float mu = terrain.getSurfaceAt(pt.x).friction * 0.80f;
                float Jt = -std::clamp(surfVel / Kt, -mu * Jn, mu * Jn);

                m_chassisVel += tangent * (Jt / m_chassisMass);
                m_chassisAngularVel += (rCrossT * Jt / m_chassisInertia);
            }

            // Direct smooth Baumgarte position resolution
            m_chassisPos += normal * (pen * 0.70f);
        }
    }

    // 5. Directional Aerodynamic Drag & Rigid Body Integration (Symplectic Euler)
    float speed = m_chassisVel.length();
    float airDensity = terrain.getAirDensity();

    if (airDensity > 0.0001f && speed > 0.05f) {
        // Vehicle longitudinal (front) and transverse (roof) unit vectors
        Vec2 u_long(cosA, sinA);
        Vec2 u_perp(-sinA, cosA);

        // Project velocity onto vehicle body frame
        float v_long = Vec2::dot(m_chassisVel, u_long);
        float v_perp = Vec2::dot(m_chassisVel, u_perp);

        // Vehicle aerodynamic profile factor
        float vehDragScale = 1.0f;
        switch (m_vehicleType) {
            case VehicleType::FORMULA_RACER:      vehDragScale = 0.70f; break; // Streamlined aero monocoque
            case VehicleType::SUPERCAR:           vehDragScale = 0.78f; break; // Ultra-low Cd
            case VehicleType::SPORTS_COUPE:       vehDragScale = 0.85f; break; // Aerodynamic sports silhouette
            case VehicleType::RALLY_CAR:          vehDragScale = 0.90f; break; // Rally hatchback profile
            case VehicleType::ELECTRIC_OFFROADER: vehDragScale = 1.00f; break; // Balanced offroader
            case VehicleType::OFFROADER:          vehDragScale = 1.10f; break; // Classic boxy trail rig
            case VehicleType::MUSCLE_CAR:         vehDragScale = 1.15f; break; // Wide front fascia
            case VehicleType::DESERT_RAID:        vehDragScale = 1.20f; break; // Rugged trophy truck
            case VehicleType::PICKUP_TRUCK:       vehDragScale = 1.30f; break; // High frontal area
            case VehicleType::MONSTER_TRUCK:      vehDragScale = 1.45f; break; // Huge wheels & lifted chassis
            default: vehDragScale = 1.0f; break;
        }

        // Physically grounded aerodynamic drag acceleration:
        // Streamlined frontal drag vs broadside belly/roof drag (2.8x higher)
        float k_long = 0.009f * vehDragScale * airDensity;
        float k_perp = 0.025f * vehDragScale * airDensity;

        Vec2 dragAcc = u_long * (-k_long * std::abs(v_long) * v_long)
                     + u_perp * (-k_perp * std::abs(v_perp) * v_perp);

        // Unconditionally preserve numerical stability
        float maxDragAcc = speed / dt;
        if (dragAcc.length() > maxDragAcc) {
            dragAcc = dragAcc.normalized() * maxDragAcc;
        }
        m_chassisVel += dragAcc * dt;
    }

    m_chassisVel += (gravForce / m_chassisMass) * dt;
    m_chassisVel *= 0.9995f;

    // In-air rotational damping and aerodynamic attitude stability
    if (!m_rearContact && !m_frontContact) {
        if (airDensity > 0.0001f) {
            // Aerodynamic pitch damping (opposes rotation as bumpers sweep through atmosphere)
            float aeroPitchDamp = (0.75f + 0.06f * speed) * airDensity;
            m_chassisAngularVel *= std::max(0.0f, 1.0f - aeroPitchDamp * dt);

            // Aerodynamic weather-vane torque aligns vehicle nose along velocity vector
            if (speed > 2.0f) {
                Vec2 u_long(cosA, sinA);
                Vec2 u_perp(-sinA, cosA);
                float v_long = Vec2::dot(m_chassisVel, u_long);
                float v_perp = Vec2::dot(m_chassisVel, u_perp);
                float angleOfAttack = std::atan2(v_perp, std::max(1.0f, v_long));
                float weatherVaneTorque = -angleOfAttack * (0.35f + 0.04f * speed) * airDensity;
                m_chassisAngularVel += weatherVaneTorque * dt;
            }
        } else {
            // Strict lunar vacuum: zero air resistance, zero aerodynamic attitude torque!
            // Full conservation of angular momentum in vacuum for multi-flips
            m_chassisAngularVel *= (1.0f - 0.04f * dt);
        }
    } else {
        m_chassisAngularVel *= 0.994f;
    }

    m_chassisPos += m_chassisVel * dt;
    m_chassisAngle += m_chassisAngularVel * dt;

    // Post-Integration Rigid-Body Position Projection (Constraint Solver)
    // Eliminates all residual penetration so the chassis and wheels strictly rest ON the terrain surface
    for (int pass = 0; pass < 4; ++pass) {
        float curCos = std::cos(m_chassisAngle);
        float curSin = std::sin(m_chassisAngle);
        auto getCurMount = [&](float lx, float ly) -> Vec2 {
            return {m_chassisPos.x + (lx * curCos - ly * curSin),
                    m_chassisPos.y + (lx * curSin + ly * curCos)};
        };

        // Project chassis hull points
        for (int i = 0; i < 14; ++i) {
            Vec2 pt = getCurMount(hull[i].localPos.x, hull[i].localPos.y);
            float gy = terrain.getHeight(pt.x);
            float pen = gy - (pt.y - hull[i].radius);
            if (pen > 0.0002f) {
                Vec2 norm = terrain.getNormal(pt.x);
                Vec2 r = pt - m_chassisPos;
                float rCrossN = r.x * norm.y - r.y * norm.x;
                float denom = (1.0f / m_chassisMass) + (rCrossN * rCrossN) / m_chassisInertia;
                if (denom > 0.0001f) {
                    float impulse = (pen * 0.85f) / denom;
                    m_chassisPos += norm * (impulse / m_chassisMass);
                    float deltaTheta = (rCrossN * impulse / m_chassisInertia);
                    m_chassisAngle += std::clamp(deltaTheta, -0.05f, 0.05f);
                }
            }
        }

        // Project wheel contact envelopes (active when overturned or when suspension is bottomed out)
        Vec2 downD(curSin, -curCos);
        auto checkWheelProjection = [&](const Vec2& mountOff, float suspL, float rWheel) {
            bool overturned = (curCos < 0.20f);
            bool bottomedOut = (suspL <= m_suspMinLength + 0.008f);
            if (!overturned && !bottomedOut) return;

            Vec2 m = getCurMount(mountOff.x, mountOff.y);
            Vec2 w = m + downD * suspL;
            float gy = terrain.getHeight(w.x);
            Vec2 norm = terrain.getNormal(w.x);
            float targetY = gy + rWheel * std::max(0.20f, norm.y);
            float pen = targetY - w.y;
            if (pen > 0.0005f) {
                Vec2 r = m - m_chassisPos;
                float rCrossN = r.x * norm.y - r.y * norm.x;
                float denom = (1.0f / m_chassisMass) + (rCrossN * rCrossN) / m_chassisInertia;
                if (denom > 0.0001f) {
                    float impulse = (pen * 0.65f) / denom;
                    m_chassisPos += norm * (impulse / m_chassisMass);
                    float deltaTheta = (rCrossN * impulse / m_chassisInertia);
                    m_chassisAngle += std::clamp(deltaTheta, -0.04f, 0.04f);
                }
            }
        };
        checkWheelProjection(m_rearMountOffset, m_rearSuspensionLength, m_wheelRadius);
        checkWheelProjection(m_frontMountOffset, m_frontSuspensionLength, m_wheelRadius);
    }

    // 6. TYRE ALIGNMENT RE-ANCHORING (Guarantees exact alignment under all driving speeds)
    float finalCosA = std::cos(m_chassisAngle);
    float finalSinA = std::sin(m_chassisAngle);
    Vec2 finalDownDir(finalSinA, -finalCosA);
    auto getFinalMount = [&](const Vec2& offset) -> Vec2 {
        return {m_chassisPos.x + (offset.x * finalCosA - offset.y * finalSinA),
                m_chassisPos.y + (offset.x * finalSinA + offset.y * finalCosA)};
    };
    m_rearWheelPos = getFinalMount(m_rearMountOffset) + finalDownDir * m_rearSuspensionLength;
    m_frontWheelPos = getFinalMount(m_frontMountOffset) + finalDownDir * m_frontSuspensionLength;

    // Ensure tyre circles never penetrate terrain surface under any rotation or compression
    Vec2 rMount = getFinalMount(m_rearMountOffset);
    float rearGroundY = terrain.getHeight(m_rearWheelPos.x);
    float rearTargetY = rearGroundY + m_wheelRadius * std::max(0.20f, terrain.getNormal(m_rearWheelPos.x).y);
    if (m_rearWheelPos.y < rearTargetY) {
        if (finalDownDir.y < -0.20f) {
            float neededL = (rMount.y - rearTargetY) / (-finalDownDir.y);
            m_rearSuspensionLength = std::clamp(neededL, m_suspMinLength, m_suspMaxLength);
            m_rearWheelPos = rMount + finalDownDir * m_rearSuspensionLength;
        }
        if (m_rearWheelPos.y < rearTargetY) {
            m_rearWheelPos.y = rearTargetY;
        }
    }

    Vec2 fMount = getFinalMount(m_frontMountOffset);
    float frontGroundY = terrain.getHeight(m_frontWheelPos.x);
    float frontTargetY = frontGroundY + m_wheelRadius * std::max(0.20f, terrain.getNormal(m_frontWheelPos.x).y);
    if (m_frontWheelPos.y < frontTargetY) {
        if (finalDownDir.y < -0.20f) {
            float neededL = (fMount.y - frontTargetY) / (-finalDownDir.y);
            m_frontSuspensionLength = std::clamp(neededL, m_suspMinLength, m_suspMaxLength);
            m_frontWheelPos = fMount + finalDownDir * m_frontSuspensionLength;
        }
        if (m_frontWheelPos.y < frontTargetY) {
            m_frontWheelPos.y = frontTargetY;
        }
    }

    // 7. DRIVER INERTIA & DYNAMIC RAGDOLL SYSTEM
    Vec2 linAcc = (m_chassisVel - m_prevChassisVel) / std::max(dt, 0.0001f);
    m_prevChassisVel = m_chassisVel;

    // Project acceleration into chassis local coordinate frame
    float a_long = linAcc.x * finalCosA + linAcc.y * finalSinA;
    float a_vert = -linAcc.x * finalSinA + linAcc.y * finalCosA;

    // Longitudinal lean: forward acceleration leans head back (-angle in screen space), braking leans forward (+angle)
    float targetHeadAngle = -0.045f * a_long + 0.12f * m_chassisAngularVel;
    targetHeadAngle = std::clamp(targetHeadAngle, -0.65f, 0.65f);

    float k_rot = 90.0f;
    float c_rot = 12.0f;
    float torqueRot = -k_rot * (m_driverHeadAngle - targetHeadAngle) - c_rot * m_driverHeadAngularVel;
    m_driverHeadAngularVel += torqueRot * dt;
    m_driverHeadAngle += m_driverHeadAngularVel * dt;

    // Vertical seat compression / bounce: hard landing pushes driver down into seat; airborne floats slightly
    float targetShiftY = -0.0035f * a_vert;
    targetShiftY = std::clamp(targetShiftY, -0.08f, 0.04f);
    float k_vert = 140.0f;
    float c_vert = 15.0f;
    float forceVert = -k_vert * (m_driverHeadShiftY - targetShiftY) - c_vert * m_driverHeadShiftYVel;
    m_driverHeadShiftYVel += forceVert * dt;
    m_driverHeadShiftY += m_driverHeadShiftYVel * dt;
    m_driverHeadShiftY = std::clamp(m_driverHeadShiftY, -0.08f, 0.04f);

    // Longitudinal seat harness slide
    float targetShiftX = -0.0018f * a_long;
    targetShiftX = std::clamp(targetShiftX, -0.04f, 0.04f);
    m_driverHeadShiftX += (targetShiftX - m_driverHeadShiftX) * std::min(1.0f, 15.0f * dt);

    // 8. Fatal Driver Head & Rollover Crash Check
    bool roofGroundContact = false;
    for (int i = 0; i < 14; ++i) {
        if (hull[i].isRoof) {
            Vec2 p = getFinalMount(hull[i].localPos);
            float gy = terrain.getHeight(p.x);
            if (p.y - hull[i].radius <= gy + 0.04f) {
                roofGroundContact = true;
                break;
            }
        }
    }
    updateCrashDetection(dt, terrain, roofGroundContact);

    // Resting stabilization: eliminate micro-jitter when vehicle is at rest on terrain.
    // Never freeze a vehicle on a slope steeper than its tyres/brakes can actually hold.
    float sinSlope = std::abs(terrain.getNormal(m_chassisPos.x).x);
    float sinHoldMax = std::min(1.0f, 0.585f * brakeMult);
    bool slopeCanHold = (sinSlope <= sinHoldMax + 0.02f);
    bool atRestChassis = m_chassisContact && m_chassisVel.length() < 0.08f &&
                         std::abs(m_chassisAngularVel) < 0.08f && slopeCanHold;
    bool atRestBraking = (m_rearContact || m_frontContact) && m_brakePressure > 0.3f
                         && m_chassisVel.length() < 0.01f && std::abs(m_chassisAngularVel) < 0.02f
                         && slopeCanHold;
    if ((atRestChassis || atRestBraking) && effectiveGas <= 0.01f && effectiveReverse <= 0.01f) {
        m_chassisVel = {0.0f, 0.0f};
        m_chassisAngularVel = 0.0f;
    }
}

float Vehicle::getMaxTerrainPenetration(const Terrain& terrain) const {
    float maxPen = 0.0f;
    float cosA = std::cos(m_chassisAngle);
    float sinA = std::sin(m_chassisAngle);
    auto getM = [&](float lx, float ly) -> Vec2 {
        return {m_chassisPos.x + (lx * cosA - ly * sinA),
                m_chassisPos.y + (lx * sinA + ly * cosA)};
    };

    float lx_min = -m_config.spriteAnchor.x / 80.25f;
    float lx_max = (m_config.spriteWidth - m_config.spriteAnchor.x) / 80.25f;
    float ly_max = m_config.spriteAnchor.y / 80.25f;
    float ly_min = -(m_config.spriteHeight - m_config.spriteAnchor.y) / 80.25f;
    float skidY = std::min(-0.06f, ly_min - 0.04f);
    float midRoofY = ly_max;
    float hoodY = skidY + (ly_max - skidY) * 0.45f;
    float trunkY = skidY + (ly_max - skidY) * 0.50f;

    Vec2 pts[14] = {
        {lx_max - 0.02f, skidY + 0.08f},
        {lx_max, skidY + 0.20f},
        {lx_max - 0.10f, hoodY},
        {m_frontMountOffset.x * 0.70f, hoodY + (midRoofY - hoodY) * 0.5f},
        {m_frontMountOffset.x * 0.45f, midRoofY - 0.02f},
        {m_driverSeatOffset.x, midRoofY},
        {m_rearMountOffset.x * 0.55f, midRoofY - 0.02f},
        {m_driverSeatOffset.x + m_driverHeadShiftX, m_driverSeatOffset.y + 0.18f + m_driverHeadShiftY},
        {m_rearMountOffset.x * 0.85f, trunkY},
        {lx_min, skidY + 0.20f},
        {lx_min + 0.02f, skidY + 0.08f},
        {lx_min + 0.20f, skidY},
        {0.0f, skidY - 0.02f},
        {lx_max - 0.20f, skidY}
    };

    for (int i = 0; i < 14; ++i) {
        Vec2 p = getM(pts[i].x, pts[i].y);
        float gy = terrain.getHeight(p.x);
        float pen = gy - p.y;
        if (pen > maxPen) maxPen = pen;
    }

    float rearGy = terrain.getHeight(m_rearWheelPos.x);
    float rearTargetY = rearGy + m_wheelRadius * std::max(0.20f, terrain.getNormal(m_rearWheelPos.x).y);
    float rearPen = rearTargetY - m_rearWheelPos.y;
    if (rearPen > maxPen) maxPen = rearPen;

    float frontGy = terrain.getHeight(m_frontWheelPos.x);
    float frontTargetY = frontGy + m_wheelRadius * std::max(0.20f, terrain.getNormal(m_frontWheelPos.x).y);
    float frontPen = frontTargetY - m_frontWheelPos.y;
    if (frontPen > maxPen) maxPen = frontPen;

    return maxPen;
}

Vec2 Vehicle::interpolatedChassisPos(float alpha) const {
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    return {m_prevChassisPos.x + (m_chassisPos.x - m_prevChassisPos.x) * alpha,
            m_prevChassisPos.y + (m_chassisPos.y - m_prevChassisPos.y) * alpha};
}

Vec2 Vehicle::interpolatedRearWheelPos(float alpha) const {
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    return {m_prevRearWheelPos.x + (m_rearWheelPos.x - m_prevRearWheelPos.x) * alpha,
            m_prevRearWheelPos.y + (m_rearWheelPos.y - m_prevRearWheelPos.y) * alpha};
}

Vec2 Vehicle::interpolatedFrontWheelPos(float alpha) const {
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    return {m_prevFrontWheelPos.x + (m_frontWheelPos.x - m_prevFrontWheelPos.x) * alpha,
            m_prevFrontWheelPos.y + (m_frontWheelPos.y - m_prevFrontWheelPos.y) * alpha};
}

float Vehicle::interpolatedChassisAngle(float alpha) const {
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    float diff = std::remainder(m_chassisAngle - m_prevChassisAngle, 2.0f * M_PI);
    return m_prevChassisAngle + diff * alpha;
}

float Vehicle::interpolatedRearWheelAngle(float alpha) const {
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    float diff = std::remainder(m_rearWheelAngle - m_prevRearWheelAngle, 2.0f * M_PI);
    return m_prevRearWheelAngle + diff * alpha;
}

float Vehicle::interpolatedFrontWheelAngle(float alpha) const {
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    float diff = std::remainder(m_frontWheelAngle - m_prevFrontWheelAngle, 2.0f * M_PI);
    return m_prevFrontWheelAngle + diff * alpha;
}

float Vehicle::interpolatedDriverHeadAngle(float alpha) const {
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    float diff = std::remainder(m_driverHeadAngle - m_prevDriverHeadAngle, 2.0f * M_PI);
    return m_prevDriverHeadAngle + diff * alpha;
}

Vec2 Vehicle::interpolatedDriverHeadPos(float alpha) const {
    float a = std::clamp(alpha, 0.0f, 1.0f);
    float ang = interpolatedChassisAngle(a);
    Vec2 cPos = interpolatedChassisPos(a);
    float cosA = std::cos(ang);
    float sinA = std::sin(ang);
    float shiftY = m_prevDriverHeadShiftY + (m_driverHeadShiftY - m_prevDriverHeadShiftY) * a;
    Vec2 localHead = m_driverSeatOffset + Vec2(m_driverHeadShiftX, shiftY);
    return {cPos.x + (localHead.x * cosA - localHead.y * sinA),
            cPos.y + (localHead.x * sinA + localHead.y * cosA)};
}

} // namespace Physics
