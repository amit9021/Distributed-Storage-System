#ifndef __MINION_PROXY_HPP__
#define __MINION_PROXY_HPP__



#define PACKET_SIZE 100
#include "udp.hpp"

namespace dsi
{

enum PacketStatus
{
        SEND,
        RECEIVED,
        STARTED,
        FINISHED
};
struct packet_t
{
        char handle[8];
        bool is_read;
        size_t uid;
        size_t offset;
        size_t len;
        size_t n_of_packets;
        size_t current_packet;
        int res_port;
};

struct minion_response_t
{
        size_t uid;
        size_t current_packet;
        PacketStatus status;
};

const size_t g_max_packet_size = 200;

class MinionProxy
{
public:
        MinionProxy(const std::string ip, const std::string minionPort, const std::string response_port);
        MinionProxy(const MinionProxy& other) = default;
        MinionProxy& operator=(const MinionProxy& other) = default;
        MinionProxy(MinionProxy&& other) noexcept = delete;
        MinionProxy& operator=(MinionProxy&& other) noexcept = delete;
        ~MinionProxy();

        void SendRead(size_t offset, size_t len, char* handle);
        void SendWrite(const char* buffer, size_t offset, size_t len, const char* handle);

private:
        struct addrinfo* m_servinfo;
        int m_socket;
        std::string m_response_port;
}; // Class MinionProxy

} // namespace dsi

#endif //__MINION_PROXY_HPP__