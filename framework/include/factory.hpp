
#ifndef __FACTORY_HPP__
#define __FACTORY_HPP__

#include <functional>   // std::function
#include <memory>       // std::shared_ptr
#include <unordered_map>//
#include <stdexcept> 
#include <singelton.hpp>

namespace dsi
{

template <typename KEY, typename IBASE, typename... ARGS>
class Factory
{
        using CreateFunc = std::function<IBASE* (ARGS...)>;
public:
        Factory() = default;
        ~Factory() = default;


        void Add(KEY key, std::function<IBASE* (ARGS...)> CreateFunction);
        std::shared_ptr<IBASE> Create(KEY key, ARGS... args);

private:
        std::unordered_map < KEY, CreateFunc > m_creator_map;
        friend Singleton<Factory>;

}; // Class Factory



template<typename KEY, typename IBASE, typename ...ARGS>
inline void Factory<KEY, IBASE, ARGS...>::Add(KEY key, std::function<IBASE* (ARGS...)> CreateFunction)
{

        m_creator_map[key] = CreateFunction;
}


template<typename KEY, typename IBASE, typename ...ARGS>
inline std::shared_ptr<IBASE> Factory<KEY, IBASE, ARGS...>::Create(KEY key, ARGS... args)
{

        if (m_creator_map.find(key) == m_creator_map.end())
        {
                throw std::runtime_error("Constructor for key not found.");
        }
        return std::shared_ptr<IBASE>(m_creator_map[key](std::forward<ARGS>(args)...));
}



} // End of namespace dsi

#endif // __FACTORY_HPP__