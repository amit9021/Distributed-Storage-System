#include "dir_monitor.hpp"
#include "dll_loader.hpp"
#include <iostream>
#include <string>


int main()
{
        using namespace dsi;
        std::string input;
        DirMonitor dm("./git/projects/final_project/framework/plugin");
        while (input != "quit")
        {
                std::cin >> input;
        }
        // std::this_thread::sleep_for(std::chrono::seconds(10));

        // std::cout << "check" << std::endl;
        //dm.RunMonitor();

}