#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace Network {

constexpr quint16 DEFAULT_PORT = 7777;
constexpr int PROTOCOL_VERSION = 2;

enum class PacketType : uint8_t {
    CONNECT_REQ = 1,
    CONNECT_RESP = 2,
    LOBBY_UPDATE = 3,
    PLAYER_READY = 4,
    RACE_START = 5,
    PLAYER_TELEMETRY = 6,
    ITEM_COLLECTED = 7,
    PLAYER_CRASHED = 8,
    PLAYER_FINISHED = 9,
    RACE_RESULT = 10,
    REMATCH = 11,
    RETURN_TO_LOBBY = 12,
    DISCONNECT = 13,
    START_COUNTDOWN = 14,
    GRAND_PRIX_NEXT_ROUND = 15,
    PAUSE_STATE = 16
};

struct PlayerLobbyInfo {
    int id = 0;
    std::string name;
    int vehicleType = 0;
    int driverType = 0;
    bool isReady = false;
    bool isHost = false;
    uint32_t color = 0xFF00E5FF;
};

struct RemotePlayerState {
    int id = 0;
    std::string name;
    uint32_t color = 0xFF00E5FF;
    int vehicleType = 0;
    int driverType = 0;

    // Kinematics & Physics
    float posX = 5.0f;
    float posY = 2.0f;
    float velX = 0.0f;
    float velY = 0.0f;
    float chassisAngle = 0.0f;
    float chassisAngularVel = 0.0f;

    // Wheels
    float rearWheelAngle = 0.0f;
    float frontWheelAngle = 0.0f;
    float rearSuspLen = 0.2f;
    float frontSuspLen = 0.2f;

    // Driver head
    float driverHeadAngle = 0.0f;

    // Game status
    float speedKmh = 0.0f;
    float fuel = 100.0f;
    float distance = 0.0f;
    int coins = 0;
    int flips = 0;
    bool isAirborne = false;
    bool isCrashed = false;
    bool isFinished = false;
    float finishTime = 0.0f;

    // Lerp interpolation targets
    float targetX = 5.0f;
    float targetY = 2.0f;
    float targetAngle = 0.0f;
};

} // namespace Network
