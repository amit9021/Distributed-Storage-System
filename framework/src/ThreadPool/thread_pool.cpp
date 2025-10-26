/***********************
    dev: Amit Senouf
    rev: Linoy
    date: 30/7/24
    status: approved
************************/

#include "thread_pool.hpp"
#include <iostream>

namespace dsi
{
thread_local bool l_stop = false;

void ThreadPool::WorkerFunc(ThreadPool* pool)
{
        while (l_stop == false)
        {
                TPTask_t task;
                pool->m_task_queue.Pop(task);
                task.first->Run();
        }

}

/*************Internal Task *************/

class StopTask : public ThreadPool::ITask
{
public:

        void Run()
        {
                l_stop = true;
        }

};

class PauseTask : public ThreadPool::ITask
{
public:
        PauseTask(sem_t& pause_sem) : m_pause_sem(pause_sem)
        {}
        void Run()
        {
                sem_wait(&m_pause_sem);
        }
private:

        sem_t& m_pause_sem;
};

ThreadPool::ThreadPool(size_t num_threads) : m_num_threads(num_threads), m_pauseFlag(false), m_n_of_pause(0)
{
        sem_init(&m_pause_sem, 0, 0);
        for (size_t i = 0; i < num_threads; ++i)
        {
                std::thread* worker = new std::thread(WorkerFunc, this);
                m_threads[worker->get_id()] = worker;
        }
}

ThreadPool::~ThreadPool() noexcept
{
        std::shared_ptr<ThreadPool::ITask> Stop(new StopTask());

        for (size_t i = 0; i < m_num_threads; ++i)
        {
                Add(Stop, m_Priority::VERY_LOW);
        }
        Resume();

        for (auto thr : m_threads)
        {
                thr.second->join();
                delete thr.second;
        }

        sem_destroy(&m_pause_sem);
        m_threads.clear();

}

void ThreadPool::Add(std::shared_ptr<ITask> task, Priority priority)
{
        try
        {
                m_task_queue.Push(TPTask_t(task, priority));
        }
        catch (const std::system_error& e)
        {
                throw;
        }

}

void ThreadPool::Add(std::shared_ptr<ITask> task, m_Priority p)
{
        m_task_queue.Push(TPTask_t(task, Priority(p)));
}

void ThreadPool::Pause() noexcept
{
        m_pauseFlag = true;
        std::shared_ptr<ThreadPool::ITask> pause(new PauseTask(m_pause_sem));
        for (size_t i = 0; i < m_num_threads; ++i)
        {
                Add(pause, m_Priority::VERY_HIGH);

        }
        m_n_of_pause += m_num_threads;
}

void ThreadPool::Resume() noexcept
{
        m_pauseFlag = false;
        for (size_t i = 0; i < m_n_of_pause; ++i)
        {
                sem_post(&m_pause_sem);
        }
        m_n_of_pause = 0;
}

void ThreadPool::Stop() noexcept
{
        std::shared_ptr<ThreadPool::ITask> Stop(new StopTask());

        for (size_t i = 0; i < m_num_threads; ++i)
        {
                Add(Stop, m_Priority::ULTRA_HIGH);
        }
        Resume();
        for (auto thr : m_threads)
        {
                thr.second->join();
                delete thr.second;
        }

        m_threads.clear();
}

void ThreadPool::SetNumOfThreads(size_t num_threads)
{
        int threads_to_change = num_threads - m_num_threads;
        std::shared_ptr<ThreadPool::ITask> Stop(new StopTask());
        while (threads_to_change < 0)
        {
                Add(Stop, m_Priority::ULTRA_HIGH);
                ++threads_to_change;
        }

        while (threads_to_change > 0)
        {
                if (m_pauseFlag == true)
                {
                        Pause();
                }
                std::thread* worker = new std::thread(WorkerFunc, this);
                m_threads[worker->get_id()] = worker;

                --threads_to_change;
        }

        m_num_threads = num_threads;
}

}// namespace dsi
