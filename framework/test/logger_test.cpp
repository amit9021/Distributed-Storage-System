#define __INIT
#include <logger.hpp>

int main()
{
        using namespace dsi;
        Logger* logger = Singleton<Logger>::GetInstance("aaa.txt");

        logger->SetLoggerLevel(Logger::ERROR);

        for (size_t i = 0; i < 100; ++i)
        {

                logger->Log(Logger::INFO, "this is test");

                logger->Log(Logger::DEBUG, "this is Debug");

                logger->Log(Logger::ERROR, "this is error");

                logger->Log(Logger::Level(20), "this is error");

        }
}