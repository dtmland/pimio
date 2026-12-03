#include "umm_worker.h"

namespace pimio::metadata {

UmmWorker &UmmWorker::instance()
{
    static UmmWorker worker;
    return worker;
}

UmmWorker::UmmWorker()
{
    m_context = new QObject;
    m_context->moveToThread(&m_thread);
    QObject::connect(&m_thread, &QThread::finished, m_context, &QObject::deleteLater);
    m_thread.start();
}

UmmWorker::~UmmWorker()
{
    m_thread.quit();
    m_thread.wait();
}

} // namespace pimio::metadata
