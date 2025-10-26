
#ifndef __DLL_LOADER_HPP__
#define __DLL_LOADER_HPP__

#include "publisher.hpp"

namespace dsi
{

class DllLoader : public ISubscriber<std::string>
{
public:
        DllLoader() = default;
        ~DllLoader() noexcept;
        void Update(const std::string& path) override;
        void OnDeathFunction() override;

private:
        std::vector<void*> m_open_dll;
        bool IsValidFileExtention(std::string path);
}; //class DllLoader
}; //namespace dsi


#endif // __DLL_LOADER_HPP__