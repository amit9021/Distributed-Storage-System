#include "framework.hpp"
#include "framework_interfaces.hpp"
#include <iostream>
#include <map>
#include <unistd.h>
#include <cstring>

namespace dsi
{

class TestTaskData : public ITaskData<std::string>
{
public:
        TestTaskData(char* buffer)
        {
                memcpy(m_buffer, buffer, sizeof(m_buffer));
        }
        std::string GetKey() const
        {
                return "TEST";
        }

        char m_buffer[100];

};

class TestIproxy : public IInputProxy<std::string>
{
public:
        TestIproxy(int fd) : m_fd(fd)
        {

        }
        ITaskData<std::string>* GetTaskData()
        {
                memset(buffer, 0, sizeof(buffer));
                read(m_fd, buffer, sizeof(buffer));
                m_taskData = new TestTaskData(buffer);
                return m_taskData;
        }
private:
        ITaskData<std::string>* m_taskData;
        char buffer[100];
        int m_fd;
};


class QuitTestTaskData : public ITaskData<std::string>
{
public:
        QuitTestTaskData(Framework<std::string>& fw) : m_fw(fw) {}

        std::string GetKey() const
        {
                return "Quit";
        }

        Framework<std::string>& m_fw;

};
class QuitProxy : public IInputProxy<std::string>
{
public:
        QuitProxy(Framework<std::string>& fw) : m_fw(fw) {}

        ITaskData<std::string>* GetTaskData()
        {
                m_taskData = new QuitTestTaskData(m_fw);
                return m_taskData;
        }
private:
        ITaskData<std::string>* m_taskData;
        Framework<std::string>& m_fw;
};

class TestCommand : public ICommand
{
public:
        TestCommand(ITaskData<std::string>* task) : m_task(task) {}
        void Run()
        {
                const TestTaskData* taskData = dynamic_cast<const TestTaskData*>(m_task);
                std::cout << taskData->m_buffer << std::endl;
        }

private:
        ITaskData<std::string>* m_task;

};

class QuitCommand : public ICommand
{
public:
        QuitCommand(ITaskData<std::string>* task) : m_task(task) {}
        void Run()
        {
                const QuitTestTaskData* taskData = dynamic_cast<const QuitTestTaskData*>(m_task);
                std::cout << " Stop Command" << std::endl;
                taskData->m_fw.Stop();
        }

private:
        ITaskData<std::string>* m_task;

};

ICommand* QuitTestCommand(ITaskData<std::string>* task)
{
        return new QuitCommand(task);
};

ICommand* createTestCommand(ITaskData<std::string>* task)
{
        return new TestCommand(task);
};

}

int main()
{
        using namespace dsi;

        std::map<std::pair<int, Reactor::Mode>, IInputProxy<std::string>*> callBacks;
        std::map < std::string, std::function<ICommand* (ITaskData<std::string>*)>> creators;

        int pipe_fds[2];
        if (pipe(pipe_fds) == -1)
        {
                std::cerr << "Failed to create pipe" << std::endl;
                return 1;
        }

        int read_fd = pipe_fds[0];
        int write_fd = pipe_fds[1];

        TestIproxy Calbk_mock(read_fd);

        callBacks.insert(std::make_pair(std::make_pair(read_fd, Reactor::Mode::READ), &Calbk_mock));
        creators.insert(std::make_pair("TEST", createTestCommand));
        creators.insert(std::make_pair("Quit", QuitTestCommand));

        Framework<std::string> frameWork("./plugin", callBacks, creators);
        QuitProxy Q_mock(frameWork);
        callBacks.insert(std::make_pair(std::make_pair(STDIN_FILENO, Reactor::Mode::READ), &Q_mock));

        const char* msg = "Hello, Reactor!";
        write(write_fd, msg, strlen(msg));

        frameWork.Start();



        return 0;
}