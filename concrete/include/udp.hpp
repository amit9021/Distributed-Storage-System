#ifndef __UDP_HPP__
#define __UDP_HPP__


#include <signal.h> /* SIGINIT Handler */
#include <stdio.h> /* I/O */
#include <sys/socket.h> /* sockets */
#include <sys/types.h> /* ssize_t */
#include <netdb.h> /* net functions */
#include <string.h> /* memset */
#include <netinet/in.h>/* net functions */
#include <arpa/inet.h>/* net functions */
#include <errno.h> /* errno messages */
#include <unistd.h> /* read */
#include <stdlib.h> /* size_t */
#include <string>   /* string */
#include <cstring> /* std::memcpy */
#include <mutex>    /* mutex */


int CreateSocket(const char* ip, const char* port, int family_prtcl, int sock_type, addrinfo** res_params);

int ConnectUDPServer(const char* ip, const char* port, int family_prtcl, addrinfo** res_params);

int CreateUDPServer(const char* port, int family_prtcl, addrinfo** res_params);


#endif
