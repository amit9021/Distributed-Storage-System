
#define _POSIX_C_SOURCE 199309L

#include "scheduler.hpp"
#include <functional>
#include <iostream>
#include <cstring>

namespace dsi
{
void TimerHandler(union sigval sv)
{
        Scheduler* scheduler = static_cast<Scheduler*>(sv.sival_ptr);

        if (scheduler->m_current_task)
        {

                if (scheduler->m_current_task->start_time <= std::chrono::system_clock::now())
                {
                        scheduler->m_current_task->Run();
                        scheduler->m_current_task = nullptr;
                }
                else
                {
                        scheduler->UpdateTimer();
                }
        }

        if (!scheduler->m_task_queue.IsEmpty())
        {
                scheduler->m_task_queue.Pop(scheduler->m_current_task);
                scheduler->UpdateTimer();
        }
}

void Scheduler::UpdateTimer()
{
        auto now = std::chrono::system_clock::now();
        auto duration = m_current_task->start_time - now;

        if (duration.count() <= 0)
        {
                duration = std::chrono::milliseconds(1);
        }

        struct itimerspec new_value;
        new_value.it_value.tv_sec = std::chrono::duration_cast<std::chrono::seconds>(duration).count();
        new_value.it_value.tv_nsec = std::chrono::duration_cast<std::chrono::nanoseconds>(duration).count() % 1000000000;
        new_value.it_interval.tv_sec = 0;
        new_value.it_interval.tv_nsec = 0;

        if (timer_settime(m_timer, CLOCK_REALTIME, &new_value, nullptr) == -1)
        {
                perror("Time handler: Failed to set timer");
        }
}

void Scheduler::AddTask(const std::shared_ptr<ISchedulerTask> task, const START_TIME& start_time)
{
        task->start_time = start_time;

        if (m_current_task)
        {
                if (m_current_task->start_time > start_time)
                {
                        m_task_queue.Push(m_current_task);
                        m_current_task = task;
                        UpdateTimer();
                }
                else
                {
                        m_task_queue.Push(task);
                }
        }
        else
        {
                m_current_task = task;
                UpdateTimer();
        }
}

Scheduler::Scheduler() : m_current_task(nullptr)
{
        struct sigevent sig_event;
        memset(&sig_event, 0, sizeof(sig_event));
        sig_event.sigev_notify = SIGEV_THREAD;
        sig_event.sigev_value.sival_ptr = this;
        sig_event.sigev_notify_function = TimerHandler;

        if (timer_create(CLOCK_REALTIME, &sig_event, &m_timer) == -1)
        {
                perror("Failed to create timer");
        }
}
Scheduler::~Scheduler()
{
        if (timer_delete(m_timer) == -1)
        {
                perror("Failed to delete timer");
        }
}

}