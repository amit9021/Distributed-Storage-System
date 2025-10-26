#define __INIT
#include <iostream>
#include "singelton.hpp"
#include "factory.hpp"
#include "thread_pool.hpp"



namespace dsi
{
// class IProduct
// {
// public:

//         virtual void Run() = 0;
// };

class ReadImp : public ThreadPool::ITask
{
public:
        void Run() { Factory<std::string, ThreadPool::ITask>* fct4 = Singleton<Factory<std::string, ThreadPool::ITask>>::GetInstance();std::cout << "factory addr: " << fct4 << std::endl; }
};

class WriteImp : public ThreadPool::ITask
{
public:
        void Run() { Factory<std::string, ThreadPool::ITask>* fct3 = Singleton<Factory<std::string, ThreadPool::ITask>>::GetInstance();std::cout << "factory addr: " << fct3 << std::endl; }
};


class ICreator
{
public:
        virtual std::function<ThreadPool::ITask* ()> CreateObj() = 0;
};

class ReadCreate : public ICreator
{
public:
        std::function<ThreadPool::ITask* ()>  CreateObj() { return []() {return new ReadImp(); }; }
};

class WriteCreate : public ICreator
{
public:
        std::function<ThreadPool::ITask* ()> CreateObj() { return []() {return new WriteImp;}; }
};

}
int main()
{
        using namespace dsi;

        Factory<std::string, ThreadPool::ITask>* fct = Singleton<Factory<std::string, ThreadPool::ITask>>::GetInstance<>();
        ThreadPool* tp = Singleton<ThreadPool>::GetInstance(10);


        ReadCreate ReadCreate;
        WriteCreate writeCreate;

        fct->Add("read", ReadCreate.CreateObj());
        std::cout << "factory addr: " << fct << " threadPool addr: " << tp << std::endl;
        Factory<std::string, ThreadPool::ITask>* fct2 = Singleton<Factory<std::string, ThreadPool::ITask>>::GetInstance<>();
        std::cout << "factory addr: " << fct << " threadPool addr: " << tp << std::endl;
        fct2->Add("write", writeCreate.CreateObj());

        std::shared_ptr<ThreadPool::ITask> read = fct->Create("read");
        std::shared_ptr<ThreadPool::ITask>  write = fct2->Create("write");
        std::cout << "factory addr: " << fct << " threadPool addr: " << tp << std::endl;
        for (size_t i = 0; i < 5; ++i)
        {


                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);
                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);
                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);
                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);
                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);
                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);
                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);

                tp->Pause();

                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);
                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);
                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);
                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);
                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);
                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);
                tp->Add(read, ThreadPool::Priority::HIGH);
                tp->Add(write, ThreadPool::Priority::HIGH);

                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                tp->Resume();


        }



        return 0;
}
