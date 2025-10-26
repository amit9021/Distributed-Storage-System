// #include "response_manager.hpp"

// namespace dsi
// {

// void ResponseManagerData::AddPacket(size_t uid, char* data)
// {
//         char* new_data = new char[g_max_packet_size];
//         std::memset(new_data, 0, g_max_packet_size);
//         std::memcpy(new_data, data, g_max_packet_size);

//         m_packets[uid] = std::make_pair(new_data, PacketStatus::SEND);
// }

// void ResponseManagerData::UpdatePacket(size_t uid, PacketStatus status)
// {
//         m_packets[uid].second = status;
// }

// void ResponseManagerData::RemovePacket(size_t uid)
// {
//         m_packets.erase(uid);
// }

// ResponseManagerData::PacketStatus ResponseManagerData::GetStatus(size_t uid)
// {
//         return m_packets[uid].second;
// }

// char* ResponseManagerData::GetDataByUID(size_t uid)
// {
//         return m_packets[uid].first;
// }


// ResponseManagerData::ResponseManagerData(const std::string port)
// {
//         struct addrinfo* res;

//         m_fd = CreateUDPServer(port.c_str(), AF_INET, &res);
//         if (-1 == m_fd)
//         {
//                 throw std::runtime_error("Could not create response Server\n");
//         }

// }

// }