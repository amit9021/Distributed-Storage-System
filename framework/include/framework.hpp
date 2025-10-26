
#define __INIT                      // handleton "permit"
#ifndef __FRAMEWORK_HPP__
#define __FRAMEWORK_HPP__

#include <map>                      // std::map
#include <functional>               // std::function

#include "singelton.hpp"            // dsi::Singleton<T>
#include "thread_pool.hpp"          // dsi::ThreadPool, dsi::ThreadPool::IThreadTask
#include "factory.hpp"              // dsi::Factory
#include "logger.hpp"               // dsi::Logger
#include "reactor.hpp"              // dsi::Reactor
#include "dir_monitor.hpp"          // dsi::DirMonitor
#include "framework_interfaces.hpp" // ICommand, IInputProxy, ITaskData

#include <iostream>

namespace dsi
{

template <class KEY>
class Framework
{
	using CallbackMap = std::map<std::pair<int, Reactor::Mode>, IInputProxy<KEY>*>;

	using CreateFunc = std::function<ICommand* (ITaskData<KEY>*)>;

	using CreatorsMap = std::map<KEY, CreateFunc>;

public:
	Framework(const std::string& pluginsFolderPath, const CallbackMap& eventsCallbacks, const CreatorsMap& creators);
	~Framework() noexcept;
	Framework& operator=(const Framework& other) = delete;
	Framework(const Framework& other) = delete;

	void Start();
	void Stop();

private:
	Reactor m_reactor;
	DirMonitor m_pluginsMonitor;
	class TPTask : public ThreadPool::ITask
	{
	public:
		explicit TPTask(ITaskData<KEY>* taskData) : m_taskData(taskData) {}
		void Run()
		{
			KEY k = m_taskData->GetKey();
			auto* m_factory = Singleton < Factory<KEY, ICommand, ITaskData<KEY>*>>::GetInstance();
			std::shared_ptr<ICommand> command = m_factory->Create(k, m_taskData);
			command->Run();
		}
		~TPTask() {}
	private:
		ITaskData<KEY>* m_taskData;
	};

}; // class Framework

template<class KEY>
inline Framework<KEY>::Framework(const std::string& pluginsFolderPath, const CallbackMap& eventsCallbacks, const CreatorsMap& creators) : m_pluginsMonitor(pluginsFolderPath)
{
	auto* m_factory = Singleton < Factory<KEY, ICommand, ITaskData<KEY>*>>::GetInstance();
	for (auto& creator : creators)
	{
		m_factory->Add(creator.first, creator.second);
	}

	for (auto& event : eventsCallbacks)
	{
		m_reactor.Add(event.first.first, event.first.second, [event]() {
			ITaskData<KEY>* task_d = event.second->GetTaskData();
			std::shared_ptr<TPTask> task(new TPTask(task_d));
			auto* m_threadpool = Singleton<ThreadPool>::GetInstance();
			m_threadpool->Add(task, ThreadPool::Priority::MED);});
	}

}

template<class KEY>
inline Framework<KEY>::~Framework() noexcept
{}

template<class KEY>
inline void Framework<KEY>::Start()
{
	m_reactor.Run();
}

template<class KEY>
inline void Framework<KEY>::Stop()
{
	m_reactor.Stop();
}

} // namespace dsi



#endif //__FRAMEWORK_HPP__