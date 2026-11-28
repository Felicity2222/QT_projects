#pragma once

#include "usecases/interfaces/ITaskRunner.h"
#include <QThreadPool>
#include <memory>

namespace Adapters {

class QtTaskRunner : public UseCases::ITaskRunner {
public:
    explicit QtTaskRunner(int maxThreadCount = 0);

    ~QtTaskRunner() override;

    void postTask(std::function<void()> task, int priority = 0) override;

    void cancelAllPending() override;

    int activeThreadCount() const;

    int maxThreadCount() const;

private:
    std::unique_ptr<QThreadPool> m_threadPool;
};

}
