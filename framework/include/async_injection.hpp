#ifndef __ASYNC_INJECTION__
#define __ASYNC_INJECTION__

#define __INIT

#include <functional>               // std::function
#include <chrono>                   // std::chrono::milliseconds
#include "framework_interfaces.hpp" // ICommand
#include "scheduler.hpp"            // dsi::Scheduler
#include "singelton.hpp"

namespace dsi
{

class AsyncInjection
{
        using ACTION = std::function<bool()>;
        using INTERVAL = std::chrono::milliseconds;

public:
        AsyncInjection(const AsyncInjection& other) = delete;
        AsyncInjection& operator=(const AsyncInjection& other) = delete;
        AsyncInjection(AsyncInjection&& other) noexcept = delete;
        AsyncInjection& operator=(AsyncInjection&& other) noexcept = delete;

        AsyncInjection(const ACTION& action, const INTERVAL& interval);

private:
        class AsyncTask : public Scheduler::ISchedulerTask
        {
        public:
                AsyncTask(const AsyncInjection* asyncInjection);
                void Run();

        private:
                const AsyncInjection* m_asyncInjection;
                // std::shared_ptr<dsi::AsyncInjection::AsyncTask> m_task;

        }; // class AsyncTask


        ~AsyncInjection() = default;

        const ACTION m_action;
        const INTERVAL& m_interval;


}; // class AsyncInjection

} // namespace dsi

#endif // __ASYNC_INJECTION__
