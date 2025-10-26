#include "minion_server.hpp"

namespace dsi
{
template <typename KEY>
dsi::ICommand* MinionServerCommandCreator(dsi::ITaskData<KEY>* task)
{
        return new MinionServerCommand<KEY>(task);
}

}



int main(int argc, char const* argv[])
{
        using namespace dsi;
        std::map<std::pair<int, dsi::Reactor::Mode>, dsi::IInputProxy<std::string>*> callbackMap;
        std::map<std::string, std::function<dsi::ICommand* (dsi::ITaskData<std::string>*)>> creatorMap;
        struct addrinfo* servinfo;
        int minion_fd = 0;
        struct addrinfo* res;

        char* data = new char[290];
        memset(data, 0, 290);

        minion_fd = CreateUDPServer(argv[1], AF_INET, &res);

        MinionServerProxy<std::string>* server_proxy = new MinionServerProxy<std::string>(minion_fd, "Read", data);

        callbackMap.insert(std::make_pair(std::make_pair(minion_fd, Reactor::Mode::READ), server_proxy));
        creatorMap.insert(std::make_pair("Read", MinionServerCommandCreator<std::string>));

        Framework<std::string> frameWork("./", callbackMap, creatorMap);

        frameWork.Start();

        freeaddrinfo(servinfo);


        return 0;
}