#include "GameEngine.h"
#include "UITheme.h"
#include <algorithm>

namespace Core {

GameEngine::GameEngine(QWidget* parent)
    : QMainWindow(parent)
    , m_framebuffer(UI::Theme::VIRTUAL_WIDTH, UI::Theme::VIRTUAL_HEIGHT)
    , m_uiBackBuffer(UI::Theme::VIRTUAL_WIDTH, UI::Theme::VIRTUAL_HEIGHT)
    , m_canvas(new Graphics::OpenGLCanvas(m_framebuffer, m_uiBufferMutex, m_uiGeneration, m_stateManager, m_input, this))
    , m_accumulator(0.0f)
{
    setWindowTitle("Hill Climb Racing (Qt 6 OpenGL + Multithreaded Edition)");
    resize(UI::Theme::VIRTUAL_WIDTH, UI::Theme::VIRTUAL_HEIGHT);
    setCentralWidget(m_canvas);

    m_input.setOnKeyTyped([this](int key, const std::string& text) {
        waitForUiWorkerIdle();
        m_stateManager.onKeyTyped(key, text);
    });

    m_uiWorkerThread = std::thread(&GameEngine::uiWorkerLoop, this);

    connect(&m_tickTimer, &QTimer::timeout, this, &GameEngine::onTick);
}

GameEngine::~GameEngine() {
    m_tickTimer.stop();
    {
        std::lock_guard<std::mutex> lock(m_uiJobMutex);
        m_uiWorkerStop = true;
    }
    m_uiJobCv.notify_all();
    if (m_uiWorkerThread.joinable()) {
        m_uiWorkerThread.join();
    }
}

void GameEngine::uiWorkerLoop() {
    while (true) {
        float alpha = 1.0f;
        bool worldActive = false;
        {
            std::unique_lock<std::mutex> lock(m_uiJobMutex);
            m_uiJobCv.wait(lock, [this]() { return m_uiWorkerStop || m_uiJobPending; });
            if (m_uiWorkerStop && !m_uiJobPending) return;
            alpha = m_uiJobAlpha;
            worldActive = m_uiJobWorldActive;
            m_uiJobPending = false;
            m_uiJobRunning = true;
        }

        if (worldActive) {
            m_stateManager.renderUiOverlayOnly(m_uiBackBuffer, alpha);
        } else {
            m_stateManager.render(m_uiBackBuffer, alpha);
        }

        {
            std::lock_guard<std::mutex> bufLock(m_uiBufferMutex);
            std::swap(m_framebuffer.getImage(), m_uiBackBuffer.getImage());
            m_uiGeneration.fetch_add(1, std::memory_order_release);
        }

        {
            std::lock_guard<std::mutex> lock(m_uiJobMutex);
            m_uiJobRunning = false;
        }
        m_uiDoneCv.notify_all();
    }
}

void GameEngine::waitForUiWorkerIdle() {
    std::unique_lock<std::mutex> lock(m_uiJobMutex);
    m_uiDoneCv.wait(lock, [this]() { return !m_uiJobPending && !m_uiJobRunning; });
}

void GameEngine::dispatchUiWorker(float alpha, bool worldActive) {
    {
        std::lock_guard<std::mutex> lock(m_uiJobMutex);
        m_uiJobAlpha = alpha;
        m_uiJobWorldActive = worldActive;
        m_uiJobPending = true;
    }
    m_uiJobCv.notify_one();
}

void GameEngine::start() {
    m_tickTimer.setTimerType(Qt::PreciseTimer);
    m_elapsedTimer.start();
    // 60 FPS display tick interval (~16.6 ms)
    m_tickTimer.start(16);
}

void GameEngine::onTick() {
    float realDt = m_elapsedTimer.restart() / 1000.0f;
    if (realDt > 0.10f) realDt = 0.10f;

    // Ensure previous background HUD/UI rasterization finished before mutating simulation state
    waitForUiWorkerIdle();

    m_accumulator += realDt;

    m_stateManager.handleInput(m_input.state());
    m_input.resetTransientActions();

    // Fixed timestep physics tick at 120 Hz (pure simulation; audio runs once per display frame below)
    const float FIXED_DT = 1.0f / 120.0f;
    const int MAX_SUBSTEPS = 3;
    int subSteps = 0;

    while (m_accumulator >= FIXED_DT && subSteps < MAX_SUBSTEPS) {
        m_stateManager.fixedUpdate(FIXED_DT);
        m_accumulator -= FIXED_DT;
        subSteps++;
    }

    if (m_accumulator >= FIXED_DT) {
        m_accumulator = 0.0f;
    }

    // Update Qt Multimedia audio at 60 Hz display cadence instead of 120 Hz physics cadence
    m_stateManager.updateAudio(realDt);

    float alpha = m_accumulator / FIXED_DT;
    m_canvas->setRenderAlpha(alpha);

    const bool worldActive = m_stateManager.isWorldSceneActive();
    const bool modeChanged = (worldActive != m_wasWorldActive);
    m_wasWorldActive = worldActive;

    // During gameplay, refresh the HUD overlay asynchronously at ~30 Hz on Core 1 while OpenGL renders at 60 FPS on Core 0
    m_hudRefreshAccum += realDt;
    if (!worldActive || modeChanged || m_hudRefreshAccum >= (1.0f / 30.0f)) {
        m_hudRefreshAccum = 0.0f;
        dispatchUiWorker(alpha, worldActive);
    }

    // Immediately trigger OpenGL repaint in parallel with the background HUD worker
    m_canvas->update();
}

} // namespace Core
