#pragma once

#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <QImage>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

#include "Camera.h"
#include "DayNightCycle.h"
#include "ParticleSystem.h"
#include "Terrain.h"
#include "Vehicle.h"
#include "NetworkTypes.h"

namespace Graphics {

/**
 * @brief Modern Qt 6 OpenGL 3.3 Core 2D Scene Renderer for Hill Climb Racing.
 *
 * Replaces CPU scanline/pixel blitting with hardware-accelerated GLSL 330 shaders:
 *  - Procedural atmospheric sky, sun/moon Mie glow, twinkling stars, and Arctic aurora
 *  - Multi-layer anti-aliased parallax mountain ridges and soft drifting clouds
 *  - World-space textured terrain triangle strip with dynamic wheel-rut deformation & surface cap
 *  - Mipmapped vehicle chassis, spinning wheels, inertia driver, coil struts, contact shadow,
 *    headlight beam, brake glow, and additive nitro exhaust flames
 *  - Spinning shaded coins, bobbing fuel canisters, and checkpoint/finish arches
 *  - Soft radial alpha/additive GPU particle system
 *  - Transparent HUD / UI framebuffer compositor
 */
class GpuSceneRenderer : protected QOpenGLExtraFunctions {
public:
    GpuSceneRenderer();
    ~GpuSceneRenderer();

    GpuSceneRenderer(const GpuSceneRenderer&) = delete;
    GpuSceneRenderer& operator=(const GpuSceneRenderer&) = delete;

    bool initialize();
    void shutdown();
    bool isInitialized() const { return m_initialized; }

    struct WorldRenderParams {
        const Camera* camera = nullptr;
        const Physics::Terrain* terrain = nullptr;
        const DayNightCycle* dayNight = nullptr;
        const ParticleSystem* particles = nullptr;
        const Physics::Vehicle* primaryVehicle = nullptr;
        const Physics::Vehicle* secondaryVehicle = nullptr;
        float secondaryOpacity = 1.0f;
        const Network::RemotePlayerState* ghostVehicle = nullptr;
        const std::vector<Network::RemotePlayerState>* remoteOpponents = nullptr;
        const std::vector<bool>* collectedMask = nullptr;
        float gameTime = 0.0f;
        float hazardTime = -1.0f;
        float alpha = 1.0f;
        int virtualWidth = 960;
        int virtualHeight = 540;
        bool hasPursuer = false;
        float pursuerX = 0.0f;
        float pursuerY = 0.0f;
    };

    void renderWorld(const WorldRenderParams& params);

    // Upload and composite a QImage (ARGB32/RGB32) over the active viewport
    void compositeOverlayImage(const QImage& image, bool alphaBlend, float boostIntensity = 0.0f, uint64_t generation = 0);

private:
    struct VertexPC {
        float x, y;
        float r, g, b, a;
    };

    struct VertexPT {
        float x, y;
        float u, v;
        float r, g, b, a;
    };

    struct TerrainVertex {
        float wx, wy;       // World position (meters)
        float depth;        // Depth below surface (meters; negative = above surface cap)
        float surfaceType;  // Encoded Physics::SurfaceType
        float tear;         // Wheel rut / grass tear [0, 1]
    };

    struct ParticleVertex {
        float x, y;
        float u, v;
        float r, g, b, a;
        float softness;
    };

    bool compileShaders();
    void createBuffers();
    void ensureSpriteTextures();
    GLuint uploadImageTexture(const QImage& img, bool mipmaps = true);

    static void unpackARGB(uint32_t argb, float& r, float& g, float& b, float& a);

