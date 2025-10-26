

#ifndef __THREAD_POOL_HPP__
#define __THREAD_POOL_HPP__

#include <atomic>        // std::atomic
#include <mutex>         // mtx
#include <semaphore.h>   // sem
#include <thread>        // thread::hardware_concurrency()
#include <unordered_map> // unordered_map

#include "priority_queue.hpp"
#include "singelton.hpp"
#include "waitable_queue.hpp"

namespace dsi
{

class ThreadPool
{
public:
	enum class Priority { LOW = 1, MED = 2, HIGH = 3 };

	~ThreadPool() noexcept;
	ThreadPool(const ThreadPool&) = delete;
	ThreadPool& operator=(const ThreadPool&) = delete;

	ThreadPool(ThreadPool&& other) = delete;
	ThreadPool& operator=(ThreadPool&& other) = delete;

	void SetNumOfThreads(size_t num_threads); // throw(std::system_error);

	class ITask
	{
	public:
		virtual void Run() = 0;
		virtual ~ITask() = default;
	}; // Class ITask

	void Add(std::shared_ptr<ITask> task,
		Priority priority); // throw(std::system_error);
	void Pause() noexcept;
	void Resume() noexcept;
	void Stop() noexcept;

private:
	explicit ThreadPool(size_t num_threads = std::thread::hardware_concurrency());
	enum class m_Priority { VERY_LOW = 0, VERY_HIGH = 4, ULTRA_HIGH = 5 };
	typedef std::pair<std::shared_ptr<ITask>, Priority> TPTask_t;
	class PriorityCompare
	{
	public:
		bool operator()(const TPTask_t& lhs, const TPTask_t& rhs)
		{
			return (lhs.second < rhs.second);
		}
	}; // Class PriorityCompare

	std::unordered_map<std::thread::id, std::thread*> m_threads;
	WaitableQueue<TPTask_t,
		PriorityQueue<TPTask_t, std::vector<TPTask_t>, PriorityCompare>>
		m_task_queue;

	friend Singleton<ThreadPool>;

	size_t m_num_threads;

	std::atomic<bool> m_pauseFlag;

	static void WorkerFunc(ThreadPool* pool);
	void Add(std::shared_ptr<ITask> task, m_Priority p);

	std::mutex m_mtx;
	std::atomic<size_t> m_n_of_pause;
	sem_t m_pause_sem;

}; // Class ThreadPool

} // End of namespace dsi

#endif //_THREAD_POOL_HPP__