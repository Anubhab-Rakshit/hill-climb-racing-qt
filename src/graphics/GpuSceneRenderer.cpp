#include "GpuSceneRenderer.h"
#include "ThreadPool.h"
#include "VehicleSprites.h"
#include "UITheme.h"

#include <QDebug>
#include <QOpenGLContext>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace Graphics {

namespace {

constexpr float kPi = 3.14159265358979323846f;

// ============================================================================
// GLSL 330 Core Shaders
// ============================================================================

const char* kFullscreenVert = R"GLSL(
#version 330 core
layout(location = 0) in vec2 aPos;
out vec2 vUv;
void main() {
    vUv = aPos * 0.5 + 0.5;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)GLSL";

const char* kSkyFrag = R"GLSL(
#version 330 core
in vec2 vUv;
out vec4 FragColor;

uniform vec3 uSkyTop;
uniform vec3 uSkyBottom;
uniform vec3 uHorizonGlow;
uniform vec3 uSunColor;
uniform vec3 uMoonColor;
uniform vec2 uSunUv;
uniform vec2 uMoonUv;
uniform float uSunOpacity;
uniform float uMoonOpacity;
uniform float uStarsOpacity;
uniform float uAuroraOpacity;
uniform float uTime;
uniform float uCamX;
uniform float uAspect;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float fbm(vec2 p) {
    float v = 0.0;
    float amp = 0.5;
    for (int i = 0; i < 2; ++i) {
        v += amp * noise(p);
        p *= 2.03;
        amp *= 0.5;
    }
    return v;
}

void main() {
    // vUv.y: 0 = bottom, 1 = top
    float h = clamp(vUv.y, 0.0, 1.0);

    // Rich non-linear atmospheric sky gradient
    vec3 sky = mix(uSkyBottom, uSkyTop, pow(h, 0.72));

    // Warm horizon Mie band (minimal haze for crisp sky clarity)
    float horizonBand = exp(-abs(h - 0.10) * 8.5);
    sky = mix(sky, uHorizonGlow, horizonBand * 0.10);

    // Subtle twinkling stars at night
    if (uStarsOpacity > 0.01 && h > 0.22) {
        vec2 starUv = vec2(vUv.x * 160.0 + uCamX * 0.015, vUv.y * 90.0);
        vec2 cell = floor(starUv);
        vec2 local = fract(starUv) - 0.5;
        float rnd = hash21(cell);
        if (rnd > 0.965) {
            float twinkle = 0.65 + 0.35 * sin(uTime * (2.5 + rnd * 5.0) + rnd * 40.0);
            float dist = length(local);
            float star = smoothstep(0.24, 0.02, dist) * twinkle * uStarsOpacity * smoothstep(0.22, 0.55, h);
            sky += vec3(0.92, 0.96, 1.0) * star;
        }
    }

    // Polar Aurora ribbons (Arctic night)
    if (uAuroraOpacity > 0.01 && h > 0.35) {
        float wave = sin(vUv.x * 6.5 + uTime * 0.45 + uCamX * 0.004) * 0.08
                   + sin(vUv.x * 13.0 - uTime * 0.3) * 0.03;
        float band = exp(-abs(h - (0.68 + wave)) * 11.0);
        float curtain = fbm(vec2(vUv.x * 8.0 + uTime * 0.15, h * 3.0));
        vec3 auroraCol = mix(vec3(0.10, 0.95, 0.55), vec3(0.45, 0.30, 0.95), clamp((h - 0.55) * 2.5, 0.0, 1.0));
        sky += auroraCol * band * curtain * uAuroraOpacity * 0.75;
    }

    // Soft drifting volumetric clouds (crisper silhouette, less washout)
    if (h > 0.28) {
        vec2 cloudUv = vec2(vUv.x * 3.2 + uCamX * 0.0025 + uTime * 0.008, h * 2.4);
        float c = fbm(cloudUv);
        float cloudMask = smoothstep(0.58, 0.74, c) * smoothstep(0.28, 0.48, h) * smoothstep(0.98, 0.72, h);
        vec3 cloudCol = mix(uHorizonGlow * 0.8 + vec3(0.18), vec3(1.0), 0.72) * (1.0 - uStarsOpacity * 0.65);
        sky = mix(sky, cloudCol, cloudMask * 0.14);
    }

    // Sun disc + crisp Mie scattering halo
    if (uSunOpacity > 0.01) {
        vec2 dSun = (vUv - uSunUv) * vec2(uAspect, 1.0);
        float rSun = length(dSun);
        float disc = smoothstep(0.050, 0.042, rSun);
        float innerHalo = exp(-rSun * 9.5) * 0.42;
        float outerHalo = exp(-rSun * 3.4) * 0.12;
        sky += uSunColor * (disc * 1.15 + innerHalo + outerHalo) * uSunOpacity;
    }

    // Moon disc + subtle halo
    if (uMoonOpacity > 0.01) {
        vec2 dMoon = (vUv - uMoonUv) * vec2(uAspect, 1.0);
        float rMoon = length(dMoon);
        float disc = smoothstep(0.036, 0.029, rMoon);
        float halo = exp(-rMoon * 9.0) * 0.35;
        float crater = 0.88 + 0.12 * noise(dMoon * 85.0);
        sky += uMoonColor * (disc * crater + halo) * uMoonOpacity;
    }

    FragColor = vec4(clamp(sky, 0.0, 1.0), 1.0);
}
)GLSL";

const char* kTerrainVert = R"GLSL(
#version 330 core
layout(location = 0) in vec2 aWorldPos;
layout(location = 1) in float aDepth;
layout(location = 2) in float aSurfaceType;
layout(location = 3) in float aTear;

uniform vec2 uCamPos;
uniform float uZoom;
uniform vec2 uVirtSize;
uniform float uCenterYFrac;

out vec2 vWorldPos;
out float vDepth;
out float vSurfaceType;
out float vTear;

void main() {
    float sx = uVirtSize.x * 0.5 + (aWorldPos.x - uCamPos.x) * uZoom;
    float sy = uVirtSize.y * uCenterYFrac - (aWorldPos.y - uCamPos.y) * uZoom;

    vec2 ndc;
    ndc.x = (sx / uVirtSize.x) * 2.0 - 1.0;
    ndc.y = 1.0 - (sy / uVirtSize.y) * 2.0;

    gl_Position = vec4(ndc, 0.0, 1.0);
    vWorldPos = aWorldPos;
    vDepth = aDepth;
    vSurfaceType = aSurfaceType;
    vTear = aTear;
}
)GLSL";

const char* kTerrainFrag = R"GLSL(
#version 330 core
in vec2 vWorldPos;
in float vDepth;
in float vSurfaceType;
in float vTear;

out vec4 FragColor;

uniform vec3 uCrestColor;
uniform vec3 uTopColor;
uniform vec3 uBodyColor;
uniform vec3 uSoilColor;
uniform vec3 uBedrockColor;
uniform vec3 uAmbientColor;
uniform float uAmbientBrightness;

float hash21(vec2 p) {
    p = fract(p * vec2(127.1, 311.7));
    p += dot(p, p + 34.5);
    return fract(p.x * p.y);
}

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float fbm(vec2 p) {
    float v = 0.0;
    float amp = 0.5;
    for (int i = 0; i < 2; ++i) {
        v += amp * noise(p);
        p *= 2.1;
        amp *= 0.5;
    }
    return v;
}

void main() {
    float d = max(vDepth, 0.0);

    // Procedural world-space rock/sediment strata, embedded boulders & micro-grain
    float strataWarp = sin(vWorldPos.x * 0.42) * 0.38 + fbm(vWorldPos * 0.36) * 0.72;
    float strataBand = 0.5 + 0.5 * sin((vWorldPos.y + strataWarp) * 4.2);
    float strataRidge = smoothstep(0.72, 0.96, strataBand);
    float cobbles = noise(vWorldPos * 2.4 + vec2(0.0, strataWarp * 0.5));
    float pebbles = noise(vWorldPos * 6.2);
    float microGrain = noise(vWorldPos * 20.0);

    // Subterranean soil-to-bedrock gradient with rich geological layering
    float bedrockBlend = smoothstep(1.5, 5.6, d);
    vec3 subCol = mix(uSoilColor, uBedrockColor, bedrockBlend);

    // Stratified mineral bands + sculpted boulder highlights & crevices
    subCol *= (0.84 + 0.22 * strataBand + 0.08 * strataRidge);
    subCol = mix(subCol, subCol * 1.18, smoothstep(0.66, 0.86, cobbles) * 0.38);
    subCol = mix(subCol, subCol * 0.68, smoothstep(0.70, 0.90, pebbles) * 0.48);
    subCol *= (0.93 + 0.14 * microGrain);

    // Subsurface depth shadow (ambient occlusion)
    float depthAO = mix(1.0, 0.60, smoothstep(0.35, 7.5, d));
    subCol *= depthAO;

    // Organic surface crust thickness with fine grass-root / snow-drift wave
    float fineBlade = (noise(vec2(vWorldPos.x * 9.5, 3.7)) - 0.5) * 0.06;
    float edgeWave = (noise(vec2(vWorldPos.x * 2.6, 1.3)) - 0.5) * 0.15 + fineBlade;
    float capThickness = 0.35 + edgeWave;

    // Wheel-rut tear exposes compacted dark subsoil
    vec3 topCol = mix(uTopColor, uSoilColor * 0.64, clamp(vTear * 0.88, 0.0, 1.0));
    vec3 bodyCol = mix(uBodyColor, uSoilColor * 0.76, clamp(vTear * 0.65, 0.0, 1.0));

    // Crisp overhang drop shadow & cool subsurface bounce under the cap
    float shadowUnderCap = smoothstep(capThickness, capThickness + 0.30, d);
    subCol *= mix(0.62, 1.0, shadowUnderCap);

    // Surface-specific micro-texture (vertical turf fibers vs smooth compacted cap)
    float surfaceFiber = noise(vec2(vWorldPos.x * 16.0, d * 4.5));
    vec3 capCol = mix(uCrestColor, topCol, smoothstep(0.0, 0.085, d));
    capCol = mix(capCol, bodyCol, smoothstep(0.085, capThickness, d));
    capCol *= (0.90 + 0.14 * microGrain + 0.08 * surfaceFiber);

    // Crisp rim-lit crest highlight + subtle ice/snow specular sparkle
    float crestHighlight = 1.0 - smoothstep(0.0, 0.045, d);
    float sparkle = smoothstep(0.86, 0.98, noise(vWorldPos * 14.0)) * (1.0 - smoothstep(0.0, 0.22, d));
    capCol += vec3(0.22, 0.22, 0.18) * crestHighlight * (1.0 - vTear * 0.75);
    capCol += vec3(0.10, 0.13, 0.16) * sparkle * step(1.5, vSurfaceType);

    float inCap = 1.0 - smoothstep(capThickness - 0.05, capThickness + 0.04, d);
    vec3 finalCol = mix(subCol, capCol, inCap);

    // Apply DayNightCycle ambient lighting + clarity contrast boost
    finalCol *= uAmbientColor * uAmbientBrightness;
    float tLuma = dot(finalCol, vec3(0.299, 0.587, 0.114));
    finalCol = mix(vec3(tLuma), finalCol, 1.14);

    FragColor = vec4(clamp(finalCol, 0.0, 1.0), 1.0);
}
)GLSL";

const char* kColorVert = R"GLSL(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec4 aColor;

uniform vec2 uVirtSize;
out vec4 vColor;

void main() {
    vec2 ndc;
    ndc.x = (aPos.x / uVirtSize.x) * 2.0 - 1.0;
    ndc.y = 1.0 - (aPos.y / uVirtSize.y) * 2.0;
    gl_Position = vec4(ndc, 0.0, 1.0);
    vColor = aColor;
}
)GLSL";

const char* kColorFrag = R"GLSL(
#version 330 core
in vec4 vColor;
out vec4 FragColor;
void main() {
    FragColor = vColor;
}
)GLSL";

const char* kSpriteVert = R"GLSL(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUv;
layout(location = 2) in vec4 aColor;

uniform vec2 uVirtSize;
out vec2 vUv;
out vec4 vColor;

void main() {
    vec2 ndc;
    ndc.x = (aPos.x / uVirtSize.x) * 2.0 - 1.0;
    ndc.y = 1.0 - (aPos.y / uVirtSize.y) * 2.0;
    gl_Position = vec4(ndc, 0.0, 1.0);
    vUv = aUv;
    vColor = aColor;
}
)GLSL";

const char* kSpriteFrag = R"GLSL(
#version 330 core
in vec2 vUv;
in vec4 vColor;
out vec4 FragColor;

uniform sampler2D uTex;

void main() {
    vec4 center = texture(uTex, vUv);
    if (center.a < 0.05) discard;

    // 4-tap unsharp mask in texel space for razor-sharp vehicle decals, numbers & wheel spokes
    vec2 px = 1.0 / vec2(textureSize(uTex, 0));
    vec3 n = texture(uTex, vUv + vec2(0.0, -px.y)).rgb;
    vec3 s = texture(uTex, vUv + vec2(0.0,  px.y)).rgb;
    vec3 e = texture(uTex, vUv + vec2( px.x, 0.0)).rgb;
    vec3 w = texture(uTex, vUv + vec2(-px.x, 0.0)).rgb;
    vec3 blur = (n + s + e + w) * 0.25;
    vec3 sharpRgb = clamp(center.rgb + (center.rgb - blur) * 0.30, 0.0, 1.0);

    // Rich contrast-preserving shading without white washout
    float topGrad = clamp(1.0 - vUv.y, 0.0, 1.0);
    float underAO = mix(0.88, 1.04, smoothstep(0.06, 0.70, topGrad));

    vec3 lit = sharpRgb * vColor.rgb * underAO;

    // Subtle vibrancy boost so vehicle & character art pops crisply
    float luma = dot(lit, vec3(0.299, 0.587, 0.114));
    lit = mix(vec3(luma), lit, 1.15);

    float smoothA = smoothstep(0.05, 0.20, center.a) * vColor.a;
    FragColor = vec4(clamp(lit, 0.0, 1.0), smoothA);
}
)GLSL";

