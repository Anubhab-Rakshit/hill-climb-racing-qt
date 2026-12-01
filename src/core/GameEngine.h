#pragma once

#include <QMainWindow>
#include <QTimer>
#include <QElapsedTimer>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>

#include "Framebuffer.h"
#if !defined(Q_OS_IOS) && !defined(Q_OS_ANDROID)
#include "OpenGLCanvas.h"
#endif
#include "InputController.h"
#include "GameStateManager.h"

namespace Core {

/**
 * @brief Master Game Engine coordinating the 120Hz physics accumulator loop and 60Hz display refresh.
 */
class GameEngine : public QMainWindow {
    Q_OBJECT
public:
    explicit GameEngine(QWidget* parent = nullptr, bool preferGpu = false);
    ~GameEngine() override;

    void start();

    GameStateManager& stateManager() { return m_stateManager; }
    InputController& input() { return m_input; }
    Graphics::Framebuffer& framebuffer() { return m_framebuffer; }
    const Graphics::Framebuffer& framebuffer() const { return m_framebuffer; }

private slots:
    void onTick();

private:
    void uiWorkerLoop();
    void waitForUiWorkerIdle();
    void dispatchUiWorker(float alpha, bool worldActive);
    void disableGpuRenderer();

    Graphics::Framebuffer m_framebuffer;
    Graphics::Framebuffer m_uiBackBuffer;
    std::mutex m_uiBufferMutex;
    std::atomic<uint64_t> m_uiGeneration{1};

    InputController m_input;
    GameStateManager m_stateManager;
    QWidget* m_canvas = nullptr;
#if !defined(Q_OS_IOS) && !defined(Q_OS_ANDROID)
    Graphics::OpenGLCanvas* m_glCanvas = nullptr;
#endif
    std::atomic<bool> m_useGpuRenderer{true};

    // Dedicated background UI/HUD rasterizer thread (runs in parallel with OpenGL paintGL & VSync)
    std::thread m_uiWorkerThread;
    std::mutex m_uiJobMutex;
    std::condition_variable m_uiJobCv;
    std::condition_variable m_uiDoneCv;
    bool m_uiWorkerStop = false;
    bool m_uiJobPending = false;
    bool m_uiJobRunning = false;
    float m_uiJobAlpha = 1.0f;
    bool m_uiJobWorldActive = false;
    float m_hudRefreshAccum = 0.0f;
    bool m_wasWorldActive = false;

    QTimer m_tickTimer;
    QElapsedTimer m_elapsedTimer;
    float m_accumulator;
};

} // namespace Core
