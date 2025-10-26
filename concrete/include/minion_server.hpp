#ifndef __MINION_SERVER__
#define __MINION_SERVER__

#include <stdlib.h>
#include "minion_proxy.hpp"
#include "response_manager.hpp"
#include "framework.hpp"
#include "framework_interfaces.hpp"

namespace dsi
{


template <typename KEY>
class MinionServerProxy : public IInputProxy<KEY>
{
public:
        MinionServerProxy(const MinionServerProxy& other) = delete;
        MinionServerProxy& operator=(const MinionServerProxy& other) = delete;
        MinionServerProxy(MinionServerProxy&& other) noexcept = delete;
        MinionServerProxy& operator=(MinionServerProxy&& other) noexcept = delete;


        MinionServerProxy(int fd, KEY key, char* MinionBuffer);
        ITaskData<KEY>* GetTaskData();

private:
        int m_fd;
        KEY m_key;
        char* m_MinionBuffer;


};

template <class KEY>
class MinionServerData : public ITaskData<KEY>
{
public:
        MinionServerData(int fd, KEY key, char* MinionBuffer);
        MinionServerData(const MinionServerData& other) = delete;
        MinionServerData& operator=(const MinionServerData& other) = delete;
        MinionServerData(MinionServerData&& other) noexcept = delete;
        MinionServerData& operator=(MinionServerData&& other) noexcept = delete;

        KEY GetKey() const override;
        int GetFD() const;
        const char* GetSenderIp();
        const char* GetBuffer();
        char* GetMinionPtr();
private:
        int m_fd;
        KEY m_key;
        char m_sender_ip[INET_ADDRSTRLEN];
        char m_data[50000];
        char* m_MinionBuffer;



};


template <typename KEY>
class MinionServerCommand : public dsi::ICommand
{
public:
        MinionServerCommand(dsi::ITaskData<KEY>* task);
        void Run();
private:
        dsi::ITaskData<KEY>* m_task;
};

template<typename KEY>
inline MinionServerProxy<KEY>::MinionServerProxy(int fd, KEY key, char* MinionBuffer) : m_fd(fd), m_key(key), m_MinionBuffer(MinionBuffer)
{}

template <typename KEY>
ITaskData<KEY>* MinionServerProxy<KEY>::GetTaskData()
{
        return dynamic_cast<ITaskData<KEY>*>(new MinionServerData<KEY>(m_fd, m_key, m_MinionBuffer));
}


template <typename KEY>
dsi::MinionServerData<KEY>::MinionServerData(int fd, KEY key, char* MinionBuffer) : m_fd(fd), m_key(key), m_MinionBuffer(MinionBuffer)
{
        struct sockaddr_in their_addr;
        socklen_t addr_len;
        memset(m_data, 0, 50000);
        if (0 > recvfrom(m_fd, m_data, 50000, 0, (struct sockaddr*)&their_addr, &addr_len))
        {
                throw std::runtime_error("Couldnt read data at ResponseManagerData\n");
        }

        packet_t msg;
        memcpy(&msg, m_data, sizeof(packet_t));
        printf("curr pack: %ld\n", msg.current_packet);
        printf("num of pack: %ld\n", msg.n_of_packets);
        printf("len: %ld\n", msg.len);
        printf("offset: %ld\n", msg.offset);
        printf("uid: %ld\n", msg.uid);
        printf("Response port: %d\n", msg.res_port);
        printf("listener: packet contains \"%s\"\n", m_data + sizeof(packet_t));


        strcpy(m_sender_ip, inet_ntoa(their_addr.sin_addr));

        printf("Sender's IP: %s\n", m_sender_ip);
}

template <typename KEY>
KEY dsi::MinionServerData<KEY>::GetKey() const
{
        return m_key;
}
template <typename KEY>
inline int MinionServerData<KEY>::GetFD() const
{
        return m_fd;
}
template<class KEY>
inline const char* MinionServerData<KEY>::GetSenderIp()
{
        return m_sender_ip;
}
template <typename KEY>
inline const char* MinionServerData<KEY>::GetBuffer()
{
        return m_data;
}

template <class KEY>
inline char* MinionServerData<KEY>::GetMinionPtr()
{
        return m_MinionBuffer;
}

template <typename KEY>
inline MinionServerCommand<KEY>::MinionServerCommand(dsi::ITaskData<KEY>* task) : m_task(task)
{

}
template <typename KEY>
inline void MinionServerCommand<KEY>::Run()
{
        MinionServerData<KEY>* task = dynamic_cast<MinionServerData<KEY>*>(m_task);

        packet_t msg;
        memcpy(&msg, task->GetBuffer(), sizeof(packet_t));

        if (!msg.is_read)
        {
                memcpy(task->GetMinionPtr() + msg.offset, task->GetBuffer() + sizeof(packet_t), msg.len);

        }

        minion_response_t response;

        response.current_packet = msg.current_packet;
        response.uid = msg.uid;
        response.status = dsi::PacketStatus::FINISHED;

        std::cout << "writed to minion: " << task->GetMinionPtr() << std::endl;

        char port[6] = { 0 };
        sprintf(port, "%d", msg.res_port);
        struct addrinfo* res;
        int response_fd = ConnectUDPServer(task->GetSenderIp(), port, AF_INET, &res);
        send(response_fd, &response, sizeof(minion_response_t), 0);
}
}

#endif