const char* kParticleVert = R"GLSL(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUv;
layout(location = 2) in vec4 aColor;
layout(location = 3) in float aSoftness;

uniform vec2 uVirtSize;
out vec2 vUv;
out vec4 vColor;
out float vSoftness;

void main() {
    vec2 ndc;
    ndc.x = (aPos.x / uVirtSize.x) * 2.0 - 1.0;
    ndc.y = 1.0 - (aPos.y / uVirtSize.y) * 2.0;
    gl_Position = vec4(ndc, 0.0, 1.0);
    vUv = aUv;
    vColor = aColor;
    vSoftness = aSoftness;
}
)GLSL";

const char* kParticleFrag = R"GLSL(
#version 330 core
in vec2 vUv;
in vec4 vColor;
in float vSoftness;
out vec4 FragColor;

void main() {
    vec2 p = vUv * 2.0 - 1.0;
    float r = length(p);
    if (r > 1.0) discard;
    float edge = clamp(vSoftness, 0.05, 0.98);
    float mask = 1.0 - smoothstep(1.0 - edge, 1.0, r);
    // Bright hot core for glowing particles
    float core = exp(-r * r * 3.2) * edge;
    vec3 col = vColor.rgb + vec3(0.25) * core;
    FragColor = vec4(clamp(col, 0.0, 1.0), vColor.a * mask);
}
)GLSL";

const char* kCompositeFrag = R"GLSL(
#version 330 core
in vec2 vUv;
out vec4 FragColor;

uniform sampler2D uOverlayTex;
uniform float uBoostIntensity;

void main() {
    // Flip Y because QImage row 0 is at the top while OpenGL UV 0 is at the bottom
    vec2 uv = vec2(vUv.x, 1.0 - vUv.y);
    vec4 c = texture(uOverlayTex, uv);

    // Contrast-Adaptive Sharpening (CAS) to keep menus, buttons & text razor-sharp on HiDPI/1080p displays
    vec2 px = 1.0 / vec2(textureSize(uOverlayTex, 0));
    vec4 n = texture(uOverlayTex, uv + vec2(0.0, -px.y));
    vec4 s = texture(uOverlayTex, uv + vec2(0.0,  px.y));
    vec4 e = texture(uOverlayTex, uv + vec2( px.x, 0.0));
    vec4 w = texture(uOverlayTex, uv + vec2(-px.x, 0.0));

    vec3 blur = (n.rgb + s.rgb + e.rgb + w.rgb) * 0.25;
    float edgeAlpha = min(min(n.a, s.a), min(e.a, w.a));
    // Apply full sharpening inside opaque UI/text, gentler near transparent outer edges to avoid halos
    float sharpAmt = mix(0.28, 0.72, smoothstep(0.15, 0.85, edgeAlpha));
    vec3 sharpRgb = clamp(c.rgb + (c.rgb - blur) * sharpAmt, 0.0, 1.0);
    float sharpA = clamp(c.a + (c.a - (n.a + s.a + e.a + w.a) * 0.25) * 0.35, 0.0, 1.0);
    vec4 uiCol = vec4(sharpRgb, sharpA);

    // Radial nitro edge streaks when boosting (no dark muddy vignette when cruising)
    vec2 centered = vUv * 2.0 - 1.0;
    float edgeDist = dot(centered, centered);
    float angle = atan(centered.y, centered.x);
    float streak = 0.65 + 0.35 * sin(angle * 28.0 + uBoostIntensity * 12.0);
    float boostGlow = smoothstep(0.60, 1.55, edgeDist) * uBoostIntensity * 0.30 * streak;
    vec4 effect = vec4(0.0, 0.88, 1.0, boostGlow);

    vec3 baseRgb = effect.rgb;
    float effectAlpha = clamp(boostGlow, 0.0, 0.45);
    vec3 rgb = mix(baseRgb, uiCol.rgb, uiCol.a);
    float alpha = clamp(uiCol.a + effectAlpha * (1.0 - uiCol.a), 0.0, 1.0);
    FragColor = vec4(rgb, alpha);
}
)GLSL";

} // namespace

// ============================================================================
// Lifecycle
// ============================================================================

GpuSceneRenderer::GpuSceneRenderer() = default;

GpuSceneRenderer::~GpuSceneRenderer() = default;

bool GpuSceneRenderer::initialize() {
    if (m_initialized) return true;
    initializeOpenGLFunctions();

    if (!compileShaders()) {
        return false;
    }

    createBuffers();
    m_initialized = true;
    return true;
}

void GpuSceneRenderer::shutdown() {
    if (!m_initialized) return;

    auto delBuf = [this](GLuint& b) {
        if (b) { glDeleteBuffers(1, &b); b = 0; }
    };
    auto delVao = [this](GLuint& v) {
        if (v) { glDeleteVertexArrays(1, &v); v = 0; }
    };
    auto delTexVec = [this](std::vector<GLuint>& vec) {
        for (GLuint t : vec) {
            if (t) glDeleteTextures(1, &t);
        }
        vec.clear();
    };

    delBuf(m_quadVbo); delVao(m_quadVao);
    delBuf(m_terrainVbo); delVao(m_terrainVao);
    delBuf(m_colorVbo); delVao(m_colorVao);
    delBuf(m_spriteVbo); delVao(m_spriteVao);
    delBuf(m_particleVbo); delVao(m_particleVao);

    if (m_overlayTex) {
        glDeleteTextures(1, &m_overlayTex);
        m_overlayTex = 0;
    }

    delTexVec(m_chassisTex);
    delTexVec(m_wheelTex);
    delTexVec(m_driverTex);
    auto delTex = [this](GLuint& t) { if (t) { glDeleteTextures(1, &t); t = 0; } };
    delTex(m_ravanTex);
    delTex(m_jatayuTex);
    delTex(m_rathaTex);
    delTex(m_rathaWheelTex);

    m_skyProg.reset();
    m_terrainProg.reset();
    m_colorProg.reset();
    m_spriteProg.reset();
    m_particleProg.reset();
    m_compositeProg.reset();

    m_spritesUploaded = false;
    m_initialized = false;
}

bool GpuSceneRenderer::compileShaders() {
    const bool isES = QOpenGLContext::currentContext() && QOpenGLContext::currentContext()->isOpenGLES();
    auto adaptShader = [isES](const char* src) -> QByteArray {
        QByteArray out(src);
        if (isES) {
            out.replace("#version 330 core", "#version 300 es\nprecision highp float;\n");
        }
        return out;
    };

    auto buildProg = [&](const char* vs, const char* fs, const char* name) -> std::unique_ptr<QOpenGLShaderProgram> {
        auto prog = std::make_unique<QOpenGLShaderProgram>();
        if (!prog->addShaderFromSourceCode(QOpenGLShader::Vertex, adaptShader(vs))) {
            qWarning("GpuSceneRenderer [%s] vertex shader error: %s", name, qPrintable(prog->log()));
            return nullptr;
        }
        if (!prog->addShaderFromSourceCode(QOpenGLShader::Fragment, adaptShader(fs))) {
            qWarning("GpuSceneRenderer [%s] fragment shader error: %s", name, qPrintable(prog->log()));
            return nullptr;
        }
        if (!prog->link()) {
            qWarning("GpuSceneRenderer [%s] link error: %s", name, qPrintable(prog->log()));
            return nullptr;
        }
        return prog;
    };

    m_skyProg = buildProg(kFullscreenVert, kSkyFrag, "sky");
    m_terrainProg = buildProg(kTerrainVert, kTerrainFrag, "terrain");
    m_colorProg = buildProg(kColorVert, kColorFrag, "color");
    m_spriteProg = buildProg(kSpriteVert, kSpriteFrag, "sprite");
    m_particleProg = buildProg(kParticleVert, kParticleFrag, "particle");
    m_compositeProg = buildProg(kFullscreenVert, kCompositeFrag, "composite");

    return m_skyProg && m_terrainProg && m_colorProg && m_spriteProg && m_particleProg && m_compositeProg;
}

