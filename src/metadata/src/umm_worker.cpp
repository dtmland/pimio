#include "umm_worker.h"

namespace pimio::metadata {

UmmWorker &UmmWorker::instance()
{
    static UmmWorker worker;
    return worker;
}

UmmWorker::UmmWorker()
    : m_thread([this] { runLoop(); })
{
}

UmmWorker::~UmmWorker()
{
    {
        std::lock_guard lock(m_mutex);
        m_stopping = true;
    }
    m_ready.notify_all();
    m_thread.join();
}

void UmmWorker::runLoop()
{
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock lock(m_mutex);
            m_ready.wait(lock, [this] { return m_stopping || !m_tasks.empty(); });
            if (m_tasks.empty()) {
                return;
            }
            task = std::move(m_tasks.front());
            m_tasks.pop_front();
        }
        task();
    }
}

} // namespace pimio::metadata
