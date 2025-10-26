#include "async_injection.hpp"
#include <thread>

bool ActionTrue()
{
        return true;
}

bool ActionFalse()
{
        return false;
}


int main()
{
        using namespace dsi;



        AsyncInjection* as_task = new AsyncInjection(ActionFalse, std::chrono::milliseconds(2000));
        std::this_thread::sleep_for(std::chrono::seconds(8));

}