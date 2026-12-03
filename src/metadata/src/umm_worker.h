#pragma once

#include <QMetaObject>
#include <QObject>
#include <QThread>

#include <future>
#include <memory>
#include <stdexcept>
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
        if (QThread::currentThread() == &m_thread) {
            return std::forward<Function>(function)();
        }

        auto task = std::make_shared<std::packaged_task<Result()>>(
                std::forward<Function>(function));
        std::future<Result> result = task->get_future();
        const bool invoked = QMetaObject::invokeMethod(
                m_context, [task] { (*task)(); }, Qt::BlockingQueuedConnection);
        if (!invoked) {
            throw std::runtime_error("Could not dispatch work to the libumm worker.");
        }
        return result.get();
    }

private:
    UmmWorker();
    ~UmmWorker();

    QThread m_thread;
    QObject *m_context = nullptr;
};

} // namespace pimio::metadata
