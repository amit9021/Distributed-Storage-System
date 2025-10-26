#ifndef __NBD_PROXY__
#define __INIT

#include <string>
#include <cstring>
#include <iostream>
#include <unistd.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/nbd.h>
#include <netinet/in.h>
#include <assert.h>
#include <thread>
#include <signal.h>
#include "logger.hpp"

#include "framework_interfaces.hpp"

#ifdef WORDS_BIGENDIAN
u_int64_t ntohll(u_int64_t a)
{
        return a;
}
#else
u_int64_t ntohll(u_int64_t a)
{
        u_int32_t lo = a & 0xffffffff;
        u_int32_t hi = a >> 32U;
        lo = ntohl(lo);
        hi = ntohl(hi);
        return ((u_int64_t)lo) << 32U | hi;

}
#endif
#define htonll ntohll

namespace dsi
{

static int ReadAll(int fd, char* buf, size_t count)
{
        int bytes_read;

        while (count > 0)
        {
                bytes_read = read(fd, buf, count);
                assert(bytes_read > 0);
                buf += bytes_read;
                count -= bytes_read;
        }
        assert(count == 0);

        return 0;
}
static int WriteAll(int fd, char* buf, size_t count)
{

        int bytes_written;
        while (count > 0)
        {
                bytes_written = write(fd, buf, count);
                assert(bytes_written > 0);
                buf += bytes_written;
                count -= bytes_written;
        }
        assert(count == 0);

        return 0;
}


template <typename T>
class NBDData : public ITaskData<T>
{
public:
        NBDData(int socket_fd, int nbd_fd, std::mutex& mtx);
        NBDData(const NBDData& other);
        NBDData& operator=(const NBDData& other) = delete;
        ~NBDData();
        T GetKey() const;
        int GetNBDFD();
        int GetSockFD();
        size_t GetLen();
        size_t GetOffset();
        char* GetBuffer();
        struct nbd_reply& GetReply();
        std::mutex& GetMtx();
private:
        int m_nbd;
        int m_sockfd;
        size_t m_len;
        size_t m_from;
        T m_key;
        char* m_buffer;
        Logger* m_logger;
        struct nbd_reply m_reply;
        std::mutex& m_mtx;

};

template <typename T>
class NBDProxy : public IInputProxy<T>
{
public:
        NBDProxy(const std::string& path, size_t size);
        ~NBDProxy();
        dsi::ITaskData<T>* GetTaskData();
        int GetFD();
private:
        void SetupNBD();
        void InitNBD();
        int m_nbd;
        T m_key;
        ITaskData<T>* m_taskData;
        std::string m_path;
        Logger* m_logger;
        std::thread NBD_thread;
        std::mutex write_mtx;
        int m_fd[2];

};

template <typename T>
inline NBDProxy<T>::NBDProxy(const std::string& path, size_t size) : m_path(path)
{
        m_logger = Singleton<Logger>::GetInstance("./logs/log.txt");
        m_logger->Log(Logger::INFO, "nbd proxy ctor: path: " + m_path);
        SetupNBD();

        if (ioctl(m_nbd, NBD_SET_SIZE, size) == -1)
        {
                throw std::bad_alloc();
        }

        InitNBD();


}

template<typename T>
inline NBDProxy<T>::~NBDProxy()
{
        NBD_thread.join();
        close(m_nbd);
        close(m_fd[0]);
        close(m_fd[1]);
}

template <typename T>
inline dsi::ITaskData<T>* NBDProxy<T>::GetTaskData()
{
        m_taskData = new NBDData<T>(m_fd[0], m_nbd, write_mtx);

        return m_taskData;
}

template <typename T>
inline int NBDProxy<T>::GetFD()
{
        return m_fd[0];
}

template<typename T>
inline void NBDProxy<T>::SetupNBD()
{
        m_nbd = open(m_path.c_str(), O_RDWR);
        m_logger->Log(Logger::INFO, "nbd fd was open: " + std::to_string(m_nbd));
        if (-1 == m_nbd)
        {
                fprintf(stderr,
                        "Failed to open `%s': %s\n"
                        "Is kernel module `nbd' loaded and you have permissions "
                        "to access the device?\n", m_path.c_str(), strerror(errno));
                throw std::bad_alloc();
        }
        socketpair(AF_UNIX, SOCK_STREAM, 0, m_fd);
        if (ioctl(m_nbd, NBD_CLEAR_SOCK) == -1)
        {
                throw std::bad_alloc();
        }


}

template <typename T>
inline void NBDProxy<T>::InitNBD()
{
        int flags = 0;
#if defined NBD_SET_FLAGS
        flags = 0;
#endif
#if defined NBD_FLAG_SEND_TRIM
        flags |= NBD_FLAG_SEND_TRIM;
#endif
#if defined NBD_FLAG_SEND_FLUSH
        flags |= NBD_FLAG_SEND_FLUSH;
#endif

        if (ioctl(m_nbd, NBD_SET_FLAGS, flags) == -1)
        {
                throw std::bad_alloc();
        }
        if (ioctl(m_nbd, NBD_SET_SOCK, m_fd[1]) == -1)
        {
                throw std::bad_alloc();
        }

        NBD_thread = std::thread([this]
                {

                        sigset_t sigset;
                        if (sigfillset(&sigset) != 0 || sigprocmask(SIG_SETMASK, &sigset, NULL) != 0)
                        {
                                throw std::bad_alloc();
                        }

                        if (ioctl(m_nbd, NBD_DO_IT) == -1)
                        {
                                throw std::bad_alloc();
                        }

                        if (ioctl(m_nbd, NBD_CLEAR_QUE) == -1 || ioctl(m_nbd, NBD_CLEAR_SOCK) == -1)
                        {
                                throw std::bad_alloc();
                        }

                });

}

template <typename T>
inline NBDData<T>::NBDData(int socket_fd, int nbd_fd, std::mutex& mtx) : m_nbd(nbd_fd), m_sockfd(socket_fd), m_buffer(nullptr), m_mtx(mtx)
{

        m_logger = Singleton<Logger>::GetInstance("./logs/log.txt");
        ssize_t bytes_read;
        struct nbd_request request;


        m_reply.magic = htonl(NBD_REPLY_MAGIC);
        m_reply.error = htonl(0);



        if ((bytes_read = read(socket_fd, &request, sizeof(request))) > 0)
        {
                assert(bytes_read == sizeof(request));
                memcpy(m_reply.handle, request.handle, sizeof(m_reply.handle));
                m_reply.error = htonl(0);

                m_len = ntohl(request.len);
                m_from = ntohll(request.from);
                m_logger->Log(Logger::INFO, "request.magic: " + std::to_string(request.magic));
                m_logger->Log(Logger::INFO, "request.magic htonl: " + std::to_string(htonl(NBD_REQUEST_MAGIC)));
                std::cout << "KEY: " << ntohl(request.type) << std::endl;
                std::cout << request.magic << std::endl;
                std::cout << htonl(NBD_REQUEST_MAGIC) << std::endl;
                assert(request.magic == htonl(NBD_REQUEST_MAGIC));

                m_nbd_key = ntohl(request.type);
                m_logger->Log(Logger::INFO, "m_key from request: " + std::to_string(m_nbd_key));

                delete[] m_buffer;
                m_buffer = new char[m_len];



        }
}

template <typename T>
inline NBDData<T>::~NBDData()
{
        delete[] m_buffer;
        m_buffer = nullptr;
}

template <typename T>
inline T NBDData<T>::GetKey() const
{
        return m_nbd_key;
}

template <typename T>
inline int NBDData<T>::GetNBDFD()
{
        return m_nbd;
}

template <typename T>
inline int NBDData<T>::GetSockFD()
{
        return m_sockfd;
}

template <typename T>
inline size_t NBDData<T>::GetLen()
{
        return m_len;
}

template <typename T>
inline size_t NBDData<T>::GetOffset()
{
        return m_from;
}

template <typename T>
inline char* NBDData<T>::GetBuffer()
{
        return m_buffer;
}

template<typename T>
inline nbd_reply& NBDData<T>::GetReply()
{
        return m_reply;
}

template<typename T>
inline std::mutex& NBDData<T>::GetMtx()
{
        return m_mtx;
}


}; // namespace dsi
#endif
