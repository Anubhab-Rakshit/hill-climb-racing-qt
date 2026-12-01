#pragma once

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
#include <QtGlobal>

namespace Core {

/**
 * @brief Lightweight, persistent C++20 multi-core worker thread pool.
 *
 * Automatically scales to std::thread::hardware_concurrency() and provides
 * cache-friendly parallelFor() partitioning across CPU cores with zero per-frame
 * thread creation overhead.
 */
class ThreadPool {
public:
    explicit ThreadPool(size_t threadCount = 0) {
        if (threadCount == 0) {
            unsigned int hw = std::thread::hardware_concurrency();
            threadCount = (hw > 1) ? static_cast<size_t>(hw - 1) : 2;
        }
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
        threadCount = std::clamp<size_t>(threadCount, 2, 4);
#else
        threadCount = std::clamp<size_t>(threadCount, 2, 16);
#endif

        m_workers.reserve(threadCount);
        for (size_t i = 0; i < threadCount; ++i) {
            m_workers.emplace_back([this]() { workerLoop(); });
        }
    }

    ~ThreadPool() {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_stopping = true;
        }
        m_cv.notify_all();
        for (auto& w : m_workers) {
            if (w.joinable()) w.join();
        }
    }

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    static ThreadPool& global() {
        static ThreadPool instance;
        return instance;
    }

    size_t workerCount() const { return m_workers.size(); }

    void waitIdle() {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_idleCv.wait(lock, [this]() { return m_tasks.empty() && m_activeTasks == 0; });
    }

    template <typename F>
    std::future<void> submit(F&& fn) {
        auto task = std::make_shared<std::packaged_task<void()>>(std::forward<F>(fn));
        std::future<void> fut = task->get_future();
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_tasks.emplace([task]() { (*task)(); });
        }
        m_cv.notify_one();
        return fut;
    }

    /**
     * @brief Splits [begin, end) across worker threads + the calling thread.
     * Falls back to inline execution if the range is smaller than minChunkSize.
     */
    template <typename Func>
    void parallelFor(size_t begin, size_t end, Func&& fn, size_t minChunkSize = 32) {
        if (end <= begin) return;
        const size_t total = end - begin;
        if (total <= minChunkSize || m_workers.empty()) {
            fn(begin, end);
            return;
        }

        const size_t maxChunks = std::min(m_workers.size() + 1, (total + minChunkSize - 1) / minChunkSize);
        if (maxChunks <= 1) {
            fn(begin, end);
            return;
        }

        const size_t chunkSize = (total + maxChunks - 1) / maxChunks;
        std::vector<std::future<void>> futures;
        futures.reserve(maxChunks - 1);

        // Dispatch chunks [1 .. maxChunks-1] to worker threads
        for (size_t c = 1; c < maxChunks; ++c) {
            size_t cBegin = begin + c * chunkSize;
            if (cBegin >= end) break;
            size_t cEnd = std::min(end, cBegin + chunkSize);
            futures.push_back(submit([&fn, cBegin, cEnd]() { fn(cBegin, cEnd); }));
        }

        // Execute chunk 0 on the calling thread so no core sits idle
        fn(begin, std::min(end, begin + chunkSize));

        for (auto& fut : futures) {
            fut.get();
        }
    }

private:
    void workerLoop() {
        while (true) {
            std::function<void()> job;
            {
                std::unique_lock<std::mutex> lock(m_mutex);
                m_cv.wait(lock, [this]() { return m_stopping || !m_tasks.empty(); });
                if (m_stopping && m_tasks.empty()) return;
                job = std::move(m_tasks.front());
                m_tasks.pop();
                ++m_activeTasks;
            }
            job();
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                --m_activeTasks;
                if (m_tasks.empty() && m_activeTasks == 0) {
                    m_idleCv.notify_all();
                }
            }
        }
    }

    std::vector<std::thread> m_workers;
    std::queue<std::function<void()>> m_tasks;
    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::condition_variable m_idleCv;
    size_t m_activeTasks = 0;
    bool m_stopping = false;
};

} // namespace Core
