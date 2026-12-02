#include "OpenGLCanvas.h"
#include "GameStateManager.h"
#include "NetworkTypes.h"

#include <QPainter>
#include <QSurfaceFormat>
#include <algorithm>
#include <utility>
#include <vector>

namespace Graphics {

OpenGLCanvas::OpenGLCanvas(Framebuffer& uiFramebuffer,
                           std::mutex& uiBufferMutex,
                           std::atomic<uint64_t>& uiGeneration,
                           Core::GameStateManager& stateManager,
                           Core::InputController& inputController,
                           std::function<void()> onGpuUnavailable,
                           QWidget* parent)
    : QOpenGLWidget(parent)
    , m_framebuffer(uiFramebuffer)
    , m_uiBufferMutex(uiBufferMutex)
    , m_uiGeneration(uiGeneration)
    , m_stateManager(stateManager)
    , m_input(inputController)
    , m_onGpuUnavailable(std::move(onGpuUnavailable))
{
    QSurfaceFormat fmt;
#ifdef Q_OS_ANDROID
    fmt.setRenderableType(QSurfaceFormat::OpenGLES);
    fmt.setVersion(3, 0);
    fmt.setSamples(0);
#else
    fmt.setRenderableType(QSurfaceFormat::OpenGL);
    fmt.setVersion(3, 3);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setSamples(4);
#endif
    fmt.setSwapInterval(0);
    setFormat(fmt);

    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setAttribute(Qt::WA_AcceptTouchEvents);
    setUpdateBehavior(QOpenGLWidget::NoPartialUpdate);
}

OpenGLCanvas::~OpenGLCanvas() {
    if (context()) {
        makeCurrent();
        m_gpuRenderer.shutdown();
        doneCurrent();
    }
}

void OpenGLCanvas::initializeGL() {
    initializeOpenGLFunctions();
#ifndef Q_OS_ANDROID
    glEnable(GL_MULTISAMPLE);
#endif
    glClearColor(0.02f, 0.03f, 0.05f, 1.0f);
    if (!m_gpuRenderer.initialize() && m_onGpuUnavailable) {
        m_onGpuUnavailable();
    }
}

void OpenGLCanvas::resizeGL(int /*w*/, int /*h*/) {
    // Viewport letterboxing is computed dynamically in paintGL with devicePixelRatio
}

void OpenGLCanvas::paintGL() {
    if (!m_gpuRenderer.isInitialized()) {
        QPainter painter(this);
        std::lock_guard<std::mutex> lock(m_uiBufferMutex);
        painter.drawImage(rect(), m_framebuffer.getImage());
        return;
    }

    const qreal dpr = devicePixelRatioF();
    const int fbW = std::max(1, static_cast<int>(width() * dpr));
    const int fbH = std::max(1, static_cast<int>(height() * dpr));

    const int virtW = m_framebuffer.width();
    const int virtH = m_framebuffer.height();

    // Aspect-ratio letterbox viewport (matches InputController mouse mapping 1:1)
    const float scaleX = static_cast<float>(fbW) / static_cast<float>(virtW);
    const float scaleY = static_cast<float>(fbH) / static_cast<float>(virtH);
    const float scale = std::min(scaleX, scaleY);

    const int viewW = std::max(1, static_cast<int>(virtW * scale));
    const int viewH = std::max(1, static_cast<int>(virtH * scale));
    const int viewX = (fbW - viewW) / 2;
    const int viewY = (fbH - viewH) / 2;

    glViewport(0, 0, fbW, fbH);
    glClearColor(0.02f, 0.03f, 0.05f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    const bool worldActive = m_stateManager.isWorldSceneActive();

    if (worldActive) {
        const auto& physics = m_stateManager.physics();
        const auto& dayNight = m_stateManager.terrainRasterizer().dayNightCycle();
        const auto& particles = m_stateManager.particleSystem();

        if (m_stateManager.isSplitScreenActive()) {
            // Hardware Split-Screen: P1 top viewport, P2 bottom viewport
            const int halfVirtH = 266;
            const int p1ViewH = static_cast<int>(halfVirtH * scale);
            const int p2ViewH = static_cast<int>(halfVirtH * scale);
            const int p1ViewY = viewY + viewH - p1ViewH;
            const int p2ViewY = viewY;

            // Top viewport (Player 1)
            glViewport(viewX, p1ViewY, viewW, p1ViewH);
            m_stateManager.camera().setRenderAlpha(m_renderAlpha);
            GpuSceneRenderer::WorldRenderParams p1;
            p1.camera = &m_stateManager.camera();
            p1.terrain = &physics.terrain();
            p1.dayNight = &dayNight;
            p1.particles = &particles;
            p1.primaryVehicle = &physics.vehicle();
            p1.secondaryVehicle = &physics.vehicle2();
            p1.secondaryOpacity = 0.55f;
            p1.collectedMask = &physics.itemsCollectedP1();
            p1.gameTime = m_stateManager.gameTime();
            p1.hazardTime = physics.hazardTime();
            p1.alpha = m_renderAlpha;
            p1.virtualWidth = virtW;
            p1.virtualHeight = halfVirtH;
            m_gpuRenderer.renderWorld(p1);

            // Bottom viewport (Player 2)
            glViewport(viewX, p2ViewY, viewW, p2ViewH);
            m_stateManager.camera2().setRenderAlpha(m_renderAlpha);
            GpuSceneRenderer::WorldRenderParams p2;
            p2.camera = &m_stateManager.camera2();
            p2.terrain = &physics.terrain();
            p2.dayNight = &dayNight;
            p2.particles = &particles;
            p2.primaryVehicle = &physics.vehicle2();
            p2.secondaryVehicle = &physics.vehicle();
            p2.secondaryOpacity = 0.55f;
            p2.collectedMask = &physics.itemsCollectedP2();
            p2.gameTime = m_stateManager.gameTime();
            p2.hazardTime = physics.hazardTime();
            p2.alpha = m_renderAlpha;
            p2.virtualWidth = virtW;
            p2.virtualHeight = halfVirtH;
            m_gpuRenderer.renderWorld(p2);

            // Composite split-screen HUD & divider bar
            glViewport(viewX, viewY, viewW, viewH);
            {
                std::lock_guard<std::mutex> lock(m_uiBufferMutex);
                m_gpuRenderer.compositeOverlayImage(m_framebuffer.getImage(), true, 0.0f,
                                                    m_uiGeneration.load(std::memory_order_acquire));
            }
        } else {
            // Single-Player or Online Race full-resolution OpenGL pass
            glViewport(viewX, viewY, viewW, viewH);
            m_stateManager.camera().setRenderAlpha(m_renderAlpha);

            Network::RemotePlayerState ghostState;
            const bool hasGhost = m_stateManager.getGhostRenderState(ghostState);

            std::vector<Network::RemotePlayerState> opponents;
            if (m_stateManager.currentState() == Core::StateType::ONLINE_RACE) {
                for (const auto& kv : m_stateManager.networkOpponents()) {
                    opponents.push_back(kv.second);
                }
            }

            GpuSceneRenderer::WorldRenderParams params;
            params.camera = &m_stateManager.camera();
            params.terrain = &physics.terrain();
            params.dayNight = &dayNight;
            params.particles = &particles;
            params.primaryVehicle = &physics.vehicle();
            if (m_stateManager.isAiMultiplayerActive()) {
                params.secondaryVehicle = &physics.vehicle2();
                params.secondaryOpacity = 0.92f;
            }
            params.ghostVehicle = hasGhost ? &ghostState : nullptr;
            params.remoteOpponents = opponents.empty() ? nullptr : &opponents;
            params.gameTime = m_stateManager.gameTime();
            params.hazardTime = physics.hazardTime();
            params.alpha = m_renderAlpha;
            params.virtualWidth = virtW;
            params.virtualHeight = virtH;
            params.hasPursuer = m_stateManager.isRamayanaEvent();
            params.pursuerX = m_stateManager.ramayanaPursuerX();
            params.pursuerY = m_stateManager.ramayanaPursuerY();
            m_gpuRenderer.renderWorld(params);

            float boostFx = 0.0f;
            if (physics.vehicle().isBoosting() && physics.vehicle().getSpeedKmh() > 35.0f) {
                boostFx = std::clamp(physics.vehicle().getSpeedKmh() / 110.0f, 0.35f, 1.0f);
            }
            {
                std::lock_guard<std::mutex> lock(m_uiBufferMutex);
                m_gpuRenderer.compositeOverlayImage(m_framebuffer.getImage(), true, boostFx,
                                                    m_uiGeneration.load(std::memory_order_acquire));
            }
        }
    } else {
        // Pure UI/Menu screens composited cleanly via GPU texture
        glViewport(viewX, viewY, viewW, viewH);
        {
            std::lock_guard<std::mutex> lock(m_uiBufferMutex);
            m_gpuRenderer.compositeOverlayImage(m_framebuffer.getImage(), false, 0.0f,
                                                m_uiGeneration.load(std::memory_order_acquire));
        }
    }
}

void OpenGLCanvas::keyPressEvent(QKeyEvent* event) {
    m_input.onKeyPress(event);
}

void OpenGLCanvas::keyReleaseEvent(QKeyEvent* event) {
    m_input.onKeyRelease(event);
}

void OpenGLCanvas::mouseMoveEvent(QMouseEvent* event) {
    m_input.onMouseMove(event, m_framebuffer.width(), m_framebuffer.height(), width(), height());
}

void OpenGLCanvas::mousePressEvent(QMouseEvent* event) {
    m_input.onMousePress(event, m_framebuffer.width(), m_framebuffer.height(), width(), height());
}

void OpenGLCanvas::mouseReleaseEvent(QMouseEvent* event) {
    m_input.onMouseRelease(event, m_framebuffer.width(), m_framebuffer.height(), width(), height());
}

bool OpenGLCanvas::event(QEvent* event) {
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
    case QEvent::TouchCancel:
        m_input.onTouchEvent(static_cast<QTouchEvent*>(event), m_framebuffer.width(), m_framebuffer.height(), width(), height());
        event->accept();
        return true;
    default:
        return QOpenGLWidget::event(event);
    }
}

} // namespace Graphics
