#include <iostream>
#include <thread>
#include<unistd.h>  

#include "waitable_queue.hpp"
#include "priority_queue.hpp"

void BasicunitTest();
void MultiThreadTest();
void MultiThreadNotimeoutTest();

int main()
{
        std::cout << "Basic units:" << std::endl;
        BasicunitTest();

        std::cout << "Multi Thread time out Test:" << std::endl;
        MultiThreadTest();

        std::cout << "Multi Thread no time out Test:" << std::endl;
        MultiThreadNotimeoutTest();
}

using namespace dsi;
void WriteToQue(WaitableQueue<int, PriorityQueue<int>>& int_wq, int i, int id)
{
        int x = i + 10;

        for (; i < x; ++i)
        {
                int_wq.Push(i * 100 + id);
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        std::cout << "wait: " << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(3000));
        for (i = 0; i < x; ++i)
        {
                int_wq.Push(i * 100 + id);
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
}
using namespace dsi;
void ReadFromQue(WaitableQueue<int, PriorityQueue<int>>& int_wq, int id)
{

        int out_param = 0;
        int counter = 0;
        while (counter < 20)
        {

                ++counter;
                int_wq.Pop(out_param, std::chrono::milliseconds(1000));

                std::cout << "reader id: " << id << "_" << out_param << " " << counter << std::endl;
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
}

using namespace dsi;
void WriteToQue1(WaitableQueue<int, PriorityQueue<int>>& int_wq, int i, int id)
{
        int x = i + 10;

        for (; i < x; ++i)
        {
                int_wq.Push(i * 100 + id);
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        std::cout << "wait: " << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(3000));
        for (i = 0; i < x; ++i)
        {
                int_wq.Push(i * 100 + id);
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
}
using namespace dsi;
void ReadFromQue1(WaitableQueue<int, PriorityQueue<int>>& int_wq, int id)
{

        int out_param = 0;
        int counter = 0;
        while (counter < 20)
        {

                ++counter;
                int_wq.Pop(out_param);

                std::cout << "reader id: " << id << "_" << out_param << " " << counter << std::endl;
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
}

void MultiThreadTest()
{
        using namespace dsi;
        WaitableQueue<int, PriorityQueue<int>> int_wq;
        std::thread t1(WriteToQue, std::ref(int_wq), 1, 1), t2(ReadFromQue, std::ref(int_wq), 1), t3(ReadFromQue, std::ref(int_wq), 2), t4(ReadFromQue, std::ref(int_wq), 3);
        t1.join();
        t2.join();
        t3.join();
        t4.join();
}

void MultiThreadNotimeoutTest()
{
        using namespace dsi;
        WaitableQueue<int, PriorityQueue<int>> int_wq;
        std::thread t1(WriteToQue1, std::ref(int_wq), 1, 1), t2(ReadFromQue1, std::ref(int_wq), 1), t3(ReadFromQue1, std::ref(int_wq), 2), t4(ReadFromQue1, std::ref(int_wq), 3);
        t1.join();
        t2.join();
        t3.join();
        t4.join();
}

void BasicunitTest()
{
        using namespace dsi;
        WaitableQueue<int, PriorityQueue<int>> int_wq;
        int test = 4;
        int outparam = 0;
        int test_num = 1;


        std::cout << "TEST" << test_num++ << " Creating a queue and check if empty: ";
        if (int_wq.IsEmpty() == true)
        {
                std::cout << "PASSED" << std::endl;
        }
        else
        {
                std::cout << "Fail" << std::endl;
        }

        std::cout << "TEST" << test_num++ << " pushing item: ";
        int_wq.Push(test);
        if (int_wq.IsEmpty() == false)
        {
                std::cout << "PASSED" << std::endl;
        }
        else
        {
                std::cout << "Fail: didn't pushed an item" << std::endl;
        }

        std::cout << "TEST" << test_num++ << " pop item no timeout: ";
        int_wq.Pop(outparam);
        if (outparam == test)
        {
                std::cout << "PASSED" << std::endl;
        }
        else
        {
                std::cout << "Fail: out param is " << outparam << ", expected: " << test << std::endl;
        }

        std::cout << "      - Check empty: ";

        if (int_wq.IsEmpty() == true)
        {
                std::cout << "PASSED" << std::endl;
        }
        else
        {
                std::cout << "Fail: didn't pushed an item" << std::endl;
        }


        std::cout << "TEST" << test_num++ << " pop item from empty queue time out: ";
        std::chrono::milliseconds ms(3000);

        if (int_wq.Pop(outparam, ms) == false)
        {
                std::cout << "PASSED" << std::endl;
        }
        else
        {
                std::cout << "Fail: should wait for 3 sec" << std::endl;
        }

        std::cout << "TEST" << test_num++ << " pop item from queue time out: ";
        test = 6;
        int_wq.Push(test);
        if (int_wq.Pop(outparam, ms) == true && outparam == test)
        {
                std::cout << "PASSED" << std::endl;
        }
        else
        {
                std::cout << "Fail: should pop an item" << std::endl;
        }

}