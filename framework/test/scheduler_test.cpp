#include "scheduler.hpp"
#include <iostream>
#include <memory>
#include <chrono>
#include <thread>

using namespace dsi;

class PrintTask : public Scheduler::ISchedulerTask
{
public:
        PrintTask(const std::string& message)
                : m_message(message)
        {}

        void Run() override
        {
                std::cout << "Task executed: " << m_message << std::endl;
        }

private:
        std::string m_message;
};

void TestScheduler()
{
        Scheduler* scheduler = Singleton<Scheduler>::GetInstance();

        auto now = std::chrono::system_clock::now();

        // Add tasks with different start times

        std::shared_ptr<Scheduler::ISchedulerTask> task1 = std::make_shared<PrintTask>("Task 1 - immediate execution");
        scheduler->AddTask(task1, now + std::chrono::seconds(1));
        std::shared_ptr<Scheduler::ISchedulerTask> task2 = std::make_shared<PrintTask>("Task 2 - execute after 3 seconds");
        scheduler->AddTask(task2, now + std::chrono::seconds(3));

        std::shared_ptr<Scheduler::ISchedulerTask> task3 = std::make_shared<PrintTask>("Task 3 - execute after 2 seconds");
        scheduler->AddTask(task3, now + std::chrono::seconds(2));


        std::shared_ptr<Scheduler::ISchedulerTask> task4 = std::make_shared<PrintTask>("Task 4 - immediate execution");
        scheduler->AddTask(task4, now + std::chrono::seconds(1));
        std::shared_ptr<Scheduler::ISchedulerTask> task5 = std::make_shared<PrintTask>("Task 5 - execute after 3 seconds");
        scheduler->AddTask(task5, now + std::chrono::seconds(3));

        std::shared_ptr<Scheduler::ISchedulerTask> task6 = std::make_shared<PrintTask>("Task 6 - execute after 2 seconds");
        scheduler->AddTask(task6, now + std::chrono::seconds(2));

        // Sleep for 5 seconds to allow tasks to execute
        std::this_thread::sleep_for(std::chrono::seconds(8));

}

int main()
{
        std::cout << "Starting Scheduler Test..." << std::endl;
        TestScheduler();
        std::cout << "Scheduler Test Completed." << std::endl;



        return 0;
}
