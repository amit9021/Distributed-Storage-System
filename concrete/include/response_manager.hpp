#ifndef __RESPONSE_MANAGER__
#define __RESPONSE_MANAGER__

#define __INIT
#include "minion_proxy.hpp"
#include <unordered_map>
#include <iostream>
#include "singelton.hpp"
#include "framework_interfaces.hpp"
#include "udp.hpp"

namespace dsi
{


template <class KEY>
class ResponseManagerProxy : public IInputProxy<KEY>
{
public:
        ResponseManagerProxy(const ResponseManagerProxy& other) = delete;
        ResponseManagerProxy& operator=(const ResponseManagerProxy& other) = delete;
        ResponseManagerProxy(ResponseManagerProxy&& other) noexcept = delete;
        ResponseManagerProxy& operator=(ResponseManagerProxy&& other) noexcept = delete;


        ITaskData<KEY>* GetTaskData();

        void AddPacket(size_t uid, char* data);
        void UpdatePacket(size_t uid, PacketStatus status);
        void RemovePacket(size_t uid);
        PacketStatus GetStatus(size_t uid);
        char* GetDataByUID(size_t uid);
private:
        ResponseManagerProxy(int fd, KEY key);
        int m_fd;
        friend Singleton<ResponseManagerProxy<KEY>>;
        std::unordered_map<size_t, std::pair<char*, PacketStatus>> m_packets;
        KEY m_key;

};

template <class KEY>
class ResponseManagerData : public ITaskData<KEY>
{
public:
        ResponseManagerData(int fd, KEY key);
        ResponseManagerData(const ResponseManagerData& other) = delete;
        ResponseManagerData& operator=(const ResponseManagerData& other) = delete;
        ResponseManagerData(ResponseManagerData&& other) noexcept = delete;
        ResponseManagerData& operator=(ResponseManagerData&& other) noexcept = delete;

        KEY GetKey() const;
        int GetFD() const;
        const char* GetBuffer();
private:
        int m_fd;
        KEY m_key;
        char m_data[g_max_packet_size];

};

template <typename KEY>
class ResponseCommand : public dsi::ICommand
{
public:
        ResponseCommand(dsi::ITaskData<KEY>* task);
        void Run();
private:
        dsi::ITaskData<KEY>* m_task;
};

template <typename KEY>
ITaskData<KEY>* ResponseManagerProxy<KEY>::GetTaskData()
{
        return dynamic_cast<ITaskData<KEY>*>(new ResponseManagerData<KEY>(m_fd, m_key));
}

template <typename KEY>
void ResponseManagerProxy<KEY>::AddPacket(size_t uid, char* data)
{
        char* new_data = new char[g_max_packet_size];
        std::memset(new_data, 0, g_max_packet_size);
        std::memcpy(new_data, data, g_max_packet_size);

        m_packets[uid] = std::make_pair(new_data, PacketStatus::SEND);
}
template <typename KEY>
void ResponseManagerProxy<KEY>::RemovePacket(size_t uid)
{
        delete[] m_packets[uid].first;
        m_packets[uid].first = nullptr;
        m_packets.erase(uid);
}
template <typename KEY>
void ResponseManagerProxy<KEY>::UpdatePacket(size_t uid, PacketStatus newStatus)
{
        m_packets[uid].second = newStatus;
}

template <typename KEY>
inline PacketStatus ResponseManagerProxy<KEY>::GetStatus(size_t uid)
{
        return m_packets[uid].second;
}

template <typename KEY>
char* ResponseManagerProxy<KEY>::GetDataByUID(size_t uid)
{
        return m_packets[uid].first;
}


template <typename KEY>
inline ResponseManagerProxy<KEY>::ResponseManagerProxy(int fd, KEY key) : m_fd(fd), m_key(key)
{}

template <typename KEY>
KEY dsi::ResponseManagerData<KEY>::GetKey() const
{
        return m_key;
}
template <typename KEY>
inline int ResponseManagerData<KEY>::GetFD() const
{
        return m_fd;
}
template <typename KEY>
inline const char* ResponseManagerData<KEY>::GetBuffer()
{
        return m_data;
}
template <typename KEY>
dsi::ResponseManagerData<KEY>::ResponseManagerData(int fd, KEY key) : m_fd(fd), m_key(key)
{
        if (0 > read(m_fd, m_data, g_max_packet_size))
        {
                throw std::runtime_error("couldn't read data at ResponseManagerData\n");
        }
}

template <typename KEY>
inline ResponseCommand<KEY>::ResponseCommand(dsi::ITaskData<KEY>* task) : m_task(task)
{

}
template <typename KEY>
inline void ResponseCommand<KEY>::Run()
{
        ResponseManagerData<KEY>* task = dynamic_cast<ResponseManagerData<KEY>*>(m_task);
        dsi::ResponseManagerProxy<KEY>* rm = dsi::Singleton<ResponseManagerProxy<KEY>>::GetInstance(task->GetFD(), task->GetKey());
        std::cout << "command addr: " << rm << std::endl;
        minion_response_t response;
        memcpy(&response, task->GetBuffer(), sizeof(minion_response_t));

        std::cout << "Packet Uid: " << response.uid << std::endl;
        std::cout << "Packet Status: " << response.status << std::endl;
        std::cout.flush();

        rm->UpdatePacket(response.uid, response.status);


}



}



#endif