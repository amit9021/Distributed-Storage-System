#define __INIT
#ifndef __SCHEDULER_HPP__
#define __SCHEDULER_HPP__

#include <chrono>  // std::chrono
#include <time.h>  // timer_t
#include <csignal> // struct sigevent
#include <mutex>   // std::mutex

#include "singelton.hpp"        // singleton header
#include "waitable_queue.hpp"   // waitable_queue header
#include "priority_queue.hpp"   // priority_queue header

namespace dsi
{

using START_TIME = std::chrono::time_point<std::chrono::system_clock>;

class Scheduler
{

public:
        class ISchedulerTask
        {
        public:
                virtual void Run() = 0;
                virtual ~ISchedulerTask() = default;

                START_TIME start_time;
        };

        void AddTask(const std::shared_ptr<ISchedulerTask> task, const START_TIME& start_time);

        Scheduler(const Scheduler& other) = delete;
        Scheduler& operator=(const Scheduler& other) = delete;
        Scheduler(Scheduler&& other) = delete;
        Scheduler& operator=(Scheduler&& other) = delete;

private:

        friend Singleton<Scheduler>;
        friend void TimerHandler(union sigval sv);
        Scheduler();
        ~Scheduler();
        void UpdateTimer();

        class TaskCompare
        {
        public:
                bool operator()(const std::shared_ptr<ISchedulerTask>& lhs, const std::shared_ptr<ISchedulerTask>& rhs)
                {
                        return (lhs->start_time > rhs->start_time);
                }
        }; // PriorityCompare

        WaitableQueue<std::shared_ptr<ISchedulerTask>, PriorityQueue<std::shared_ptr<ISchedulerTask>, std::vector<std::shared_ptr<ISchedulerTask>>, TaskCompare>> m_task_queue;
        timer_t m_timer;
        std::shared_ptr<ISchedulerTask> m_current_task;


}; // Scheduler class

} // namespace dsi

#endif