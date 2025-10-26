

#include "dir_monitor.hpp"
#include <unistd.h>
#include <sys/select.h>
#include <iostream>
#include <thread>
#include <cstring>



namespace dsi
{
DirMonitor::DirMonitor(const std::string& dirPath) : m_init_fd(inotify_init()), m_dirPath(dirPath), m_publisher(new Publisher<std::string>), is_monitor_runing(true), listener_thread([this]() { RunMonitor(); })
{

}

void DirMonitor::RunMonitor()
{
        Subscribe(&dl_load);
        m_dir_fd = inotify_add_watch(m_init_fd, m_dirPath.c_str(), IN_CREATE | IN_MODIFY | IN_MOVED_TO);
        if (m_dir_fd == -1)
        {
                std::cerr << "Error adding watch to directory: " << m_dirPath.c_str() << std::endl;
                return;
        }

        fd_set read_set;
        FD_ZERO(&read_set);
        FD_SET(m_init_fd, &read_set);

        struct timeval timeout;
        timeout.tv_sec = 10;
        timeout.tv_usec = 0;

        while (is_monitor_runing)
        {
                timeout.tv_sec = 10;
                timeout.tv_usec = 0;
                fd_set current = read_set;
                int res = select(m_init_fd + 1, &current, NULL, NULL, &timeout);
                if (res == -1)
                {
                        std::cerr << "Select Error... " << std::endl;
                }
                if (FD_ISSET(m_init_fd, &current))
                {

                        read(m_init_fd, m_buffer, sizeof(m_buffer));
                        struct inotify_event* event = (struct inotify_event*)&m_buffer;
                        while (event->len > 0)
                        {
                                m_publisher->Notify(m_dirPath + "/" + event->name);
                                event = (struct inotify_event*)((char*)event + sizeof(struct inotify_event) + event->len);
                        }

                }

                memset(m_buffer, 0, sizeof(m_buffer));

        }

}

void DirMonitor::Subscribe(DllLoader* loader)
{
        m_publisher->Subscribe(loader);
}

DirMonitor::~DirMonitor() noexcept
{
        is_monitor_runing = false;
        listener_thread.join();
        delete m_publisher;
}


};