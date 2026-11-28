#include "QtTaskRunner.h"
#include <QRunnable>
#include <QThread>

namespace Adapters {

namespace {

class LambdaRunnable : public QRunnable {
public:
    explicit LambdaRunnable(std::function<void()> task)
        : m_task(std::move(task)) {
        setAutoDelete(true);
    }

    void run() override {
        if (m_task) {
            m_task();
        }
    }

private:
    std::function<void()> m_task;
};
}

QtTaskRunner::QtTaskRunner(int maxThreadCount)
    : m_threadPool(std::make_unique<QThreadPool>()) {
    if (maxThreadCount > 0) {
        m_threadPool->setMaxThreadCount(maxThreadCount);
    } else {
        m_threadPool->setMaxThreadCount(std::max(2, QThread::idealThreadCount()));
    }
}

QtTaskRunner::~QtTaskRunner() {
    if (m_threadPool) {
        m_threadPool->clear();
        m_threadPool->waitForDone(1000);
    }
}

void QtTaskRunner::postTask(std::function<void()> task, int priority) {
    if (!m_threadPool || !task) {
        return;
    }
    auto* runnable = new LambdaRunnable(std::move(task));
    m_threadPool->start(runnable, priority);
}

void QtTaskRunner::cancelAllPending() {
    if (m_threadPool) {
        m_threadPool->clear();
    }
}

int QtTaskRunner::activeThreadCount() const {
    return m_threadPool ? m_threadPool->activeThreadCount() : 0;
}

int QtTaskRunner::maxThreadCount() const {
    return m_threadPool ? m_threadPool->maxThreadCount() : 0;
}

}