void GpuSceneRenderer::createBuffers() {
    // Fullscreen quad
    const float quadVerts[12] = {
        -1.0f, -1.0f,  1.0f, -1.0f,  1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,  1.0f, -1.0f,  1.0f
    };
    glGenVertexArrays(1, &m_quadVao);
    glGenBuffers(1, &m_quadVbo);
    glBindVertexArray(m_quadVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);

    // Dynamic terrain VAO/VBO
    glGenVertexArrays(1, &m_terrainVao);
    glGenBuffers(1, &m_terrainVbo);
    glBindVertexArray(m_terrainVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_terrainVbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(TerrainVertex),
                          reinterpret_cast<void*>(offsetof(TerrainVertex, wx)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(TerrainVertex),
                          reinterpret_cast<void*>(offsetof(TerrainVertex, depth)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(TerrainVertex),
                          reinterpret_cast<void*>(offsetof(TerrainVertex, surfaceType)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(TerrainVertex),
                          reinterpret_cast<void*>(offsetof(TerrainVertex, tear)));

    // Dynamic color batch VAO/VBO
    glGenVertexArrays(1, &m_colorVao);
    glGenBuffers(1, &m_colorVbo);
    glBindVertexArray(m_colorVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_colorVbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(VertexPC),
                          reinterpret_cast<void*>(offsetof(VertexPC, x)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(VertexPC),
                          reinterpret_cast<void*>(offsetof(VertexPC, r)));

    // Dynamic sprite quad VAO/VBO
    glGenVertexArrays(1, &m_spriteVao);
    glGenBuffers(1, &m_spriteVbo);
    glBindVertexArray(m_spriteVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_spriteVbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(VertexPT),
                          reinterpret_cast<void*>(offsetof(VertexPT, x)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(VertexPT),
                          reinterpret_cast<void*>(offsetof(VertexPT, u)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(VertexPT),
                          reinterpret_cast<void*>(offsetof(VertexPT, r)));

    // Dynamic particle batch VAO/VBO
    glGenVertexArrays(1, &m_particleVao);
    glGenBuffers(1, &m_particleVbo);
    glBindVertexArray(m_particleVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_particleVbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(ParticleVertex),
                          reinterpret_cast<void*>(offsetof(ParticleVertex, x)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(ParticleVertex),
                          reinterpret_cast<void*>(offsetof(ParticleVertex, u)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(ParticleVertex),
                          reinterpret_cast<void*>(offsetof(ParticleVertex, r)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(ParticleVertex),
                          reinterpret_cast<void*>(offsetof(ParticleVertex, softness)));

    glBindVertexArray(0);
}

GLuint GpuSceneRenderer::uploadImageTexture(const QImage& img, bool mipmaps) {
    if (img.isNull()) return 0;
    QImage rgba = img.convertToFormat(QImage::Format_RGBA8888);

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, rgba.width(), rgba.height(), 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, rgba.constBits());
    if (mipmaps) {
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    } else {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

void GpuSceneRenderer::ensureSpriteTextures() {
    if (m_spritesUploaded) return;
    VehicleSprites::init();

    const size_t vCount = static_cast<size_t>(Physics::VehicleType::COUNT);
    const size_t dCount = static_cast<size_t>(Physics::DriverType::COUNT);

    m_chassisTex.resize(vCount, 0);
    m_wheelTex.resize(vCount, 0);
    m_driverTex.resize(dCount, 0);

    for (size_t i = 0; i < vCount; ++i) {
        auto vt = static_cast<Physics::VehicleType>(i);
        m_chassisTex[i] = uploadImageTexture(VehicleSprites::getChassisSprite(vt), true);
        m_wheelTex[i] = uploadImageTexture(VehicleSprites::getWheelSprite(vt), true);
    }
    for (size_t i = 0; i < dCount; ++i) {
        auto dt = static_cast<Physics::DriverType>(i);
        m_driverTex[i] = uploadImageTexture(VehicleSprites::getDriverSprite(dt), true);
    }

    // --- Ramayana Epic Character & Mythological Chariot Sprites ---
    // 1. Ravan (10-Headed Demon King) in Golden Pushpaka Vimana (260x200)
    {
        QImage img(260, 200, QImage::Format_RGBA8888);
        img.fill(Qt::transparent);
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);

        // Flowing crimson royal cape behind Ravan
        QPainterPath cape;
        cape.moveTo(118, 72);
        cape.quadTo(54, 88, 32, 134);
        cape.lineTo(106, 138);
        cape.closeSubpath();
        p.setPen(QPen(QColor(255, 200, 60), 2.0));
        p.setBrush(QColor(175, 16, 28));
        p.drawPath(cape);

        // Ten-headed Ravan flanking heads (4 left, 5 right) + central main head
        auto drawHead = [&](qreal hx, qreal hy, qreal r, bool mainHead) {
            // Golden Mukut (ornate crown)
            QPolygonF crown;
            crown << QPointF(hx - r * 0.85, hy - r * 0.45)
                  << QPointF(hx - r * 0.50, hy - r * 1.45)
                  << QPointF(hx, hy - r * 1.85)
                  << QPointF(hx + r * 0.50, hy - r * 1.45)
                  << QPointF(hx + r * 0.85, hy - r * 0.45);
            p.setPen(QPen(QColor(140, 80, 0), 1.4));
            p.setBrush(QColor(255, 204, 48));
            p.drawPolygon(crown);

            // Face (deep bronze-plum skin)
            p.setPen(QPen(QColor(40, 12, 18), 1.5));
            p.setBrush(mainHead ? QColor(118, 42, 46) : QColor(96, 36, 44));
            p.drawEllipse(QPointF(hx, hy), r, r * 1.06);

            // Fierce glowing eyes + Tripundra tilak on main head
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 60, 30));
            p.drawEllipse(QPointF(hx + r * 0.25, hy - r * 0.12), r * 0.22, r * 0.16);
            if (mainHead) {
                p.setBrush(QColor(255, 230, 160));
                p.drawRect(QRectF(hx - r * 0.35, hy - r * 0.48, r * 0.70, 2.2));
                // Curled royal mustache
                p.setPen(QPen(QColor(20, 10, 12), 2.2));
                p.drawArc(QRectF(hx - r * 0.5, hy + r * 0.08, r * 0.6, r * 0.35), 180 * 16, 160 * 16);
                p.drawArc(QRectF(hx + r * 0.05, hy + r * 0.08, r * 0.6, r * 0.35), 200 * 16, 160 * 16);
            }
        };

        for (int i = -4; i <= 5; ++i) {
            if (i == 0) continue;
            qreal hx = 132 + i * 10.5;
            qreal hy = 56 + std::abs(i) * 1.8;
            drawHead(hx, hy, 8.2, false);
        }
        drawHead(132, 54, 13.5, true);

        // Golden Armored Torso & Sash
        p.setPen(QPen(QColor(130, 70, 10), 2.0));
        p.setBrush(QColor(240, 180, 42));
        p.drawRoundedRect(QRectF(112, 68, 40, 48), 8, 8);
        p.setBrush(QColor(190, 24, 34));
        p.drawRect(QRectF(114, 96, 36, 12));

        // Raised Arms with Golden Bow & Curved Sword
        p.setPen(QPen(QColor(255, 210, 80), 3.0));
        p.drawArc(QRectF(152, 42, 28, 64), -75 * 16, 150 * 16); // Bow
        p.setPen(QPen(QColor(225, 235, 250), 3.2));
        p.drawLine(QPointF(112, 82), QPointF(80, 44)); // Sword blade

        // Ornate Golden Pushpaka Vimana Chariot Hull
        QPainterPath hull;
        hull.moveTo(46, 124);
        hull.lineTo(208, 118);
        hull.quadTo(246, 98, 250, 80); // Swan/Garuda curved prow
        hull.quadTo(234, 138, 194, 156);
        hull.lineTo(72, 156);
        hull.quadTo(42, 146, 46, 124);
        p.setPen(QPen(QColor(145, 78, 8), 2.5));
        QLinearGradient goldGrad(50, 110, 50, 160);
        goldGrad.setColorAt(0.0, QColor(255, 224, 92));
        goldGrad.setColorAt(0.6, QColor(232, 162, 24));
        goldGrad.setColorAt(1.0, QColor(158, 92, 10));
        p.setBrush(goldGrad);
        p.drawPath(hull);

        // Crimson & Gold Decorative Canopy Pillars
        p.setBrush(QColor(168, 18, 28));
        p.drawRect(QRectF(88, 124, 88, 16));

        // Twin Spinning Golden Chakra Wheels
        auto drawWheel = [&](qreal wx, qreal wy, qreal wr) {
            p.setPen(QPen(QColor(140, 75, 5), 2.2));
            p.setBrush(QColor(255, 206, 56));
            p.drawEllipse(QPointF(wx, wy), wr, wr);
            p.setBrush(QColor(120, 20, 20));
            p.drawEllipse(QPointF(wx, wy), wr * 0.42, wr * 0.42);
        };
        drawWheel(94, 164, 20);
        drawWheel(178, 164, 20);

        m_ravanTex = uploadImageTexture(img, true);
    }

    // 2. Noble Jatayu (Royal Golden-Brown Eagle, 160x110)
    {
        QImage img(160, 110, QImage::Format_RGBA8888);
        img.fill(Qt::transparent);
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);

        // Outstretched feathered wings
        QPainterPath wings;
        wings.moveTo(80, 54);
        wings.quadTo(42, 12, 10, 26);
        wings.quadTo(32, 52, 68, 62);
        wings.lineTo(94, 62);
        wings.quadTo(128, 52, 150, 24);
        wings.quadTo(118, 10, 80, 54);
        p.setPen(QPen(QColor(82, 44, 12), 2.0));
        p.setBrush(QColor(186, 122, 42));
        p.drawPath(wings);

        // Tail fan
        QPolygonF tail;
        tail << QPointF(68, 60) << QPointF(42, 92) << QPointF(68, 86);
        p.setBrush(QColor(135, 78, 22));
        p.drawPolygon(tail);

        // Golden chest & head
        p.setBrush(QColor(238, 184, 64));
        p.drawEllipse(QPointF(84, 56), 18, 12);
        p.drawEllipse(QPointF(104, 46), 10, 9);

        // Hooked golden beak
        QPolygonF beak;
        beak << QPointF(112, 43) << QPointF(128, 48) << QPointF(112, 52);
        p.setBrush(QColor(255, 220, 72));
        p.drawPolygon(beak);

        m_jatayuTex = uploadImageTexture(img, true);
    }

    // 3. Mythological Celestial Chariot ("Divya Ratha", 320x150) & Chakra Wheel (96x96)
    {
        QImage img(320, 150, QImage::Format_RGBA8888);
        img.fill(Qt::transparent);
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);

        // Fluttering Saffron Victory Flag
        p.setPen(QPen(QColor(210, 150, 20), 3.0));
        p.drawLine(QPointF(118, 72), QPointF(118, 12));
        QPainterPath flag;
        flag.moveTo(118, 12);
        flag.quadTo(84, 6, 54, 24);
        flag.quadTo(82, 34, 118, 36);
        flag.closeSubpath();
        p.setPen(QPen(QColor(255, 210, 60), 1.5));
        p.setBrush(QColor(255, 112, 16));
        p.drawPath(flag);

        // Ornate Golden Chariot Canopy & Pillars
        p.setPen(QPen(QColor(150, 82, 10), 2.2));
        p.setBrush(QColor(255, 206, 56));
        p.drawRect(QRectF(108, 46, 8, 52));
        p.drawRect(QRectF(186, 46, 8, 52));
        QPolygonF roof;
        roof << QPointF(94, 48) << QPointF(150, 22) << QPointF(208, 48);
        p.drawPolygon(roof);

        // Carved Golden Chariot Body with Saffron Trim
        QPainterPath body;
        body.moveTo(34, 96);
        body.lineTo(246, 90);
        body.quadTo(298, 66, 306, 46); // Raised Garuda prow
        body.quadTo(296, 112, 244, 126);
        body.lineTo(54, 126);
        body.quadTo(28, 118, 34, 96);
        QLinearGradient rg(40, 80, 40, 130);
        rg.setColorAt(0.0, QColor(255, 230, 105));
        rg.setColorAt(0.55, QColor(238, 168, 28));
        rg.setColorAt(1.0, QColor(168, 96, 12));
        p.setBrush(rg);
        p.drawPath(body);

        // Saffron & Crimson Sacred Panel
        p.setBrush(QColor(216, 62, 18));
        p.drawRoundedRect(QRectF(72, 96, 152, 20), 6, 6);

        m_rathaTex = uploadImageTexture(img, true);

        // Golden Chakra Wheel (96x96)
        QImage wimg(96, 96, QImage::Format_RGBA8888);
        wimg.fill(Qt::transparent);
        QPainter wp(&wimg);
        wp.setRenderHint(QPainter::Antialiasing, true);
        wp.setPen(QPen(QColor(135, 72, 8), 3.0));
        wp.setBrush(QColor(255, 208, 52));
        wp.drawEllipse(QPointF(48, 48), 42, 42);
        wp.setBrush(QColor(72, 24, 14));
        wp.drawEllipse(QPointF(48, 48), 32, 32);
        wp.setPen(QPen(QColor(255, 218, 76), 4.0));
        for (int s = 0; s < 8; ++s) {
            double ang = s * kPi * 0.25;
            wp.drawLine(QPointF(48, 48), QPointF(48 + std::cos(ang) * 34, 48 + std::sin(ang) * 34));
        }
        wp.setBrush(QColor(255, 110, 20));
        wp.drawEllipse(QPointF(48, 48), 10, 10);
        m_rathaWheelTex = uploadImageTexture(wimg, true);
    }

    m_spritesUploaded = true;
}

void GpuSceneRenderer::unpackARGB(uint32_t argb, float& r, float& g, float& b, float& a) {
    a = static_cast<float>((argb >> 24) & 0xFF) / 255.0f;
    r = static_cast<float>((argb >> 16) & 0xFF) / 255.0f;
    g = static_cast<float>((argb >> 8) & 0xFF) / 255.0f;
    b = static_cast<float>(argb & 0xFF) / 255.0f;
}

// ============================================================================
// Master World Render Pass
// ============================================================================

void GpuSceneRenderer::renderWorld(const WorldRenderParams& params) {
    if (!m_initialized || !params.camera || !params.terrain || !params.dayNight) return;
    ensureSpriteTextures();

    const Camera& cam = *params.camera;
    const Physics::Terrain& terrain = *params.terrain;
    const Physics::BiomeSpec& biome = terrain.getBiomeSpec();
    const int virtW = params.virtualWidth;
    const int virtH = params.virtualHeight;

    LightingState lighting = params.dayNight->getLighting(biome.id, virtW, virtH, cam.x());

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // 1. Atmospheric Sky, Sun/Moon, Stars, Aurora & Soft Clouds
    renderSky(lighting, biome, cam, params.gameTime, virtW, virtH);

    // 2. Multi-Layer Parallax Mountain Ridges with Aerial Perspective Fog
    renderParallax(lighting, biome, cam, params.gameTime, virtW, virtH);

    // 3. Hardware-Textured Procedural Terrain Mesh + Wheel-Rut Deformation
    renderTerrain(terrain, lighting, cam, params.gameTime, virtW, virtH);

    // 4. Biome Hazards + Checkpoint Arches & Distance Milestone Posts
    const float hTime = (params.hazardTime >= 0.0f) ? params.hazardTime : params.gameTime;
    renderHazardsGpu(terrain, cam, hTime, virtW, virtH);
    renderMilestones(terrain, lighting, cam, virtW, virtH);

    // 5. Spinning Shaded Coins & Glowing Fuel Canisters
    renderItems(terrain, params.collectedMask, cam, params.gameTime, virtW, virtH);

    // 6. Ghost & Remote Opponent Vehicles
    if (params.ghostVehicle) {
        renderRemoteVehicleGpu(*params.ghostVehicle, lighting, cam, 0.55f, virtW, virtH);
    }
    if (params.remoteOpponents) {
        for (const auto& opp : *params.remoteOpponents) {
            renderRemoteVehicleGpu(opp, lighting, cam, 0.92f, virtW, virtH);
        }
    }
    if (params.secondaryVehicle) {
        renderVehicleGpu(*params.secondaryVehicle, terrain, lighting, cam,
                         params.alpha, params.secondaryOpacity, params.gameTime, virtW, virtH);
    }

    // 7. Primary Player Vehicle (Contact shadow, struts, mipmapped chassis/wheels, headlights, boost flame)
    if (params.primaryVehicle) {
        renderVehicleGpu(*params.primaryVehicle, terrain, lighting, cam,
                         params.alpha, 1.0f, params.gameTime, virtW, virtH);
    }

    // 8. Soft Radial Alpha & Additive GPU Particles
    if (params.particles) {
        renderParticlesGpu(*params.particles, cam, virtW, virtH);
    }

    // 9. Ramayana Special Event Entities (Ravan's Pushpaka Vimana Pursuer & Jatayu)
    if (biome.id == "lanka") {
        renderRamayanaEntities(terrain, params, cam, virtW, virtH);
    }
}

// ============================================================================
// 1. Sky Pass
// ============================================================================

void GpuSceneRenderer::renderSky(const LightingState& lighting, const Physics::BiomeSpec& /*biome*/,
                                 const Camera& cam, float gameTime, int virtW, int virtH) {
    float tr, tg, tb, ta;
    float br, bg, bb, ba;
    float hr, hg, hb, ha;
    float sr, sg, sb, sa;
    float mr, mg, mb, ma;

    unpackARGB(lighting.skyTopColor, tr, tg, tb, ta);
    unpackARGB(lighting.skyBottomColor, br, bg, bb, ba);
    unpackARGB(lighting.horizonGlowColor, hr, hg, hb, ha);
    unpackARGB(lighting.sunColor, sr, sg, sb, sa);
    unpackARGB(lighting.moonColor, mr, mg, mb, ma);

    m_skyProg->bind();
    m_skyProg->setUniformValue("uSkyTop", tr, tg, tb);
    m_skyProg->setUniformValue("uSkyBottom", br, bg, bb);
    m_skyProg->setUniformValue("uHorizonGlow", hr, hg, hb);
    m_skyProg->setUniformValue("uSunColor", sr, sg, sb);
    m_skyProg->setUniformValue("uMoonColor", mr, mg, mb);
    m_skyProg->setUniformValue("uSunUv",
                               lighting.sunScreenX / static_cast<float>(virtW),
                               1.0f - lighting.sunScreenY / static_cast<float>(virtH));
    m_skyProg->setUniformValue("uMoonUv",
                               lighting.moonScreenX / static_cast<float>(virtW),
                               1.0f - lighting.moonScreenY / static_cast<float>(virtH));
    m_skyProg->setUniformValue("uSunOpacity", lighting.sunOpacity);
    m_skyProg->setUniformValue("uMoonOpacity", lighting.moonOpacity);
    m_skyProg->setUniformValue("uStarsOpacity", lighting.starsOpacity);
    m_skyProg->setUniformValue("uAuroraOpacity", lighting.auroraOpacity);
    m_skyProg->setUniformValue("uTime", gameTime);
    m_skyProg->setUniformValue("uCamX", cam.x());
    m_skyProg->setUniformValue("uAspect", static_cast<float>(virtW) / static_cast<float>(virtH));

    glBindVertexArray(m_quadVao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    m_skyProg->release();
}

// ============================================================================
// 2. Multi-Layer Parallax Mountain Ridges
// ============================================================================

void GpuSceneRenderer::renderParallax(const LightingState& lighting, const Physics::BiomeSpec& biome,
                                      const Camera& cam, float /*gameTime*/, int virtW, int virtH) {
    float mr, mg, mb, ma;
    float hr, hg, hb, ha;
    float ar, ag, ab, aa;
    unpackARGB(biome.mountainColor, mr, mg, mb, ma);
    unpackARGB(lighting.skyBottomColor, hr, hg, hb, ha);
    unpackARGB(lighting.ambientColor, ar, ag, ab, aa);

    struct RidgeLayer {
        float parallax;
        float baseYFrac;
        float amp;
        float freq1;
        float freq2;
        float hazeBlend;
        float shade;
        float phase;
    };

    const RidgeLayer layers[3] = {
        {0.08f, 0.56f, 92.0f, 0.0036f, 0.0085f, 0.10f, 1.05f, 0.0f},
        {0.18f, 0.64f, 68.0f, 0.0052f, 0.0130f, 0.03f, 0.85f, 2.1f},
        {0.34f, 0.73f, 44.0f, 0.0078f, 0.0195f, 0.00f, 0.68f, 4.4f}
    };

    const bool isLanka = (biome.id == "lanka");
    float lankaStage12 = 0.0f;
    float lankaStage23 = 0.0f;
    if (isLanka) {
        auto smooth01 = [](float v) {
            v = std::clamp(v, 0.0f, 1.0f);
            return v * v * (3.0f - 2.0f * v);
        };
        lankaStage12 = smooth01((cam.x() - 660.0f) / 80.0f);
        lankaStage23 = smooth01((cam.x() - 1360.0f) / 80.0f);
        // Tint mountain ridge base color per Ramayana stage
        float r1 = 0.14f, g1 = 0.22f, b1 = 0.14f; // Panchavati deep forest
        float r2 = 0.10f, g2 = 0.24f, b2 = 0.38f; // Southern Ocean deep indigo
        float r3 = 0.48f, g3 = 0.28f, b3 = 0.10f; // Golden Lanka warm bronze
        float r12 = r1 + (r2 - r1) * lankaStage12;
        float g12 = g1 + (g2 - g1) * lankaStage12;
        float b12 = b1 + (b2 - b1) * lankaStage12;
        mr = r12 + (r3 - r12) * lankaStage23;
        mg = g12 + (g3 - g12) * lankaStage23;
        mb = b12 + (b3 - b12) * lankaStage23;
    }

    const int slices = 96;
    const float dx = static_cast<float>(virtW) / static_cast<float>(slices);
    const float camShiftY = std::clamp(cam.y() * 1.4f, -40.0f, 55.0f);

    beginColorBatch();

    for (int li = 0; li < 3; ++li) {
        const auto& layer = layers[li];
        float lr = (mr * layer.shade * ar * lighting.ambientBrightness) * (1.0f - layer.hazeBlend)
                 + hr * layer.hazeBlend;
        float lg = (mg * layer.shade * ag * lighting.ambientBrightness) * (1.0f - layer.hazeBlend)
                 + hg * layer.hazeBlend;
        float lb = (mb * layer.shade * ab * lighting.ambientBrightness) * (1.0f - layer.hazeBlend)
                 + hb * layer.hazeBlend;

        // Minimal valley mist so mountain ridges remain crystal clear
        const float mistBlend = (li == 0) ? 0.06f : 0.0f;
        float baseR = lr * (1.0f - mistBlend) + hr * mistBlend;
        float baseG = lg * (1.0f - mistBlend) + hg * mistBlend;
        float baseB = lb * (1.0f - mistBlend) + hb * mistBlend;

        // Subtle atmospheric rim highlight along the mountain ridge crest
        float rimR = std::min(1.0f, lr * 1.12f + hr * 0.10f);
        float rimG = std::min(1.0f, lg * 1.12f + hg * 0.10f);
        float rimB = std::min(1.0f, lb * 1.12f + hb * 0.12f);

        auto ridgeY = [&](float sx) -> float {
            float wx = sx + cam.x() * cam.zoom() * layer.parallax;
            float n1 = std::sin(wx * layer.freq1 + layer.phase);
            float n2 = std::sin(wx * layer.freq2 - layer.phase * 1.3f) * 0.48f;
            float n3 = std::sin(wx * layer.freq2 * 2.15f + 0.7f) * 0.18f;
            return virtH * layer.baseYFrac + camShiftY * layer.parallax - (n1 + n2 + n3) * layer.amp;
        };

        for (int i = 0; i < slices; ++i) {
            float x0 = i * dx;
            float x1 = (i + 1) * dx;
            float y0 = ridgeY(x0);
            float y1 = ridgeY(x1);
            float yb = static_cast<float>(virtH);

            // Gradient quad from crest down to misty valley floor
            m_colorBatch.push_back({x0, y0, rimR, rimG, rimB, 1.0f});
            m_colorBatch.push_back({x1, y1, rimR, rimG, rimB, 1.0f});
            m_colorBatch.push_back({x1, yb, baseR, baseG, baseB, 1.0f});

            m_colorBatch.push_back({x0, y0, rimR, rimG, rimB, 1.0f});
            m_colorBatch.push_back({x1, yb, baseR, baseG, baseB, 1.0f});
            m_colorBatch.push_back({x0, yb, baseR, baseG, baseB, 1.0f});
        }
    }

    // Ramayana Era Midground Landmarks across the 3 Stages
    if (isLanka) {
        const float horizonY = virtH * 0.74f + camShiftY * 0.25f;
        const float stage1Alpha = 1.0f - lankaStage12;
        const float stage2Alpha = lankaStage12 * (1.0f - lankaStage23);
        const float stage3Alpha = lankaStage23;

        // Stage 1 (0..700m): Panchavati Forest Trees & Ancient Ashram Torana Arches
        if (stage1Alpha > 0.02f) {
            const float scroll = cam.x() * cam.zoom() * 0.28f;
            const int spacing = 140;
            const int startIdx = static_cast<int>(std::floor(scroll / spacing)) - 1;
            for (int k = 0; k < 10; ++k) {
                int idx = startIdx + k;
                float sx = idx * spacing - scroll;
                float ty = horizonY + std::sin(idx * 1.7f) * 14.0f;
                if (idx % 3 == 0) {
                    // Ancient Carved Torana Temple Gate
                    float pH = 72.0f;
                    pushQuad(sx - 22.0f, ty - pH, sx - 14.0f, ty - pH, sx - 14.0f, virtH, sx - 22.0f, virtH,
                             0.16f, 0.08f, 0.08f, 0.92f * stage1Alpha);
                    pushQuad(sx + 14.0f, ty - pH, sx + 22.0f, ty - pH, sx + 22.0f, virtH, sx + 14.0f, virtH,
                             0.16f, 0.08f, 0.08f, 0.92f * stage1Alpha);
                    pushQuad(sx - 30.0f, ty - pH - 12.0f, sx + 30.0f, ty - pH - 12.0f,
                             sx + 24.0f, ty - pH, sx - 24.0f, ty - pH,
                             0.24f, 0.11f, 0.07f, 0.94f * stage1Alpha);
                    pushTri(sx - 18.0f, ty - pH - 12.0f, sx, ty - pH - 28.0f, sx + 18.0f, ty - pH - 12.0f,
                            0.42f, 0.18f, 0.06f, 0.94f * stage1Alpha);
                } else {
                    // Panchavati Banyan / Palm Silhouette
                    float h = 58.0f + (std::abs(idx) % 3) * 18.0f;
                    pushQuad(sx - 5.0f, ty - h, sx + 5.0f, ty - h, sx + 7.0f, virtH, sx - 7.0f, virtH,
                             0.07f, 0.10f, 0.06f, 0.92f * stage1Alpha);
                    pushCircle(sx, ty - h, 28.0f, 12, 0.06f, 0.13f, 0.07f, 0.90f * stage1Alpha);
                    pushCircle(sx - 18.0f, ty - h + 8.0f, 19.0f, 10, 0.08f, 0.15f, 0.08f, 0.88f * stage1Alpha);
                    pushCircle(sx + 18.0f, ty - h + 8.0f, 19.0f, 10, 0.08f, 0.15f, 0.08f, 0.88f * stage1Alpha);
                }
            }
        }

        // Stage 2 (700..1400m): Moonlit Southern Ocean & Rama Setu Floating Stone Bridge
        if (stage2Alpha > 0.02f) {
            pushQuad(0.0f, horizonY - 8.0f, static_cast<float>(virtW), horizonY - 8.0f,
                     static_cast<float>(virtW), static_cast<float>(virtH), 0.0f, static_cast<float>(virtH),
                     0.06f, 0.18f, 0.34f, 0.90f * stage2Alpha);
            // Moonlit shimmer band
            pushQuad(0.0f, horizonY - 8.0f, static_cast<float>(virtW), horizonY - 8.0f,
                     static_cast<float>(virtW), horizonY + 8.0f, 0.0f, horizonY + 8.0f,
                     0.35f, 0.62f, 0.84f, 0.38f * stage2Alpha);

            const float scroll = cam.x() * cam.zoom() * 0.30f;
            const int spacing = 110;
            const int startIdx = static_cast<int>(std::floor(scroll / spacing)) - 1;
            for (int k = 0; k < 12; ++k) {
                int idx = startIdx + k;
                float sx = idx * spacing - scroll;
                float bridgeY = horizonY + 2.0f;
                // Setu stone arch & pillars
                pushQuad(sx - 12.0f, bridgeY, sx + 12.0f, bridgeY, sx + 16.0f, virtH, sx - 16.0f, virtH,
                         0.16f, 0.24f, 0.34f, 0.92f * stage2Alpha);
                pushQuad(sx, bridgeY - 6.0f, sx + spacing, bridgeY - 6.0f,
                         sx + spacing, bridgeY + 4.0f, sx, bridgeY + 4.0f,
                         0.22f, 0.32f, 0.42f, 0.90f * stage2Alpha);
            }
        }

        // Stage 3 (1400..2000m): Golden Citadel of Lanka Palaces & Gopuram Spires
        if (stage3Alpha > 0.02f) {
            const float scroll = cam.x() * cam.zoom() * 0.24f;
            const int spacing = 155;
            const int startIdx = static_cast<int>(std::floor(scroll / spacing)) - 1;
            for (int k = 0; k < 10; ++k) {
                int idx = startIdx + k;
                float sx = idx * spacing - scroll;
                float baseY = horizonY + 6.0f;
                float spireH = 84.0f + (std::abs(idx) % 3) * 26.0f;
                // Golden palace base
                pushQuad(sx - 38.0f, baseY - 38.0f, sx + 38.0f, baseY - 38.0f,
                         sx + 44.0f, virtH, sx - 44.0f, virtH,
                         0.72f, 0.46f, 0.08f, 0.92f * stage3Alpha);
                // Tiered Golden Gopuram / Shikhara spire
                pushTri(sx - 26.0f, baseY - 38.0f, sx, baseY - 38.0f - spireH, sx + 26.0f, baseY - 38.0f,
                        0.96f, 0.72f, 0.16f, 0.95f * stage3Alpha);
                // Glowing Kalash finial + saffron flag
                pushCircle(sx, baseY - 40.0f - spireH, 4.5f, 8, 1.0f, 0.92f, 0.42f, stage3Alpha);
                pushTri(sx, baseY - 40.0f - spireH, sx + 18.0f, baseY - 34.0f - spireH, sx, baseY - 28.0f - spireH,
                        1.0f, 0.38f, 0.04f, 0.95f * stage3Alpha);
            }
        }
    }

    flushColorBatch(virtW, virtH, false);
}

// ============================================================================
// 3. Hardware-Textured Procedural Terrain Mesh
// ============================================================================

void GpuSceneRenderer::renderTerrain(const Physics::Terrain& terrain, const LightingState& lighting,
                                     const Camera& cam, float /*gameTime*/, int virtW, int virtH) {
    Physics::Vec2 leftW = cam.screenToWorld({-12.0f, 0.0f});
    Physics::Vec2 rightW = cam.screenToWorld({static_cast<float>(virtW) + 12.0f, 0.0f});
    Physics::Vec2 bottomW = cam.screenToWorld({0.0f, static_cast<float>(virtH) + 32.0f});

    const float minX = leftW.x;
    const float maxX = rightW.x;
    const float bottomY = bottomW.y - 6.0f;
    const int segments = 320;
    const float step = (maxX - minX) / static_cast<float>(segments);

    const size_t sampleCount = static_cast<size_t>(segments + 1);
    m_terrainVerts.resize(sampleCount * 2);

    // Tight cache-local loop (221 cached samples take <10us without per-frame futex wakeup jitter)
    for (size_t i = 0; i < sampleCount; ++i) {
        float wx = minX + static_cast<float>(i) * step;
        float wy = terrain.getHeight(wx);
        Physics::TerrainDeformation deform = terrain.getDeformation(wx);
        float surfType = static_cast<float>(static_cast<int>(terrain.getSurfaceTypeAt(wx)));
        float tear = std::clamp(deform.grassTear + deform.compression * 8.0f, 0.0f, 1.0f);

        m_terrainVerts[i * 2]     = {wx, wy, 0.0f, surfType, tear};
        m_terrainVerts[i * 2 + 1] = {wx, bottomY, std::max(0.5f, wy - bottomY), surfType, tear};
    }

    const Physics::BiomeSpec& biome = terrain.getBiomeSpec();
    float cr, cg, cb, ca;
    float tr, tg, tb, ta;
    float br, bg, bb, ba;
    float sr, sg, sb, sa;
    float kr, kg, kb, ka;
    float ar, ag, ab, aa;

    unpackARGB(biome.crestColor, cr, cg, cb, ca);
    unpackARGB(biome.topColor, tr, tg, tb, ta);
    unpackARGB(biome.bodyColor, br, bg, bb, ba);
    unpackARGB(biome.soilColor, sr, sg, sb, sa);
    unpackARGB(biome.bedrockColor, kr, kg, kb, ka);
    unpackARGB(lighting.ambientColor, ar, ag, ab, aa);

    m_terrainProg->bind();
    m_terrainProg->setUniformValue("uCamPos", cam.x(), cam.y());
    m_terrainProg->setUniformValue("uZoom", cam.zoom());
    m_terrainProg->setUniformValue("uVirtSize", static_cast<float>(virtW), static_cast<float>(virtH));
    m_terrainProg->setUniformValue("uCenterYFrac", cam.centerYFrac());
    m_terrainProg->setUniformValue("uCrestColor", cr, cg, cb);
    m_terrainProg->setUniformValue("uTopColor", tr, tg, tb);
    m_terrainProg->setUniformValue("uBodyColor", br, bg, bb);
    m_terrainProg->setUniformValue("uSoilColor", sr, sg, sb);
    m_terrainProg->setUniformValue("uBedrockColor", kr, kg, kb);
    m_terrainProg->setUniformValue("uAmbientColor", ar, ag, ab);
    m_terrainProg->setUniformValue("uAmbientBrightness", lighting.ambientBrightness);

    glBindVertexArray(m_terrainVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_terrainVbo);
    const GLsizeiptr terrainBytes = static_cast<GLsizeiptr>(m_terrainVerts.size() * sizeof(TerrainVertex));
    glBufferData(GL_ARRAY_BUFFER, terrainBytes, nullptr, GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, terrainBytes, m_terrainVerts.data());
    glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(m_terrainVerts.size()));
    glBindVertexArray(0);
    m_terrainProg->release();
}

// ============================================================================
// 4. Milestones, Checkpoints & Finish Arches
// ============================================================================

void GpuSceneRenderer::renderHazardsGpu(const Physics::Terrain& terrain, const Camera& cam,
                                        float gameTime, int virtW, int virtH) {
    const auto& hazards = terrain.hazards();
    if (hazards.empty()) return;

    const float zoom = cam.zoom();
    beginColorBatch();
    for (const auto& h : hazards) {
        float gy = terrain.getHeight(h.x);
        Physics::Vec2 base = cam.worldToScreen({h.x, gy});
        if (base.x < -80.0f || base.x > virtW + 80.0f) continue;

        bool warning = false;
        bool active = false;
        float intensity = 0.0f;
        h.evalState(gameTime, warning, active, intensity);

        if (h.type == Physics::HazardType::VOLCANO_ERUPTION) {
            // Protruding conical volcanic crater anchored firmly into the terrain
            float coneW = std::max(34.0f, h.width * zoom * 0.78f);
            float rimW = coneW * 0.42f;
            float coneH = std::max(18.0f, zoom * 0.48f);
            float embed = 12.0f;
            float rimY = base.y - coneH;
            float botY = base.y + embed;

            // Basalt trapezoid volcano mound + shaded sunlit/shadow flanks
            pushQuad(base.x - rimW * 0.55f, rimY, base.x + rimW * 0.55f, rimY,
                     base.x + coneW * 0.55f, botY, base.x - coneW * 0.55f, botY,
                     0.14f, 0.11f, 0.11f, 1.0f);
            pushTri(base.x - rimW * 0.55f, rimY, base.x + 2.0f, botY,
                    base.x - coneW * 0.55f, botY, 0.21f, 0.15f, 0.14f, 1.0f);
            // Glowing magma fissures down the volcano cone
            pushLine(base.x - rimW * 0.2f, rimY + 2.0f, base.x - coneW * 0.24f, base.y + 3.0f,
                     2.0f, 1.0f, active ? 0.55f : 0.25f, 0.04f, 0.90f);
            pushLine(base.x + rimW * 0.18f, rimY + 3.0f, base.x + coneW * 0.22f, base.y + 2.0f,
                     1.8f, 1.0f, active ? 0.45f : 0.20f, 0.02f, 0.85f);

            // Glowing molten crater bowl at summit
            pushQuad(base.x - rimW * 0.46f, rimY - 3.0f, base.x + rimW * 0.46f, rimY - 3.0f,
                     base.x + rimW * 0.36f, rimY + 3.0f, base.x - rimW * 0.36f, rimY + 3.0f,
                     1.0f, (warning || active) ? 0.58f : 0.22f, 0.04f, 1.0f);

            if (warning) {
                float pulse = 0.5f + 0.5f * intensity;
                pushCircle(base.x, rimY - 6.0f, coneW * 0.35f * pulse, 14,
                           1.0f, 0.50f, 0.05f, 0.42f * pulse);
                for (int s = 0; s < 5; ++s) {
                    float sp = std::fmod(gameTime * (1.8f + s * 0.35f) + s * 0.21f, 1.0f);
                    float sxOff = std::sin(s * 2.4f + gameTime * 5.0f) * (rimW * 0.25f);
                    float syOff = sp * 46.0f * (0.4f + 0.6f * intensity);
                    pushCircle(base.x + sxOff, rimY - syOff, 3.0f * (1.0f - sp * 0.5f), 8,
                               1.0f, 0.72f, 0.18f, 0.9f * (1.0f - sp));
                }
            } else if (active) {
                float colH = std::max(40.0f, h.height * intensity * zoom);
                float baseW = rimW * 0.82f;
                float topW = baseW * 1.38f;
                // Outer fiery crimson vertical lava blast cone (straight vertical from crater rim)
                pushQuad(base.x - topW * 0.5f, rimY - colH, base.x + topW * 0.5f, rimY - colH,
                         base.x + baseW * 0.5f, rimY, base.x - baseW * 0.5f, rimY,
                         1.0f, 0.24f, 0.02f, 0.88f);
                // Blazing amber inner stream
                pushQuad(base.x - topW * 0.26f, rimY - colH * 0.98f, base.x + topW * 0.26f, rimY - colH * 0.98f,
                         base.x + baseW * 0.30f, rimY, base.x - baseW * 0.30f, rimY,
                         1.0f, 0.68f, 0.10f, 0.95f);
                // White-hot plasma core straight up the center
                pushQuad(base.x - baseW * 0.12f, rimY - colH * 0.92f, base.x + baseW * 0.12f, rimY - colH * 0.92f,
                         base.x + baseW * 0.14f, rimY, base.x - baseW * 0.14f, rimY,
                         1.0f, 0.96f, 0.62f, 0.98f);
                // Dark volcanic smoke billows + molten crown at top of vertical plume
                pushCircle(base.x - topW * 0.25f, rimY - colH - 6.0f, baseW * 0.65f, 14, 0.18f, 0.14f, 0.14f, 0.55f);
                pushCircle(base.x + topW * 0.25f, rimY - colH - 4.0f, baseW * 0.60f, 14, 0.18f, 0.14f, 0.14f, 0.55f);
                pushCircle(base.x, rimY - colH, baseW * 0.62f, 14, 1.0f, 0.45f, 0.06f, 0.88f);
                // Vertical rising lava bombs shooting cleanly straight up
                for (int b = 0; b < 7; ++b) {
                    float bp = std::fmod(gameTime * (1.9f + b * 0.22f) + b * 0.14f, 1.0f);
                    float by = rimY - bp * colH * 1.18f;
                    float bx = base.x + std::sin(b * 1.9f) * (rimW * 0.32f);
                    float br = 4.6f * (1.0f - bp * 0.45f);
                    pushCircle(bx, by, br, 8, 1.0f, 0.84f, 0.22f, 0.95f * (1.0f - bp * 0.3f));
                }
            }
        } else if (h.type == Physics::HazardType::NEON_SPIKES) {
            float totalW = std::max(20.0f, h.width * zoom * 0.72f);
            float spikeH = std::max(14.0f, h.height * zoom * 0.85f);
            int count = 4;
            float sw = totalW / count;
            for (int i = 0; i < count; ++i) {
                float x0 = base.x - totalW * 0.5f + i * sw;
                float x1 = x0 + sw;
                float xm = (x0 + x1) * 0.5f;
                pushTri(x0, base.y + 2.0f, x1, base.y + 2.0f, xm, base.y - spikeH, 1.0f, 0.02f, 0.35f, 0.95f);
                pushLine(x0, base.y + 2.0f, xm, base.y - spikeH, 1.8f, 0.0f, 0.90f, 1.0f, 0.95f);
                pushLine(x1, base.y + 2.0f, xm, base.y - spikeH, 1.8f, 0.0f, 0.90f, 1.0f, 0.95f);
            }
        } else if (h.type == Physics::HazardType::NEON_THUNDER) {
            if (warning) {
                float a = 0.20f + 0.45f * intensity;
                pushQuad(base.x - 3.0f, 0.0f, base.x + 3.0f, 0.0f,
                         base.x + 3.0f, base.y, base.x - 3.0f, base.y,
                         0.0f, 0.90f, 1.0f, a);
                pushCircle(base.x, base.y - 4.0f, 15.0f, 14, 1.0f, 0.05f, 0.65f, a);
            } else if (active) {
                pushQuad(base.x - 6.0f, 0.0f, base.x + 6.0f, 0.0f,
                         base.x + 6.0f, base.y, base.x - 6.0f, base.y,
                         0.0f, 0.90f, 1.0f, 0.45f);
                float segY0 = 0.0f;
                float curX = base.x;
                int steps = 9;
                float stepY = std::max(12.0f, base.y / steps);
                for (int s = 1; s <= steps; ++s) {
                    float segY1 = (s == steps) ? base.y : (s * stepY);
                    float nextX = (s == steps) ? base.x : (base.x + (((s % 2 == 0) ? 1.0f : -1.0f) * 14.0f));
                    pushLine(curX, segY0, nextX, segY1, 3.2f, 1.0f, 1.0f, 1.0f, 1.0f);
                    curX = nextX;
                    segY0 = segY1;
                }
                pushCircle(base.x, base.y - 4.0f, 22.0f, 14, 0.0f, 0.92f, 1.0f, 0.72f);
            }
        }
    }
    flushColorBatch(virtW, virtH, false);
}

void GpuSceneRenderer::renderMilestones(const Physics::Terrain& terrain, const LightingState& lighting,
                                        const Camera& cam, int virtW, int virtH) {
    const auto& milestones = terrain.getMilestones();
    if (milestones.empty()) return;

    float ar, ag, ab, aa;
    unpackARGB(lighting.ambientColor, ar, ag, ab, aa);
    float amb = lighting.ambientBrightness;

    beginColorBatch();

    for (const auto& m : milestones) {
        Physics::Vec2 base = cam.worldToScreen(m.position);
        if (base.x < -80.0f || base.x > virtW + 80.0f) continue;

        float scale = cam.zoom() / 44.0f;
        if (m.isFinishLine || m.isCheckpoint) {
            float poleH = (m.isFinishLine ? 92.0f : 72.0f) * scale;
            float bannerW = (m.isFinishLine ? 52.0f : 38.0f) * scale;
            float bannerH = 22.0f * scale;

            // Metallic pole
            pushLine(base.x, base.y + 4.0f, base.x, base.y - poleH, 3.6f * scale,
                     0.82f * ar * amb, 0.86f * ag * amb, 0.90f * ab * amb, 1.0f);

            // Glowing beacon orb at top
            float brCol = m.isFinishLine ? 1.0f : 0.0f;
            float bgCol = m.isFinishLine ? 0.78f : 0.90f;
            float bbCol = m.isFinishLine ? 0.12f : 1.0f;
            pushCircle(base.x, base.y - poleH, 5.5f * scale, 14, brCol, bgCol, bbCol, 1.0f);

            // Checkered flag / checkpoint banner
            int cols = m.isFinishLine ? 6 : 4;
            int rows = 2;
            float cw = bannerW / static_cast<float>(cols);
            float ch = bannerH / static_cast<float>(rows);
            for (int r = 0; r < rows; ++r) {
                for (int c = 0; c < cols; ++c) {
                    bool light = ((r + c) % 2) == 0;
                    float x0 = base.x + c * cw;
                    float y0 = base.y - poleH + r * ch;
                    float fr = light ? (m.isFinishLine ? 1.0f : 0.05f) : 0.10f;
                    float fg = light ? (m.isFinishLine ? 0.96f : 0.88f) : 0.14f;
                    float fb = light ? (m.isFinishLine ? 0.90f : 0.96f) : 0.20f;
                    pushQuad(x0, y0, x0 + cw, y0, x0 + cw, y0 + ch, x0, y0 + ch,
                             fr * amb, fg * amb, fb * amb, 0.96f);
                }
            }
        } else {
            // Polished roadside distance signpost with dark frame & reflective red accent stripe
            float poleH = 38.0f * scale;
            float signW = 30.0f * scale;
            float signH = 15.0f * scale;
            pushLine(base.x + 1.0f, base.y + 3.0f, base.x + 1.0f, base.y - poleH, 3.0f * scale,
                     0.18f * amb, 0.22f * amb, 0.28f * amb, 0.85f);
            pushLine(base.x, base.y + 3.0f, base.x, base.y - poleH, 2.4f * scale,
                     0.66f * amb, 0.72f * amb, 0.78f * amb, 1.0f);
            float sx0 = base.x - signW * 0.5f;
            float sy0 = base.y - poleH - signH * 0.5f;
            pushQuad(sx0 - 1.5f, sy0 - 1.5f, sx0 + signW + 1.5f, sy0 - 1.5f,
                     sx0 + signW + 1.5f, sy0 + signH + 1.5f, sx0 - 1.5f, sy0 + signH + 1.5f,
                     0.10f * amb, 0.14f * amb, 0.20f * amb, 1.0f);
            pushQuad(sx0, sy0, sx0 + signW, sy0, sx0 + signW, sy0 + signH, sx0, sy0 + signH,
                     0.96f * amb, 0.94f * amb, 0.86f * amb, 1.0f);
            pushQuad(sx0, sy0, sx0 + signW, sy0, sx0 + signW, sy0 + 3.5f * scale, sx0, sy0 + 3.5f * scale,
                     0.90f * amb, 0.22f * amb, 0.18f * amb, 1.0f);
        }
    }

    flushColorBatch(virtW, virtH, false);
}

// ============================================================================
// 5. Spinning Coins & Fuel Canisters
// ============================================================================

void GpuSceneRenderer::renderItems(const Physics::Terrain& terrain, const std::vector<bool>* collectedMask,
                                   const Camera& cam, float gameTime, int virtW, int virtH) {
    const auto& items = terrain.getItems();
    if (items.empty()) return;

    const float scale = cam.zoom() / 44.0f;

    // Pass A: Soft additive glow halos
    beginColorBatch();
    for (size_t i = 0; i < items.size(); ++i) {
        const auto& item = items[i];
        bool isCollected = item.collected || (collectedMask && i < collectedMask->size() && (*collectedMask)[i]);
        if (isCollected) continue;

        float bob = std::sin(gameTime * 3.8f + item.position.x * 0.9f) * 0.12f;
        Physics::Vec2 scr = cam.worldToScreen({item.position.x, item.position.y + bob});
        if (scr.x < -40.0f || scr.x > virtW + 40.0f || scr.y < -40.0f || scr.y > virtH + 40.0f) continue;

        if (item.type == Physics::ItemType::FUEL_CANISTER) {
            float pulse = 1.0f + 0.14f * std::sin(gameTime * 6.0f);
            pushCircle(scr.x, scr.y, 24.0f * scale * pulse, 18,
                       1.0f, 0.25f, 0.12f, 0.0f, 1.0f, 0.30f, 0.15f, 0.35f);
        } else {
            float cr = 1.0f, cg = 0.82f, cb = 0.20f;
            if (item.type == Physics::ItemType::COIN_SILVER) { cr = 0.82f; cg = 0.90f; cb = 1.0f; }
            else if (item.type == Physics::ItemType::COIN_BRONZE) { cr = 0.95f; cg = 0.56f; cb = 0.25f; }
            pushCircle(scr.x, scr.y, 18.0f * scale, 16,
                       cr, cg, cb, 0.0f, cr, cg, cb, 0.28f);
        }
    }
    flushColorBatch(virtW, virtH, true);

    // Pass B: Crisp shaded coin & fuel canister bodies
    beginColorBatch();
    for (size_t i = 0; i < items.size(); ++i) {
        const auto& item = items[i];
        bool isCollected = item.collected || (collectedMask && i < collectedMask->size() && (*collectedMask)[i]);
        if (isCollected) continue;

        float bob = std::sin(gameTime * 3.8f + item.position.x * 0.9f) * 0.12f;
        Physics::Vec2 scr = cam.worldToScreen({item.position.x, item.position.y + bob});
        if (scr.x < -40.0f || scr.x > virtW + 40.0f || scr.y < -40.0f || scr.y > virtH + 40.0f) continue;

        if (item.type == Physics::ItemType::FUEL_CANISTER) {
            float w = 22.0f * scale;
            float h = 26.0f * scale;
            float x0 = scr.x - w * 0.5f;
            float y0 = scr.y - h * 0.5f;

            // Main Jerrycan body (deep crimson + specular highlight stripe)
            pushQuad(x0, y0 + 4.0f * scale, x0 + w, y0 + 4.0f * scale,
                     x0 + w, y0 + h, x0, y0 + h, 0.86f, 0.11f, 0.12f, 1.0f);
            pushQuad(x0 + 2.0f * scale, y0 + 6.0f * scale, x0 + 7.0f * scale, y0 + 6.0f * scale,
                     x0 + 7.0f * scale, y0 + h - 3.0f * scale, x0 + 2.0f * scale, y0 + h - 3.0f * scale,
                     1.0f, 0.36f, 0.32f, 0.85f);
            // Yellow cap & handle
            pushQuad(x0 + w * 0.55f, y0, x0 + w * 0.88f, y0,
                     x0 + w * 0.88f, y0 + 4.5f * scale, x0 + w * 0.55f, y0 + 4.5f * scale,
                     1.0f, 0.84f, 0.18f, 1.0f);
            // Embossed X cross
            pushLine(x0 + 5.0f * scale, y0 + 10.0f * scale, x0 + w - 5.0f * scale, y0 + h - 5.0f * scale,
                     2.0f * scale, 0.55f, 0.05f, 0.06f, 0.9f);
            pushLine(x0 + w - 5.0f * scale, y0 + 10.0f * scale, x0 + 5.0f * scale, y0 + h - 5.0f * scale,
                     2.0f * scale, 0.55f, 0.05f, 0.06f, 0.9f);
        } else {
            float spin = std::abs(std::cos(gameTime * 3.4f + item.position.x * 0.7f));
            float rx = std::max(3.2f * scale, 11.5f * scale * spin);
            float ry = 11.5f * scale;

            float rimR = 0.85f, rimG = 0.58f, rimB = 0.06f;
            float faceR = 1.0f, faceG = 0.84f, faceB = 0.16f;
            if (item.type == Physics::ItemType::COIN_SILVER) {
                rimR = 0.56f; rimG = 0.64f; rimB = 0.72f;
                faceR = 0.90f; faceG = 0.94f; faceB = 0.98f;
            } else if (item.type == Physics::ItemType::COIN_BRONZE) {
                rimR = 0.62f; rimG = 0.34f; rimB = 0.12f;
                faceR = 0.88f; faceG = 0.54f; faceB = 0.24f;
            }

            // Elliptical spinning coin (16 segments)
            const int segs = 16;
            for (int s = 0; s < segs; ++s) {
                float a0 = (2.0f * kPi * s) / segs;
                float a1 = (2.0f * kPi * (s + 1)) / segs;
                pushTri(scr.x, scr.y,
                        scr.x + std::cos(a0) * rx, scr.y + std::sin(a0) * ry,
                        scr.x + std::cos(a1) * rx, scr.y + std::sin(a1) * ry,
                        rimR, rimG, rimB, 1.0f);
                pushTri(scr.x, scr.y,
                        scr.x + std::cos(a0) * rx * 0.78f, scr.y + std::sin(a0) * ry * 0.78f,
                        scr.x + std::cos(a1) * rx * 0.78f, scr.y + std::sin(a1) * ry * 0.78f,
                        faceR, faceG, faceB, 1.0f);
            }
            // Specular gleam bar
            pushLine(scr.x - rx * 0.3f, scr.y - ry * 0.45f,
                     scr.x + rx * 0.2f, scr.y - ry * 0.1f,
                     2.0f * scale, 1.0f, 1.0f, 0.92f, 0.75f);
        }
    }
    flushColorBatch(virtW, virtH, false);
}

// ============================================================================
// 6. Vehicle Rendering (Contact Shadow, Struts, Mipmapped Sprites, Lights)
// ============================================================================

void GpuSceneRenderer::renderVehicleGpu(const Physics::Vehicle& vehicle, const Physics::Terrain& terrain,
                                        const LightingState& lighting, const Camera& cam,
                                        float alpha, float opacity, float gameTime, int virtW, int virtH) {
    const auto& config = vehicle.config();
    const size_t vIdx = static_cast<size_t>(vehicle.vehicleType());
    const size_t dIdx = static_cast<size_t>(vehicle.driverType());

    const QImage& chassisImg = VehicleSprites::getChassisSprite(vehicle.vehicleType());
    const QImage& wheelImg = VehicleSprites::getWheelSprite(vehicle.vehicleType());
    const QImage& driverImg = VehicleSprites::getDriverSprite(vehicle.driverType());

    const float zoom = cam.zoom();
    const float spriteScale = zoom / 80.25f;

    Physics::Vec2 cPos = vehicle.interpolatedChassisPos(alpha);
    float angle = vehicle.interpolatedChassisAngle(alpha);
    Physics::Vec2 chassisScr = cam.worldToScreen(cPos);
    float screenChassisAngle = -angle;

    auto chassisPointToWorld = [&](const Physics::Vec2& local) -> Physics::Vec2 {
        float cosW = std::cos(angle);
        float sinW = std::sin(angle);
        return {cPos.x + (local.x * cosW - local.y * sinW),
                cPos.y + (local.x * sinW + local.y * cosW)};
    };

    Physics::Vec2 rearMountScr = cam.worldToScreen(chassisPointToWorld(vehicle.rearMountOffset()));
    Physics::Vec2 frontMountScr = cam.worldToScreen(chassisPointToWorld(vehicle.frontMountOffset()));
    Physics::Vec2 rearWheelPos = vehicle.interpolatedRearWheelPos(alpha);
    Physics::Vec2 frontWheelPos = vehicle.interpolatedFrontWheelPos(alpha);
    Physics::Vec2 rearWheelScr = cam.worldToScreen(rearWheelPos);
    Physics::Vec2 frontWheelScr = cam.worldToScreen(frontWheelPos);

    // 1. Soft Ground Contact Shadows (Chassis Underbody + Individual Rear & Front Tire Grounding)
    {
        beginColorBatch();
        auto addSoftShadow = [&](float wx, float radiusM, float ryFrac, float baseAlpha) {
            float gy = terrain.getHeight(wx);
            float hAbove = std::max(0.0f, (cPos.y - gy) - vehicle.wheelRadius());
            float sAlpha = std::clamp(baseAlpha * std::exp(-hAbove * 0.65f), 0.0f, baseAlpha) * opacity;
            if (sAlpha <= 0.02f) return;
            Physics::Vec2 scr = cam.worldToScreen({wx, gy + 0.03f});
            float rx = radiusM * zoom * (1.0f + hAbove * 0.10f);
            float ry = rx * ryFrac;
            const int segs = 18;
            for (int s = 0; s < segs; ++s) {
                float a0 = (2.0f * kPi * s) / segs;
                float a1 = (2.0f * kPi * (s + 1)) / segs;
                m_colorBatch.push_back({scr.x, scr.y, 0.02f, 0.04f, 0.06f, sAlpha});
                m_colorBatch.push_back({scr.x + std::cos(a0) * rx, scr.y + std::sin(a0) * ry, 0.02f, 0.04f, 0.06f, 0.0f});
                m_colorBatch.push_back({scr.x + std::cos(a1) * rx, scr.y + std::sin(a1) * ry, 0.02f, 0.04f, 0.06f, 0.0f});
            }
        };
        addSoftShadow(cPos.x, 1.45f, 0.18f, 0.44f);
        addSoftShadow(rearWheelPos.x, vehicle.rearWheelRadius() * 1.15f, 0.28f, 0.56f);
        addSoftShadow(frontWheelPos.x, vehicle.frontWheelRadius() * 1.15f, 0.28f, 0.56f);
        flushColorBatch(virtW, virtH, false);
    }

    // 2. Mechanical Suspension Struts, Coiled Racing Springs & Disc Brakes
    beginColorBatch();
    auto drawStrut = [&](const Physics::Vec2& m, const Physics::Vec2& w) {
        float dx = w.x - m.x;
        float dy = w.y - m.y;
        float len = std::hypot(dx, dy);
        if (len < 1.0f) return;

        float ux = dx / len;
        float uy = dy / len;
        float nx = -uy;
        float ny = ux;

        // Chrome hydraulic damper shaft
        pushLine(m.x, m.y, w.x, w.y, 4.4f, 0.14f, 0.18f, 0.22f, opacity);
        pushLine(m.x, m.y, w.x, w.y, 2.2f, 0.90f, 0.93f, 0.96f, opacity);

        // Coiled racing spring
        const int numCoils = 6;
        float coilWidth = 5.0f * (zoom / 44.0f);
        for (int c = 0; c < numCoils; ++c) {
            float tA = 0.16f + (c / static_cast<float>(numCoils)) * 0.68f;
            float tB = 0.16f + ((c + 0.5f) / static_cast<float>(numCoils)) * 0.68f;
            float tC = 0.16f + ((c + 1.0f) / static_cast<float>(numCoils)) * 0.68f;

            float ax = m.x + ux * len * tA + nx * coilWidth;
            float ay = m.y + uy * len * tA + ny * coilWidth;
            float bx = m.x + ux * len * tB - nx * coilWidth;
            float by = m.y + uy * len * tB - ny * coilWidth;
            float cx = m.x + ux * len * tC + nx * coilWidth;
            float cy = m.y + uy * len * tC + ny * coilWidth;

            pushLine(ax, ay, bx, by, 2.3f, 0.96f, 0.12f, 0.24f, opacity);
            pushLine(bx, by, cx, cy, 2.1f, 1.0f, 0.36f, 0.36f, opacity);
        }

        // Steel disc rotor + red racing caliper
        pushCircle(w.x, w.y, 7.5f * (zoom / 44.0f), 14, 0.58f, 0.66f, 0.70f, opacity);
        pushCircle(w.x, w.y, 4.0f * (zoom / 44.0f), 12, 0.26f, 0.32f, 0.36f, opacity);
    };
    drawStrut(rearMountScr, rearWheelScr);
    drawStrut(frontMountScr, frontWheelScr);
    flushColorBatch(virtW, virtH, false);

    // Ambient lighting tint (subtle so vehicles always pop with high readability)
    float ar, ag, ab, aa;
    unpackARGB(lighting.ambientColor, ar, ag, ab, aa);
    float vBright = 0.72f + 0.28f * lighting.ambientBrightness;
    float tr = (0.65f + 0.35f * ar) * vBright;
    float tg = (0.65f + 0.35f * ag) * vBright;
    float tb = (0.65f + 0.35f * ab) * vBright;
    if (vehicle.charTimer() > 0.0f) {
        tr *= 0.36f;
        tg *= 0.24f;
        tb *= 0.20f;
    }

    const bool isLanka = (terrain.getBiome() == "lanka");

    // 3. Mipmapped Rotating Wheels (Chakra Wheels in Ramayana Event)
    float wheelScale = (vehicle.rearWheelRadius() * zoom) / config.wheelSpriteRadius;
    if (isLanka && m_rathaWheelTex) {
        float rathaWScale = (vehicle.rearWheelRadius() * zoom) / 44.0f;
        drawTexturedQuad(m_rathaWheelTex, rearWheelScr.x, rearWheelScr.y,
                         96.0f, 96.0f, 48.0f, 48.0f,
                         -vehicle.interpolatedRearWheelAngle(alpha), rathaWScale,
                         tr, tg, tb, opacity, virtW, virtH);
        drawTexturedQuad(m_rathaWheelTex, frontWheelScr.x, frontWheelScr.y,
                         96.0f, 96.0f, 48.0f, 48.0f,
                         -vehicle.interpolatedFrontWheelAngle(alpha), rathaWScale,
                         tr, tg, tb, opacity, virtW, virtH);
    } else if (vIdx < m_wheelTex.size() && m_wheelTex[vIdx]) {
        drawTexturedQuad(m_wheelTex[vIdx], rearWheelScr.x, rearWheelScr.y,
                         static_cast<float>(wheelImg.width()), static_cast<float>(wheelImg.height()),
                         wheelImg.width() * 0.5f, wheelImg.height() * 0.5f,
                         -vehicle.interpolatedRearWheelAngle(alpha), wheelScale,
                         tr, tg, tb, opacity, virtW, virtH);
        drawTexturedQuad(m_wheelTex[vIdx], frontWheelScr.x, frontWheelScr.y,
                         static_cast<float>(wheelImg.width()), static_cast<float>(wheelImg.height()),
                         wheelImg.width() * 0.5f, wheelImg.height() * 0.5f,
                         -vehicle.interpolatedFrontWheelAngle(alpha), wheelScale,
                         tr, tg, tb, opacity, virtW, virtH);
    }

    // 4. Inertia-Driven Driver Head
    if (!config.hasIntegratedDriver && dIdx < m_driverTex.size() && m_driverTex[dIdx]) {
        Physics::Vec2 driverHeadScr = cam.worldToScreen(vehicle.interpolatedDriverHeadPos(alpha));
        float driverHeadScreenAngle = screenChassisAngle + vehicle.interpolatedDriverHeadAngle(alpha);
        float driverScale = spriteScale * 0.52f;
        drawTexturedQuad(m_driverTex[dIdx], driverHeadScr.x, driverHeadScr.y,
                         static_cast<float>(driverImg.width()), static_cast<float>(driverImg.height()),
                         driverImg.width() * 0.5f, driverImg.height() * 0.88f,
                         driverHeadScreenAngle, driverScale,
                         tr, tg, tb, opacity, virtW, virtH);
    }

    // 5. Mipmapped Chassis Body (Mythological Divya Ratha Chariot in Ramayana Event)
    if (isLanka && m_rathaTex) {
        drawTexturedQuad(m_rathaTex, chassisScr.x, chassisScr.y,
                         320.0f, 150.0f, 152.0f, 102.0f,
                         screenChassisAngle, spriteScale * 0.92f,
                         tr, tg, tb, opacity, virtW, virtH);
    } else if (vIdx < m_chassisTex.size() && m_chassisTex[vIdx]) {
        drawTexturedQuad(m_chassisTex[vIdx], chassisScr.x, chassisScr.y,
                         static_cast<float>(chassisImg.width()), static_cast<float>(chassisImg.height()),
                         config.spriteAnchor.x, config.spriteAnchor.y,
                         screenChassisAngle, spriteScale,
                         tr, tg, tb, opacity, virtW, virtH);
    }

    // 6. Dynamic Lighting FX: Headlight Cone (Dusk/Night), Brake Light Glow, and Nitro Exhaust Jet
    beginColorBatch();
    bool hasFx = false;

    if (lighting.nightFactor > 0.15f) {
        hasFx = true;
        Physics::Vec2 headPos = cam.worldToScreen(chassisPointToWorld({1.15f, 0.10f}));
        Physics::Vec2 beamWideTop = cam.worldToScreen(chassisPointToWorld({6.8f, 1.65f}));
        Physics::Vec2 beamWideBot = cam.worldToScreen(chassisPointToWorld({6.8f, -1.15f}));
        Physics::Vec2 beamCoreTop = cam.worldToScreen(chassisPointToWorld({5.4f, 0.72f}));
        Physics::Vec2 beamCoreBot = cam.worldToScreen(chassisPointToWorld({5.4f, -0.42f}));
        float beamAlpha = std::clamp(lighting.nightFactor * 0.36f, 0.0f, 0.36f) * opacity;

        // Wide soft spill cone + focused high-beam core
        m_colorBatch.push_back({headPos.x, headPos.y, 1.0f, 0.96f, 0.78f, beamAlpha * 0.55f});
        m_colorBatch.push_back({beamWideTop.x, beamWideTop.y, 1.0f, 0.94f, 0.72f, 0.0f});
        m_colorBatch.push_back({beamWideBot.x, beamWideBot.y, 1.0f, 0.94f, 0.72f, 0.0f});

        m_colorBatch.push_back({headPos.x, headPos.y, 1.0f, 0.99f, 0.88f, beamAlpha});
        m_colorBatch.push_back({beamCoreTop.x, beamCoreTop.y, 1.0f, 0.97f, 0.80f, 0.0f});
        m_colorBatch.push_back({beamCoreBot.x, beamCoreBot.y, 1.0f, 0.97f, 0.80f, 0.0f});

        pushCircle(headPos.x, headPos.y, 12.0f * (zoom / 44.0f), 14,
                   1.0f, 0.96f, 0.80f, 0.0f, 1.0f, 0.99f, 0.92f, beamAlpha * 1.5f);
    }

    if (vehicle.brakeInput() > 0.1f || vehicle.reverseInput() > 0.1f) {
        hasFx = true;
        Physics::Vec2 tailPos = cam.worldToScreen(chassisPointToWorld({-1.15f, 0.12f}));
        pushCircle(tailPos.x, tailPos.y, 16.0f * (zoom / 44.0f), 14,
                   1.0f, 0.10f, 0.08f, 0.0f, 1.0f, 0.25f, 0.16f, 0.70f * opacity);

        // Glowing hot brake rotors when braking at speed
        float speedKmh = vehicle.getSpeedKmh();
        if (vehicle.brakeInput() > 0.1f && speedKmh > 12.0f) {
            float rotorHeat = std::clamp((speedKmh - 12.0f) / 60.0f, 0.15f, 0.72f) * opacity;
            float rotorR = std::max(5.0f, vehicle.wheelRadius() * zoom * 0.55f);
            pushCircle(rearWheelScr.x, rearWheelScr.y, rotorR, 12,
                       1.0f, 0.25f, 0.04f, 0.0f, 1.0f, 0.48f, 0.12f, rotorHeat);
            pushCircle(frontWheelScr.x, frontWheelScr.y, rotorR, 12,
                       1.0f, 0.25f, 0.04f, 0.0f, 1.0f, 0.48f, 0.12f, rotorHeat);
        }
    }

    if (vehicle.isBoosting()) {
        hasFx = true;
        float flicker = 0.82f + 0.35f * std::sin(gameTime * 68.0f);
        Physics::Vec2 exhaustBase = cam.worldToScreen(chassisPointToWorld({-1.25f, -0.05f}));
        Physics::Vec2 flameTip = cam.worldToScreen(chassisPointToWorld({-1.25f - 1.55f * flicker, -0.05f}));
        Physics::Vec2 flameUp = cam.worldToScreen(chassisPointToWorld({-1.45f, 0.23f}));
        Physics::Vec2 flameDn = cam.worldToScreen(chassisPointToWorld({-1.45f, -0.33f}));
        Physics::Vec2 coreTip = cam.worldToScreen(chassisPointToWorld({-1.25f - 0.85f * flicker, -0.05f}));
        Physics::Vec2 coreUp = cam.worldToScreen(chassisPointToWorld({-1.38f, 0.10f}));
        Physics::Vec2 coreDn = cam.worldToScreen(chassisPointToWorld({-1.38f, -0.20f}));

        // Outer cyan-blue plasma cone
        m_colorBatch.push_back({exhaustBase.x, exhaustBase.y, 0.15f, 0.85f, 1.0f, 0.90f * opacity});
        m_colorBatch.push_back({flameUp.x, flameUp.y, 0.0f, 0.55f, 1.0f, 0.45f * opacity});
        m_colorBatch.push_back({flameTip.x, flameTip.y, 0.0f, 0.35f, 1.0f, 0.0f});

        m_colorBatch.push_back({exhaustBase.x, exhaustBase.y, 0.15f, 0.85f, 1.0f, 0.90f * opacity});
        m_colorBatch.push_back({flameTip.x, flameTip.y, 0.0f, 0.35f, 1.0f, 0.0f});
        m_colorBatch.push_back({flameDn.x, flameDn.y, 0.0f, 0.55f, 1.0f, 0.45f * opacity});

        // Inner white-hot plasma jet core
        m_colorBatch.push_back({exhaustBase.x, exhaustBase.y, 0.95f, 0.99f, 1.0f, 0.95f * opacity});
        m_colorBatch.push_back({coreUp.x, coreUp.y, 0.55f, 0.92f, 1.0f, 0.55f * opacity});
        m_colorBatch.push_back({coreTip.x, coreTip.y, 0.35f, 0.85f, 1.0f, 0.0f});

        m_colorBatch.push_back({exhaustBase.x, exhaustBase.y, 0.95f, 0.99f, 1.0f, 0.95f * opacity});
        m_colorBatch.push_back({coreTip.x, coreTip.y, 0.35f, 0.85f, 1.0f, 0.0f});
        m_colorBatch.push_back({coreDn.x, coreDn.y, 0.55f, 0.92f, 1.0f, 0.55f * opacity});

        // White-hot core glow
        pushCircle(exhaustBase.x, exhaustBase.y, 16.0f * (zoom / 44.0f) * flicker, 14,
                   0.1f, 0.85f, 1.0f, 0.0f, 0.92f, 0.98f, 1.0f, 0.85f * opacity);
    }

    if (hasFx) {
        flushColorBatch(virtW, virtH, true);
    }
}

void GpuSceneRenderer::renderRemoteVehicleGpu(const Network::RemotePlayerState& state,
                                              const LightingState& /*lighting*/, const Camera& cam,
                                              float opacity, int virtW, int virtH) {
    Physics::VehicleType vType = static_cast<Physics::VehicleType>(
        std::clamp(state.vehicleType, 0, static_cast<int>(Physics::VehicleType::COUNT) - 1));
    Physics::DriverType dType = static_cast<Physics::DriverType>(
        std::clamp(state.driverType, 0, static_cast<int>(Physics::DriverType::COUNT) - 1));

    const auto& config = Physics::VehicleRegistry::getConfig(vType);
    const QImage& chassisImg = VehicleSprites::getChassisSprite(vType);
    const QImage& wheelImg = VehicleSprites::getWheelSprite(vType);
    const QImage& driverImg = VehicleSprites::getDriverSprite(dType);

    const float zoom = cam.zoom();
    const float spriteScale = zoom / 80.25f;

    Physics::Vec2 cPos(state.posX, state.posY);
    float angle = state.chassisAngle;
    Physics::Vec2 chassisScr = cam.worldToScreen(cPos);
    float screenChassisAngle = -angle;

    auto chassisPointToWorld = [&](const Physics::Vec2& local) -> Physics::Vec2 {
        float cosW = std::cos(angle);
        float sinW = std::sin(angle);
        return {cPos.x + (local.x * cosW - local.y * sinW),
                cPos.y + (local.x * sinW + local.y * cosW)};
    };

    Physics::Vec2 rearWheelScr = cam.worldToScreen(
        chassisPointToWorld({config.rearMountOffset.x, config.rearMountOffset.y - state.rearSuspLen}));
    Physics::Vec2 frontWheelScr = cam.worldToScreen(
        chassisPointToWorld({config.frontMountOffset.x, config.frontMountOffset.y - state.frontSuspLen}));

    float cr, cg, cb, ca;
    unpackARGB(state.color, cr, cg, cb, ca);

    // Subtle colored aura glow
    beginColorBatch();
    pushCircle(chassisScr.x, chassisScr.y + 8.0f, 34.0f * (zoom / 44.0f), 18,
               cr, cg, cb, 0.0f, cr, cg, cb, 0.35f * opacity);
    flushColorBatch(virtW, virtH, true);

    const size_t vIdx = static_cast<size_t>(vType);
    const size_t dIdx = static_cast<size_t>(dType);
    float wheelScale = (config.wheelRadius * zoom) / config.wheelSpriteRadius;

    float tintR = (state.id < 0) ? 0.55f : 1.0f;
    float tintG = (state.id < 0) ? 0.95f : 1.0f;
    float tintB = 1.0f;

    if (vIdx < m_wheelTex.size() && m_wheelTex[vIdx]) {
        drawTexturedQuad(m_wheelTex[vIdx], rearWheelScr.x, rearWheelScr.y,
                         static_cast<float>(wheelImg.width()), static_cast<float>(wheelImg.height()),
                         wheelImg.width() * 0.5f, wheelImg.height() * 0.5f,
                         -state.rearWheelAngle, wheelScale,
                         tintR, tintG, tintB, opacity, virtW, virtH);
        drawTexturedQuad(m_wheelTex[vIdx], frontWheelScr.x, frontWheelScr.y,
                         static_cast<float>(wheelImg.width()), static_cast<float>(wheelImg.height()),
                         wheelImg.width() * 0.5f, wheelImg.height() * 0.5f,
                         -state.frontWheelAngle, wheelScale,
                         tintR, tintG, tintB, opacity, virtW, virtH);
    }

    if (!config.hasIntegratedDriver && dIdx < m_driverTex.size() && m_driverTex[dIdx]) {
        Physics::Vec2 headLocal = config.driverSeatOffset + Physics::Vec2(0.0f, 0.18f);
        Physics::Vec2 driverHeadScr = cam.worldToScreen(chassisPointToWorld(headLocal));
        float driverScale = spriteScale * 0.52f;
        drawTexturedQuad(m_driverTex[dIdx], driverHeadScr.x, driverHeadScr.y,
                         static_cast<float>(driverImg.width()), static_cast<float>(driverImg.height()),
                         driverImg.width() * 0.5f, driverImg.height() * 0.88f,
                         screenChassisAngle + state.driverHeadAngle, driverScale,
                         tintR, tintG, tintB, opacity, virtW, virtH);
    }

    if (vIdx < m_chassisTex.size() && m_chassisTex[vIdx]) {
        drawTexturedQuad(m_chassisTex[vIdx], chassisScr.x, chassisScr.y,
                         static_cast<float>(chassisImg.width()), static_cast<float>(chassisImg.height()),
                         config.spriteAnchor.x, config.spriteAnchor.y,
                         screenChassisAngle, spriteScale,
                         tintR, tintG, tintB, opacity, virtW, virtH);
    }
}

// ============================================================================
// 7. GPU Particle Batch Renderer (Alpha & Additive Blending)
// ============================================================================

void GpuSceneRenderer::renderParticlesGpu(const ParticleSystem& particles, const Camera& cam,
                                          int virtW, int virtH) {
    const auto& list = particles.particles();
    if (list.empty()) return;

    m_alphaParticles.clear();
    m_additiveParticles.clear();
    const float zoomScale = cam.zoom() / 44.0f;

    auto appendQuad = [](std::vector<ParticleVertex>& dst, float cx, float cy, float halfSize,
                         float angle, float r, float g, float b, float a, float softness) {
        float c = std::cos(angle);
        float s = std::sin(angle);
        auto rot = [&](float lx, float ly, float& ox, float& oy) {
            ox = cx + lx * c - ly * s;
            oy = cy + lx * s + ly * c;
        };
        float x0, y0, x1, y1, x2, y2, x3, y3;
        rot(-halfSize, -halfSize, x0, y0);
        rot( halfSize, -halfSize, x1, y1);
        rot( halfSize,  halfSize, x2, y2);
        rot(-halfSize,  halfSize, x3, y3);

        dst.push_back({x0, y0, 0.0f, 0.0f, r, g, b, a, softness});
        dst.push_back({x1, y1, 1.0f, 0.0f, r, g, b, a, softness});
        dst.push_back({x2, y2, 1.0f, 1.0f, r, g, b, a, softness});
        dst.push_back({x0, y0, 0.0f, 0.0f, r, g, b, a, softness});
        dst.push_back({x2, y2, 1.0f, 1.0f, r, g, b, a, softness});
        dst.push_back({x3, y3, 0.0f, 1.0f, r, g, b, a, softness});
    };

    for (const auto& p : list) {
        if (p.life <= 0.0f || p.maxLife <= 0.0f) continue;
        Physics::Vec2 scr = cam.worldToScreen(p.pos);
        if (scr.x < -32.0f || scr.x > virtW + 32.0f || scr.y < -32.0f || scr.y > virtH + 32.0f) continue;

        float lifeFrac = std::clamp(p.life / p.maxLife, 0.0f, 1.0f);
        float r, g, b, a;
        unpackARGB(p.color, r, g, b, a);
        a *= lifeFrac;

        bool additive = (p.type == ParticleType::NITRO_FLAME || p.type == ParticleType::SPARKLE || p.type == ParticleType::LAVA_PLUME);
        float softness = (p.type == ParticleType::SMOKE || p.type == ParticleType::DUST_PUFF || additive)
                             ? 0.85f : 0.25f;
        float halfSize = std::max(2.0f, p.size * zoomScale * (additive ? 1.55f : 1.15f));

        appendQuad(additive ? m_additiveParticles : m_alphaParticles,
                   scr.x, scr.y, halfSize, p.angle, r, g, b, a, softness);
    }

    auto flush = [&](const std::vector<ParticleVertex>& verts, bool additive) {
        if (verts.empty()) return;
        glBlendFunc(GL_SRC_ALPHA, additive ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);
        m_particleProg->bind();
        m_particleProg->setUniformValue("uVirtSize", static_cast<float>(virtW), static_cast<float>(virtH));

        glBindVertexArray(m_particleVao);
        glBindBuffer(GL_ARRAY_BUFFER, m_particleVbo);
        const GLsizeiptr partBytes = static_cast<GLsizeiptr>(verts.size() * sizeof(ParticleVertex));
        glBufferData(GL_ARRAY_BUFFER, partBytes, nullptr, GL_STREAM_DRAW);
        glBufferSubData(GL_ARRAY_BUFFER, 0, partBytes, verts.data());
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts.size()));
        glBindVertexArray(0);
        m_particleProg->release();
    };

    flush(m_alphaParticles, false);
    flush(m_additiveParticles, true);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

// ============================================================================
// 8. Ramayana Special Event Entities (Ravan's Pushpaka Vimana & Jatayu)
// ============================================================================

void GpuSceneRenderer::renderRamayanaEntities(const Physics::Terrain& terrain, const WorldRenderParams& params,
                                              const Camera& cam, int virtW, int virtH) {
    const float zoom = std::max(20.0f, cam.zoom());
    const float t = params.gameTime;

    // 1. Pass A (Additive Glow & Fiery Exhaust behind Ravan's Pushpaka Vimana)
    if (params.hasPursuer) {
        beginColorBatch();
        float rx = params.pursuerX;
        float ry = std::max(params.pursuerY, cam.y() + 1.0f);
        Physics::Vec2 rScr = cam.worldToScreen({rx, ry});
        float s = std::clamp(zoom / 40.0f, 0.70f, 1.25f);
        float bob = std::sin(t * 4.2f) * 4.0f * s;
        float cx = rScr.x;
        float cy = rScr.y + bob;

        // Crimson demonic aura behind chariot
        pushCircle(cx - 10.0f * s, cy, 48.0f * s, 18, 0.95f, 0.14f, 0.06f, 0.30f);

        // Fiery exhaust trail
        for (int k = 0; k < 5; ++k) {
            float fl = 18.0f + k * 9.0f + std::sin(t * 22.0f + k) * 5.0f;
            pushTri(cx - 42.0f * s, cy + (k - 2.0f) * 4.2f * s,
                    cx - (42.0f + fl) * s, cy + (k - 2.0f) * 1.8f * s,
                    cx - 38.0f * s, cy + (k - 1.0f) * 4.2f * s,
                    1.0f, 0.48f - k * 0.08f, 0.05f, 0.88f - k * 0.14f);
        }
        flushColorBatch(virtW, virtH, true);
    }

    // 2. Pass B: Textured High-Detail Epic Sprites (Jatayu & 10-Headed Ravan)
    if (cam.x() < 1450.0f && m_jatayuTex) {
        float jx = cam.x() + (virtW * 0.24f) / zoom + std::sin(t * 0.9f) * 1.6f;
        float jy = std::max(terrain.getHeight(jx) + 3.6f, cam.y() + 2.5f) + std::sin(t * 2.4f) * 0.45f;
        Physics::Vec2 jScr = cam.worldToScreen({jx, jy});
        float js = std::clamp(zoom / 46.0f, 0.65f, 1.15f);
        float tilt = std::sin(t * 5.5f) * 0.10f;
        drawTexturedQuad(m_jatayuTex, jScr.x, jScr.y, 160.0f, 110.0f, 80.0f, 55.0f,
                         tilt, js, 1.0f, 1.0f, 1.0f, 1.0f, virtW, virtH);
    }

    if (params.hasPursuer && m_ravanTex) {
        float rx = params.pursuerX;
        float ry = std::max(params.pursuerY, cam.y() + 1.0f);
        Physics::Vec2 rScr = cam.worldToScreen({rx, ry});
        float s = std::clamp(zoom / 48.0f, 0.65f, 1.15f);
        float bob = std::sin(t * 4.2f) * 4.0f * s;
        drawTexturedQuad(m_ravanTex, rScr.x, rScr.y + bob, 260.0f, 200.0f, 130.0f, 120.0f,
                         0.0f, s, 1.0f, 1.0f, 1.0f, 1.0f, virtW, virtH);
    }
}

// ============================================================================
// 9. Transparent HUD / Menu Overlay Compositor
// ============================================================================

void GpuSceneRenderer::compositeOverlayImage(const QImage& image, bool alphaBlend, float boostIntensity, uint64_t generation) {
    if (!m_initialized || image.isNull()) return;

    const int w = image.width();
    const int h = image.height();

    bool needUpload = (generation == 0 || generation != m_lastOverlayGen || w != m_overlayTexW || h != m_overlayTexH);

    if (!m_overlayTex) {
        glGenTextures(1, &m_overlayTex);
        glBindTexture(GL_TEXTURE_2D, m_overlayTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        needUpload = true;
    } else {
        glBindTexture(GL_TEXTURE_2D, m_overlayTex);
    }

    const bool isES = QOpenGLContext::currentContext() && QOpenGLContext::currentContext()->isOpenGLES();
    if (needUpload) {
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        if (isES) {
            QImage rgba = image.convertToFormat(QImage::Format_RGBA8888);
            if (w != m_overlayTexW || h != m_overlayTexH) {
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0,
                             GL_RGBA, GL_UNSIGNED_BYTE, rgba.constBits());
                m_overlayTexW = w;
                m_overlayTexH = h;
            } else {
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h,
                                GL_RGBA, GL_UNSIGNED_BYTE, rgba.constBits());
            }
        } else {
            if (w != m_overlayTexW || h != m_overlayTexH) {
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0,
                             GL_BGRA, GL_UNSIGNED_BYTE, image.constBits());
                m_overlayTexW = w;
                m_overlayTexH = h;
            } else {
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h,
                                GL_BGRA, GL_UNSIGNED_BYTE, image.constBits());
            }
        }
        m_lastOverlayGen = generation;
    }

    if (alphaBlend) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    } else {
        glDisable(GL_BLEND);
    }

    m_compositeProg->bind();
    m_compositeProg->setUniformValue("uOverlayTex", 0);
    m_compositeProg->setUniformValue("uBoostIntensity", boostIntensity);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_overlayTex);
    glBindVertexArray(m_quadVao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    m_compositeProg->release();

    glEnable(GL_BLEND);
}

