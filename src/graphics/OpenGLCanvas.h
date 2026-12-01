#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>

#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>

#include "Framebuffer.h"
#include "GpuSceneRenderer.h"
#include "InputController.h"

namespace Core {
class GameStateManager;
}

namespace Graphics {

/**
 * @brief Hardware-accelerated Qt 6 OpenGL 3.3 Core canvas (4x MSAA).
 *
 * Renders active race scenes directly on the GPU at native HiDPI resolution using
 * GpuSceneRenderer, then alpha-composites the HUD/UI overlay framebuffer cleanly on top.
 * Menu screens render via the GPU textured fullscreen quad with aspect-ratio letterboxing.
 * Preserves exact InputController keyboard/mouse coordinate mapping.
 */
class OpenGLCanvas : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT
public:
    OpenGLCanvas(Framebuffer& uiFramebuffer,
                 std::mutex& uiBufferMutex,
                 std::atomic<uint64_t>& uiGeneration,
                 Core::GameStateManager& stateManager,
                 Core::InputController& inputController,
                 std::function<void()> onGpuUnavailable = {},
                 QWidget* parent = nullptr);
    ~OpenGLCanvas() override;

    void setRenderAlpha(float alpha) { m_renderAlpha = alpha; }

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    bool event(QEvent* event) override;

private:
    Framebuffer& m_framebuffer;
    std::mutex& m_uiBufferMutex;
    std::atomic<uint64_t>& m_uiGeneration;
    Core::GameStateManager& m_stateManager;
    Core::InputController& m_input;
    GpuSceneRenderer m_gpuRenderer;
    std::function<void()> m_onGpuUnavailable;
    float m_renderAlpha = 1.0f;
};

} // namespace Graphics
