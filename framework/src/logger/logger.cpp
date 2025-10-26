#define __INIT
#include <logger.hpp>

namespace dsi
{
Logger::Logger(const std::string& log_file) : m_file_name(log_file)
{
	m_tp = Singleton<ThreadPool>::GetInstance(1);
}

void Logger::Log(Level level, const std::string& message)
{
	if (level >= m_level)
	{
		std::shared_ptr<ThreadPool::ITask> log_task(new LogTask(level, message, m_file_name));
		m_tp->Add(log_task, ThreadPool::Priority::MED);
	}
}
void Logger::SetLoggerLevel(Level level)
{
	m_level = level;
}
} // namespace dsi
