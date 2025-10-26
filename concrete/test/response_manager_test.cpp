#include "framework.hpp"
#include "framework_interfaces.hpp"
#include <iostream>
#include <map>
#include <unistd.h>
#include <cstring>
#include "response_manager.hpp"
#include "minion_proxy.hpp"
#include <thread>

namespace dsi
{
template <typename KEY>
dsi::ICommand* ResponseCommandCreator(dsi::ITaskData<KEY>* task)
{
        return new ResponseCommand<KEY>(task);
}

}

int main()
{
        using namespace dsi;
        std::map<std::pair<int, dsi::Reactor::Mode>, dsi::IInputProxy<std::string>*> callbackMap;
        std::map<std::string, std::function<dsi::ICommand* (dsi::ITaskData<std::string>*)>> creatorMap;
        struct addrinfo* servinfo;

        int response_fd = CreateUDPServer("3001", AF_INET, &servinfo);
        dsi::ResponseManagerProxy<std::string>* rm = dsi::Singleton<ResponseManagerProxy<std::string>>::GetInstance(response_fd, "Response");

        std::thread thread([]() {
                dsi::MinionProxy p1("10.10.1.233", "3000", "3001");
                std::string str = " simply dummy text of the printing and typesetting industry. Lorem Ipsum has been the industry's standard dummy text ever since the 1500s, when an unknown printer took a galley of type and scrambled it to make a type specimen book. It has survived not only five centuries, but also the leap into electronic typesetting, remaining essentially unchanged. It was popularised in the 1960s with the release of Letraset sheets containing Lorem Ipsum passages, and more recently with desktop publishing software like Aldus PageMaker including versions of Lorem Ipsum.";
                p1.SendWrite(str.c_str(), 0, str.length(), str.c_str());

                while (1);
                });

        std::cout << "rm main addr: " << rm << std::endl;

        callbackMap.insert(std::make_pair(std::make_pair(response_fd, Reactor::Mode::READ), rm));
        creatorMap.insert(std::make_pair("Response", ResponseCommandCreator<std::string>));

        Framework<std::string> frameWork("./git/projects/Distributed Storage System/framework/plugin", callbackMap, creatorMap);

        frameWork.Start();

        freeaddrinfo(servinfo);
        thread.join();

        return 0;
}