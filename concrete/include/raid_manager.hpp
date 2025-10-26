#include "minion_proxy.hpp"
#include "vector"


namespace dsi
{

struct DataForTest
{
        size_t offset;
        size_t len;
};

struct raid_devider_t
{
        MinionProxy* proxy;
        std::pair<size_t, size_t> dvider;
        raid_devider_t() = default;
};
class RaidManager
{



public:
        RaidManager(size_t minion_size, size_t n_of_minion);
        RaidManager(const RaidManager& other) = default;
        RaidManager& operator=(const RaidManager& other) = default;
        RaidManager(RaidManager&& other) noexcept = delete;
        RaidManager& operator=(RaidManager&& other) noexcept = delete;
        ~RaidManager() = default;

        void AddMinionProxy(MinionProxy* minion, size_t min_offset);

        std::vector<struct raid_devider_t> SendDevider(char* data);

private:


        std::vector<MinionProxy*> m_minion_proxy_vector;
        size_t m_minion_size;
        size_t m_num_of_minions;


};
}