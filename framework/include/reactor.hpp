
#ifndef __REACTOR_HPP__
#define __REACTOR_HPP__

#include <unordered_map> // std::unordered_map
#include <functional> // std::functional
#include <atomic> // std::atomic
#include <sys/select.h>

namespace dsi
{

class Reactor
{
        using Callback = std::function<void()>;
public:
        enum Mode
        {
                READ,
                WRITE,
                NUM_OF_MODES

        };
        Reactor();
        ~Reactor() noexcept = default;
        Reactor(const Reactor& other) = delete;
        Reactor& operator=(const Reactor& other) = delete;
        Reactor(Reactor&& other) = delete;
        Reactor& operator=(Reactor&& other) = delete;

        void Add(int fd, Mode mode, const Callback& callback);
        void Remove(int fd, Mode mode);
        void Run();
        void Stop();

private:
        struct PairHash
        {
                template <class T1, class T2>
                std::size_t operator()(const std::pair<T1, T2>& p) const
                {
                        auto hash1 = std::hash<T1>{}(p.first);
                        auto hash2 = std::hash<T2>{}(p.second);
                        return hash1 ^ hash2;
                }
        };
        std::unordered_map<std::pair<int, Mode>, Callback, struct PairHash> m_eventHandlers;
        std::atomic<bool> m_isRunning;
        fd_set fd_sets[2];
        int m_max_fd;
};// class Reactor

} // namespace dsi


#endif //__REACTOR_HPP__