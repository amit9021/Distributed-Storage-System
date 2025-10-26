#include <iostream>

#include "minion_proxy.hpp"
#include "response_manager.hpp"
#include "async_injection.hpp"
#include "singelton.hpp"



std::mutex uid_mutex;
static size_t uid = 1;



dsi::MinionProxy::MinionProxy(const std::string ip, const std::string minionPort, const std::string response_port) : m_response_port(response_port)
{
        m_socket = ConnectUDPServer(ip.c_str(), minionPort.c_str(), AF_INET, &m_servinfo);

        if (-1 == m_socket)
        {
                throw std::runtime_error("Could not create Socket\n");
        }
}
dsi::MinionProxy::~MinionProxy()
{
        freeaddrinfo(m_servinfo);
        close(m_socket);
}

void dsi::MinionProxy::SendRead(size_t offset, size_t len, char* handle)

{
        packet_t packet_struct;

        std::memcpy(packet_struct.handle, handle, 8);
        packet_struct.n_of_packets = 1;
        packet_struct.current_packet = 1;
        packet_struct.is_read = true;
        packet_struct.len = len;
        packet_struct.offset = offset;
        packet_struct.res_port = atoi(m_response_port.c_str());

        {
                std::lock_guard<std::mutex> lock(uid_mutex);
                packet_struct.uid = uid;
                ++uid;
        }

        send(m_socket, &packet_struct, sizeof(packet_t), 0);

}



void dsi::MinionProxy::SendWrite(const char* buffer, size_t offset, size_t len, const char* handle)
{
        size_t n_packet_slice = 0;
        if (len % (g_max_packet_size - sizeof(packet_t)) > 0)
        {
                n_packet_slice = len / (g_max_packet_size - sizeof(packet_t)) + 1;
        }
        else
        {
                n_packet_slice = len / (g_max_packet_size - sizeof(packet_t));
        }


        packet_t packet_struct;
        packet_struct.res_port = atoi(m_response_port.c_str());
        packet_struct.n_of_packets = n_packet_slice;

        memcpy(packet_struct.handle, handle, 8);
        packet_struct.offset = offset;
        packet_struct.is_read = false;
        char* wrapper_buffer = new char[g_max_packet_size];

        for (size_t i = 1; i <= n_packet_slice; ++i)
        {
                packet_struct.current_packet = i;
                if (len >= (g_max_packet_size - sizeof(packet_t)))
                {
                        len -= (g_max_packet_size - sizeof(packet_t));
                        packet_struct.len = (g_max_packet_size - sizeof(packet_t));
                }
                else
                {
                        packet_struct.len = len;
                }



                { // scope for mutex
                        std::lock_guard<std::mutex> lock(uid_mutex);
                        packet_struct.uid = uid;
                        ++uid;
                }

                memset(wrapper_buffer, 0, g_max_packet_size);
                memcpy(wrapper_buffer, &packet_struct, sizeof(packet_t));
                memcpy(wrapper_buffer + sizeof(packet_t), buffer, packet_struct.len);

                dsi::ResponseManagerProxy<std::string>* rm = Singleton<ResponseManagerProxy<std::string>>::GetInstance(m_socket, "Response");
                std::cout << "min proxy first: " << rm << std::endl;
                rm->AddPacket(packet_struct.uid, wrapper_buffer);

                send(m_socket, wrapper_buffer, sizeof(packet_t) + packet_struct.len, 0);

                dsi::AsyncInjection* inj1 = new dsi::AsyncInjection([packet_struct, this]()
                        {
                                dsi::ResponseManagerProxy<std::string>* rm = Singleton<ResponseManagerProxy<std::string>>::GetInstance(m_socket, "Response");
                                std::cout << "min proxy secound: " << rm << std::endl;
                                std::cout << "async uid = " << packet_struct.uid << std::endl;
                                std::cout << "minion proxy get status: " << rm->GetStatus(packet_struct.uid) << std::endl;
                                if (PacketStatus::FINISHED == rm->GetStatus(packet_struct.uid))
                                {
                                        rm->RemovePacket(packet_struct.uid);
                                        return true;
                                }
                                send(m_socket, rm->GetDataByUID(packet_struct.uid), sizeof(packet_t) + packet_struct.len, 0);
                                return false;

                        }, std::chrono::milliseconds(5000));
                packet_struct.offset += packet_struct.len;
                buffer += packet_struct.len;
        }


}

