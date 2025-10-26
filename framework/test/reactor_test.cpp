#include "reactor.hpp"
#include <iostream>
#include <thread>
#include <unistd.h> 
#include <cstring>

void ReadCallback()
{
        std::cout << "Read callback triggered" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
}

void WriteCallback()
{
        std::cout << "Write callback triggered" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
}

int main()
{
        using namespace dsi;
        Reactor reactor;

        int pipe_fds[2];
        if (pipe(pipe_fds) == -1)
        {
                std::cerr << "Failed to create pipe" << std::endl;
                return 1;
        }

        int read_fd = pipe_fds[0];
        int write_fd = pipe_fds[1];

        reactor.Add(read_fd, Reactor::READ, ReadCallback);
        reactor.Add(write_fd, Reactor::WRITE, WriteCallback);
        reactor.Add(STDIN_FILENO, Reactor::READ, [&reactor]() {
                char input[4] = { 0 };
                read(STDIN_FILENO, input, 4);
                if (strcmp(input, "quit") == 0)
                {
                        reactor.Stop();
                }
                });

        std::thread reactor_thread([&reactor]() {reactor.Run();});


        const char* msg = "Hello, Reactor!";
        write(write_fd, msg, strlen(msg));
        std::string input;
        while (input != "quit")
        {
                std::cin >> input;
        }

        reactor_thread.join();

        close(read_fd);
        close(write_fd);

        return 0;
}

