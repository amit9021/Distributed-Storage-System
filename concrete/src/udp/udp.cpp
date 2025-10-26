
#include "udp.hpp"



static int CreateServer(const char* port, int family_prtcl, int sock_type, struct addrinfo** res_params)
{
        int fd = 0;

        fd = CreateSocket(NULL, port, family_prtcl, sock_type, res_params);

        if (-1 == fd)
        {
                return -1;
        }

        if (-1 == bind(fd, (*res_params)->ai_addr, (*res_params)->ai_addrlen))
        {
                return -1;
                close(fd);
        }

        return fd;
}

int CreateSocket(const char* ip, const char* port, int family_prtcl, int sock_type, struct addrinfo** res_params)
{
        int fd = 0;
        struct addrinfo socket_params;

        memset(&socket_params, 0, sizeof(struct addrinfo));
        socket_params.ai_family = family_prtcl;
        socket_params.ai_socktype = sock_type;
        socket_params.ai_flags = AI_PASSIVE;

        if (0 != getaddrinfo(ip, port, &socket_params, res_params))
        {
                perror("getaddrinfo");
                return -1;
        }

        fd = socket((*res_params)->ai_family, (*res_params)->ai_socktype, (*res_params)->ai_protocol);

        return fd;
}

int CreateUDPServer(const char* port, int family_prtcl, struct addrinfo** res_params)
{
        return CreateServer(port, family_prtcl, SOCK_DGRAM, res_params);
}


int ConnectUDPServer(const char* ip, const char* port, int family_prtcl, struct addrinfo** res_params)
{
        int fd = 0;

        fd = CreateSocket(ip, port, family_prtcl, SOCK_DGRAM, res_params);

        if (-1 == fd)
        {
                return -1;
        }

        if (-1 == connect(fd, (*res_params)->ai_addr, (*res_params)->ai_addrlen))
        {
                close(fd);
                return -1;
        }

        return fd;
}
