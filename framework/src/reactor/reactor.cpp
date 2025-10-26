#include "reactor.hpp"
#include <iostream>
#include <thread>
#include <unistd.h>
#include <cstring>

namespace dsi
{
Reactor::Reactor() : m_max_fd(0)
{
	FD_ZERO(&fd_sets[READ]);
	FD_ZERO(&fd_sets[WRITE]);

}

void Reactor::Add(int fd, Mode mode, const Callback& callback)
{
	m_eventHandlers[std::make_pair(fd, mode)] = callback;
	m_max_fd = std::max(m_max_fd, fd);
	FD_SET(fd, &fd_sets[mode]);

}

void Reactor::Remove(int fd, Mode mode)
{
	m_eventHandlers.erase(std::make_pair(fd, mode));
	FD_CLR(fd, &fd_sets[mode]);
}

void Reactor::Run()
{
	m_isRunning = true;
	struct timeval timeout;
	timeout.tv_sec = 5;
	timeout.tv_usec = 0;

	while (m_isRunning)
	{
		timeout.tv_sec = 5;
		timeout.tv_usec = 0;

		fd_set current_set[NUM_OF_MODES];
		current_set[READ] = fd_sets[READ];
		current_set[WRITE] = fd_sets[WRITE];
		int result = select(m_max_fd + 1, &current_set[READ], &current_set[WRITE], nullptr, &timeout);
		if (result == -1)
		{
			std::cerr << "Error in select: " << strerror(errno) << std::endl;
		}
		for (auto fd_pair : m_eventHandlers)
		{
			for (auto set : current_set)
			{
				if (FD_ISSET(fd_pair.first.first, &set))
				{
					fd_pair.second();
				}
			}

		}

	}

}
void Reactor::Stop()
{
	m_isRunning = false;
}
}
