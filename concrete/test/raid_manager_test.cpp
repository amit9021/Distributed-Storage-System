#include "framework.hpp"
#include "framework_interfaces.hpp"
#include <iostream>
#include <map>
#include <unistd.h>
#include <cstring>
#include "response_manager.hpp"
#include "minion_proxy.hpp"
#include <thread>
#include "raid_manager.hpp"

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

        int response_fd = CreateUDPServer("3002", AF_INET, &servinfo);
        dsi::ResponseManagerProxy<std::string>* rm = dsi::Singleton<ResponseManagerProxy<std::string>>::GetInstance(response_fd, "Response");
        MinionProxy* p1 = new MinionProxy("10.1.0.124", "3001", "3002");
        MinionProxy* p2 = new MinionProxy("10.10.1.233", "3001", "3002");
        RaidManager raid(290, 1);
        raid.AddMinionProxy(p1, 0);
        raid.AddMinionProxy(p2, 290);

        std::thread thread([p1, p2, &raid]() {


                DataForTest dft = { 0 };
                dft.offset = 0;
                dft.len = 561;
                std::string str = " simply dummy text of the printing and typesetting industry. Lorem Ipsum has been the industry's standard dummy text ever since the 1500s, when an unknown printer took a galley of type and scrambled it to make a type specimen book. It has survived not only five centuries, but also the leap into electronic typesetting, remaining essentially unchanged. It was popularised in the 1960s with the release of Letraset sheets containing Lorem Ipsum passages, and more recently with desktop publishing software like Aldus PageMaker including versions of Lorem Ipsum.";

                std::vector<raid_devider_t> res;
                res = raid.SendDevider((char*)&dft);


                res[0].proxy->SendWrite(str.c_str(), res[0].dvider.first, res[0].dvider.second, str.c_str());
                res[1].proxy->SendWrite(str.c_str() + res[0].dvider.second, res[1].dvider.first, res[1].dvider.second, str.c_str());



                });

        std::cout << "rm main addr: " << rm << std::endl;

        callbackMap.insert(std::make_pair(std::make_pair(response_fd, Reactor::Mode::READ), rm));
        creatorMap.insert(std::make_pair("Response", ResponseCommandCreator<std::string>));

        Framework<std::string> frameWork("./git/projects/final_project/framework/plugin", callbackMap, creatorMap);

        frameWork.Start();

        freeaddrinfo(servinfo);
        thread.join();

        return 0;
}