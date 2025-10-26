#include "dll_loader.hpp"
#include <iostream>
#include <dlfcn.h>



dsi::DllLoader::~DllLoader() noexcept
{

}

void dsi::DllLoader::Update(const std::string& path)
{
        std::cout << "Loading... " << path.substr(path.find_last_of("/") + 1) << std::endl;
        void* handler = NULL;

        if (IsValidFileExtention(path))
        {

                handler = dlopen(path.c_str(), RTLD_NOW);
                if (handler == NULL || m_open_dll.end() != std::find(m_open_dll.begin(), m_open_dll.end(), handler))
                {
                        std::cout << "cannot Load ..." << std::endl;
                        return;
                }
                m_open_dll.push_back(handler);
        }


}

void dsi::DllLoader::OnDeathFunction()
{
        for (void* handler : m_open_dll)
        {
                dlclose(handler);
        }
}

bool dsi::DllLoader::IsValidFileExtention(std::string path)
{
        std::string extension = path.substr(path.find_last_of(".") + 1);
        return extension == "so";
}


