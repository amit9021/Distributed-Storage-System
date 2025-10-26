
#ifndef __LOGGER_HPP__
#define __LOGGER_HPP__

#include <fstream>  // std::fstream
#include <iomanip> // std::put_time

#include "thread_pool.hpp"
#include "singelton.hpp"

namespace dsi
{

class Logger
{
public:
        enum Level
        {
                TRACE,
                DEBUG,
                INFO,
                WARN,
                ERROR,
                FATAL,
        };

        void Log(Level level, const std::string& message);
        void SetLoggerLevel(Level level);

private:
        Level m_level;
        explicit Logger(const std::string& log_file);
        ~Logger() noexcept = default;
        ThreadPool* m_tp;
        friend class Singleton<Logger>;
        std::string m_file_name;

        class LogTask : public ThreadPool::ITask
        {
        public:
                LogTask(Level l, const std::string& message, std::string& file_name) : m_l(l), m_message(message), m_file_name(file_name)
                {
                        auto now = std::chrono::system_clock::now();
                        std::time_t now_time = std::chrono::system_clock::to_time_t(now);
                        m_now_tm = std::localtime(&now_time);
                }
                void Run()
                {
                        std::fstream m_logger_fd;
                        m_logger_fd.open(m_file_name, std::ios::in | std::ios::out | std::ios::app);

                        m_logger_fd << std::put_time(m_now_tm, "[%d/%m/%Y %H:%M:%S] ") <<
                                GetLevelStr() << " - " << m_message << std::endl;

                        m_logger_fd.flush();
                        m_logger_fd.close();
                };

        private:
                std::string GetLevelStr()
                {
                        switch (m_l)
                        {
                                case TRACE: return "[TRACE]";
                                case DEBUG:return "[DEBUG]";
                                case INFO:return "[INFO]";
                                case WARN:return "[WARN]";
                                case ERROR:return "[ERROR]";
                                case FATAL:return "[FATAL]";
                                default: return "[NOT VALID LVL]";
                        }
                }
                Level m_l;
                std::string m_message;
                std::string m_file_name;
                std::string level;
                std::tm* m_now_tm;
        }; // class Itask::LogTask


}; // Class Logger


} // End of namespace dsi

#endif //__LOGGER_HPP__

