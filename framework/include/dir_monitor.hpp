
#ifndef __DIRMONITOR_HPP__
#define __DIRMONITOR_HPP__

#include <sys/inotify.h> // inotify
#include <string> //std::string
#include <climits> 
#include <thread>


#include "publisher.hpp" // publisher header
#include "dll_loader.hpp"

namespace dsi
{
class DirMonitor
{
public:
        explicit DirMonitor(const std::string& dirPath); // throw bad alloc
        void RunMonitor();
        void Subscribe(DllLoader* loader);
        ~DirMonitor() noexcept;

private:
        int m_init_fd;
        int m_dir_fd;
        const std::string m_dirPath;
        char m_buffer[sizeof(struct inotify_event) + NAME_MAX + 1];
        Publisher<std::string>* m_publisher;
        bool is_monitor_runing;
        std::thread listener_thread;
        DllLoader dl_load;

}; //Class DirMonitor



} // End of namespace dsi


#endif //__DIRMONITOR_HPP__