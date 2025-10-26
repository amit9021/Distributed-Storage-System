#include "async_injection.hpp"
#include <iostream>
namespace dsi
{
using CLOCK = std::chrono::system_clock;

AsyncInjection::AsyncInjection(const ACTION& action, const INTERVAL& interval) : m_action(action), m_interval(interval)
{
        auto* async_sched = Singleton<Scheduler>::GetInstance();
        AsyncTask m_task(this);
        async_sched->AddTask(std::make_shared<AsyncTask>(m_task), CLOCK::now() + m_interval);
}

AsyncInjection::AsyncTask::AsyncTask(const AsyncInjection* asyncInjection) :m_asyncInjection(asyncInjection)
{

}

void AsyncInjection::AsyncTask::Run()
{
        if (m_asyncInjection->m_action() == false)
        {
                std::cout << "the task return false\n";
                auto* async_sched = Singleton<Scheduler>::GetInstance();
                AsyncTask m_task(m_asyncInjection);
                async_sched->AddTask(std::make_shared<AsyncTask>(m_task), CLOCK::now() + m_asyncInjection->m_interval);
        }
        else
        {
                std::cout << "the task return true\n";
                delete m_asyncInjection;
        }
}




} // namespace dsi