// ============================================================================
// Immediate-Mode Batched Helpers
// ============================================================================

void GpuSceneRenderer::beginColorBatch() {
    m_colorBatch.clear();
}

void GpuSceneRenderer::pushTri(float x0, float y0, float x1, float y1, float x2, float y2,
                               float r, float g, float b, float a) {
    m_colorBatch.push_back({x0, y0, r, g, b, a});
    m_colorBatch.push_back({x1, y1, r, g, b, a});
    m_colorBatch.push_back({x2, y2, r, g, b, a});
}

void GpuSceneRenderer::pushQuad(float x0, float y0, float x1, float y1,
                                float x2, float y2, float x3, float y3,
                                float r, float g, float b, float a) {
    pushTri(x0, y0, x1, y1, x2, y2, r, g, b, a);
    pushTri(x0, y0, x2, y2, x3, y3, r, g, b, a);
}

void GpuSceneRenderer::pushLine(float x0, float y0, float x1, float y1, float thickness,
                                float r, float g, float b, float a) {
    float dx = x1 - x0;
    float dy = y1 - y0;
    float len = std::hypot(dx, dy);
    if (len < 0.001f) return;
    float nx = (-dy / len) * (thickness * 0.5f);
    float ny = (dx / len) * (thickness * 0.5f);
    pushQuad(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, r, g, b, a);
}

