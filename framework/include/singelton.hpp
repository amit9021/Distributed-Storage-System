
#ifndef __SINGLETON_HPP__
#define __SINGLETON_HPP__

#include <cstdlib>
#include <mutex>    // std::mutex
#include <atomic>

namespace dsi
{

template <typename T>
class Singleton
{
public:
        Singleton() = delete;
        ~Singleton() = delete;
        Singleton(const Singleton& other) = delete;
        Singleton& operator=(const Singleton& other) = delete;
        Singleton(Singleton&& other) noexcept = delete;
        Singleton& operator=(Singleton&& other) noexcept = delete;

        template <typename... ARGS>
        static T* GetInstance(ARGS...);

private:
        static std::atomic<T*> m_instance;
        static std::mutex m_mutex;

}; // Class Singleton


template <typename T>
std::mutex Singleton<T>::m_mutex;
template <typename T>
std::atomic<T*> Singleton<T>::m_instance(nullptr);

#ifdef __INIT
template <typename T>
template <typename... ARGS>
T* Singleton<T>::GetInstance(ARGS... args)
{
        T* tmp = m_instance.load(std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_acquire);
        if (tmp == nullptr)
        {
                std::lock_guard<std::mutex> lock(m_mutex);
                tmp = m_instance.load(std::memory_order_relaxed);
                if (tmp == nullptr)
                {
                        tmp = new T(std::forward<ARGS>(args)...);
                        std::atomic_thread_fence(std::memory_order_release);
                        m_instance.store(tmp, std::memory_order_relaxed);
                        std::atexit([] {delete m_instance;});
                }
        }
        return tmp;
}
#endif //__INIT

} // End of namespace dsi
#endif //__SINGLETON_HPP__