    void renderSky(const LightingState& lighting, const Physics::BiomeSpec& biome,
                   const Camera& cam, float gameTime, int virtW, int virtH);
    void renderParallax(const LightingState& lighting, const Physics::BiomeSpec& biome,
                        const Camera& cam, float gameTime, int virtW, int virtH);
    void renderTerrain(const Physics::Terrain& terrain, const LightingState& lighting,
                       const Camera& cam, float gameTime, int virtW, int virtH);
    void renderMilestones(const Physics::Terrain& terrain, const LightingState& lighting,
                          const Camera& cam, int virtW, int virtH);
    void renderHazardsGpu(const Physics::Terrain& terrain, const Camera& cam,
                          float gameTime, int virtW, int virtH);
    void renderItems(const Physics::Terrain& terrain, const std::vector<bool>* collectedMask,
                     const Camera& cam, float gameTime, int virtW, int virtH);
    void renderVehicleGpu(const Physics::Vehicle& vehicle, const Physics::Terrain& terrain,
                          const LightingState& lighting, const Camera& cam,
                          float alpha, float opacity, float gameTime, int virtW, int virtH);
    void renderRemoteVehicleGpu(const Network::RemotePlayerState& state,
                                const LightingState& lighting, const Camera& cam,
                                float opacity, int virtW, int virtH);
    void renderParticlesGpu(const ParticleSystem& particles, const Camera& cam,
                            int virtW, int virtH);
    void renderRamayanaEntities(const Physics::Terrain& terrain, const WorldRenderParams& params,
                                const Camera& cam, int virtW, int virtH);

    // Immediate-mode batched GPU helpers (screen-space virtual coords -> NDC)
    void beginColorBatch();
    void pushTri(float x0, float y0, float x1, float y1, float x2, float y2,
                 float r, float g, float b, float a);
    void pushQuad(float x0, float y0, float x1, float y1,
                  float x2, float y2, float x3, float y3,
                  float r, float g, float b, float a);
    void pushLine(float x0, float y0, float x1, float y1, float thickness,
                  float r, float g, float b, float a);
    void pushCircle(float cx, float cy, float radius, int segments,
                    float r, float g, float b, float a,
                    float innerR = -1.0f, float innerG = -1.0f, float innerB = -1.0f, float innerA = -1.0f);
    void flushColorBatch(int virtW, int virtH, bool additive = false);

    void drawTexturedQuad(GLuint tex, float targetX, float targetY,
                          float imgW, float imgH, float anchorX, float anchorY,
                          float angleRad, float scale,
                          float tintR, float tintG, float tintB, float opacity,
                          int virtW, int virtH);

    bool m_initialized = false;
    bool m_spritesUploaded = false;

    std::unique_ptr<QOpenGLShaderProgram> m_skyProg;
    std::unique_ptr<QOpenGLShaderProgram> m_terrainProg;
    std::unique_ptr<QOpenGLShaderProgram> m_colorProg;
    std::unique_ptr<QOpenGLShaderProgram> m_spriteProg;
    std::unique_ptr<QOpenGLShaderProgram> m_particleProg;
    std::unique_ptr<QOpenGLShaderProgram> m_compositeProg;

    GLuint m_quadVao = 0;
    GLuint m_quadVbo = 0;

    GLuint m_terrainVao = 0;
    GLuint m_terrainVbo = 0;

    GLuint m_colorVao = 0;
    GLuint m_colorVbo = 0;

    GLuint m_spriteVao = 0;
    GLuint m_spriteVbo = 0;

    GLuint m_particleVao = 0;
    GLuint m_particleVbo = 0;

    GLuint m_overlayTex = 0;
    int m_overlayTexW = 0;
    int m_overlayTexH = 0;
    uint64_t m_lastOverlayGen = 0;

    std::vector<GLuint> m_chassisTex;
    std::vector<GLuint> m_wheelTex;
    std::vector<GLuint> m_driverTex;
    GLuint m_ravanTex = 0;
    GLuint m_jatayuTex = 0;
    GLuint m_rathaTex = 0;
    GLuint m_rathaWheelTex = 0;

    std::vector<VertexPC> m_colorBatch;
    std::vector<TerrainVertex> m_terrainVerts;
    std::vector<ParticleVertex> m_alphaParticles;
    std::vector<ParticleVertex> m_additiveParticles;
};

} // namespace Graphics