void GpuSceneRenderer::pushCircle(float cx, float cy, float radius, int segments,
                                  float r, float g, float b, float a,
                                  float innerR, float innerG, float innerB, float innerA) {
    float cr = (innerR >= 0.0f) ? innerR : r;
    float cg = (innerG >= 0.0f) ? innerG : g;
    float cb = (innerB >= 0.0f) ? innerB : b;
    float ca = (innerA >= 0.0f) ? innerA : a;

    for (int i = 0; i < segments; ++i) {
        float a0 = (2.0f * kPi * i) / segments;
        float a1 = (2.0f * kPi * (i + 1)) / segments;
        m_colorBatch.push_back({cx, cy, cr, cg, cb, ca});
        m_colorBatch.push_back({cx + std::cos(a0) * radius, cy + std::sin(a0) * radius, r, g, b, a});
        m_colorBatch.push_back({cx + std::cos(a1) * radius, cy + std::sin(a1) * radius, r, g, b, a});
    }
}

void GpuSceneRenderer::flushColorBatch(int virtW, int virtH, bool additive) {
    if (m_colorBatch.empty()) return;
    glBlendFunc(GL_SRC_ALPHA, additive ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);

    m_colorProg->bind();
    m_colorProg->setUniformValue("uVirtSize", static_cast<float>(virtW), static_cast<float>(virtH));

    glBindVertexArray(m_colorVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_colorVbo);
    const GLsizeiptr colorBytes = static_cast<GLsizeiptr>(m_colorBatch.size() * sizeof(VertexPC));
    glBufferData(GL_ARRAY_BUFFER, colorBytes, nullptr, GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, colorBytes, m_colorBatch.data());
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(m_colorBatch.size()));
    glBindVertexArray(0);
    m_colorProg->release();

    if (additive) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
}

