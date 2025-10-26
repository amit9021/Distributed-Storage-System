
#ifndef __PUBLISHER_HPP__
#define __PUBLISHER_HPP__

#include <vector>       // std::vector
#include <functional>   // std::functional
#include <algorithm>
#include <mutex>


namespace dsi
{

template <typename NOTIFICATION>
class ISubscriber;

template <typename NOTIFICATION>
class Publisher
{
public:
        explicit Publisher() = default;
        ~Publisher();

        void Subscribe(ISubscriber<NOTIFICATION>* subscriber);
        void Unsubscribe(ISubscriber<NOTIFICATION>* subscriber);
        void Notify(const NOTIFICATION& notification);


        Publisher(const Publisher& other) = delete;
        Publisher& operator=(const Publisher& other) = delete;
        Publisher(Publisher&& other) = delete;
        Publisher& operator=(Publisher&& other) = delete;

private:
        std::vector<ISubscriber<NOTIFICATION>*> m_subscribers;
        std::mutex write_lock_mutex;
}; // Class Publisher

template <typename NOTIFICATION>
class ISubscriber
{
public:

        explicit ISubscriber(Publisher<NOTIFICATION>* publisher = NULL);
        virtual ~ISubscriber() = 0;
        virtual void OnDeathFunction();

private:
        friend class Publisher<NOTIFICATION>;
        Publisher<NOTIFICATION>* m_publisher;
        void OnPublisherDeath();
        virtual void Update(const NOTIFICATION& notification) = 0;

}; // Class ISubscriber

template <typename NOTIFICATION> inline Publisher<NOTIFICATION>::~Publisher()
{
        for (ISubscriber<NOTIFICATION>* sub : m_subscribers)
        {
                sub->OnPublisherDeath();
        }
}

template <typename NOTIFICATION>
inline void
Publisher<NOTIFICATION>::Subscribe(ISubscriber<NOTIFICATION>* subscriber)
{
        m_subscribers.push_back(subscriber);
}

template <typename NOTIFICATION>
inline void Publisher<NOTIFICATION>::Unsubscribe(ISubscriber<NOTIFICATION>* to_remove)
{
        std::lock_guard<std::mutex> lock(write_lock_mutex);
        auto it = std::find(m_subscribers.begin(), m_subscribers.end(), to_remove);
        if (it != m_subscribers.end())
        {
                m_subscribers.erase(it);
        }
}

template<typename NOTIFICATION>
inline void Publisher<NOTIFICATION>::Notify(const NOTIFICATION& notification)
{
        std::lock_guard<std::mutex> lock(write_lock_mutex);

        for (ISubscriber<NOTIFICATION>* sub : m_subscribers)
        {
                sub->Update(notification);
        }
}

template<typename NOTIFICATION>
inline ISubscriber<NOTIFICATION>::ISubscriber(Publisher<NOTIFICATION>* publisher) : m_publisher(publisher) {}

template <typename NOTIFICATION>
inline ISubscriber<NOTIFICATION>::~ISubscriber()
{
        OnDeathFunction();
        if (m_publisher)
        {

                m_publisher->Unsubscribe(this);
        }
}

template <typename NOTIFICATION>
void ISubscriber<NOTIFICATION>::OnDeathFunction() {}

template <typename NOTIFICATION>
void ISubscriber<NOTIFICATION>::OnPublisherDeath()
{
        m_publisher = NULL;
        OnDeathFunction();

}

} // end of namespace dsi

#endif // __PUBLISHER_HPP__