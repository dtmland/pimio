#pragma once

#include <condition_variable>
#include <deque>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>

namespace pimio::metadata {

class UmmWorker final
{
public:
    static UmmWorker &instance();

    UmmWorker(const UmmWorker &) = delete;
    UmmWorker &operator=(const UmmWorker &) = delete;

    template<typename Function>
    auto run(Function &&function) -> std::invoke_result_t<Function>
    {
        using Result = std::invoke_result_t<Function>;
        if (std::this_thread::get_id() == m_thread.get_id()) {
            return std::forward<Function>(function)();
        }

        auto task = std::make_shared<std::packaged_task<Result()>>(
                std::forward<Function>(function));
        std::future<Result> result = task->get_future();
        {
            std::lock_guard lock(m_mutex);
            if (m_stopping) {
                throw std::runtime_error("The libumm worker is stopping.");
            }
            m_tasks.emplace_back([task] { (*task)(); });
        }
        m_ready.notify_one();
        return result.get();
    }

private:
    UmmWorker();
    ~UmmWorker();
    void runLoop();

    std::mutex m_mutex;
    std::condition_variable m_ready;
    std::deque<std::function<void()>> m_tasks;
    bool m_stopping = false;
    std::thread m_thread;
};

} // namespace pimio::metadata