void GpuSceneRenderer::drawTexturedQuad(GLuint tex, float targetX, float targetY,
                                        float imgW, float imgH, float anchorX, float anchorY,
                                        float angleRad, float scale,
                                        float tintR, float tintG, float tintB, float opacity,
                                        int virtW, int virtH) {
    if (!tex || scale <= 0.0001f || opacity <= 0.001f) return;

    float cosA = std::cos(angleRad);
    float sinA = std::sin(angleRad);

    auto xform = [&](float lx, float ly, float& ox, float& oy) {
        float sx = (lx - anchorX) * scale;
        float sy = (ly - anchorY) * scale;
        ox = targetX + (sx * cosA - sy * sinA);
        oy = targetY + (sx * sinA + sy * cosA);
    };

    float x0, y0, x1, y1, x2, y2, x3, y3;
    xform(0.0f, 0.0f, x0, y0);
    xform(imgW, 0.0f, x1, y1);
    xform(imgW, imgH, x2, y2);
    xform(0.0f, imgH, x3, y3);

    const VertexPT verts[6] = {
        {x0, y0, 0.0f, 0.0f, tintR, tintG, tintB, opacity},
        {x1, y1, 1.0f, 0.0f, tintR, tintG, tintB, opacity},
        {x2, y2, 1.0f, 1.0f, tintR, tintG, tintB, opacity},
        {x0, y0, 0.0f, 0.0f, tintR, tintG, tintB, opacity},
        {x2, y2, 1.0f, 1.0f, tintR, tintG, tintB, opacity},
        {x3, y3, 0.0f, 1.0f, tintR, tintG, tintB, opacity}
    };

    m_spriteProg->bind();
    m_spriteProg->setUniformValue("uVirtSize", static_cast<float>(virtW), static_cast<float>(virtH));
    m_spriteProg->setUniformValue("uTex", 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glBindVertexArray(m_spriteVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_spriteVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    m_spriteProg->release();
}

} // namespace Graphics
