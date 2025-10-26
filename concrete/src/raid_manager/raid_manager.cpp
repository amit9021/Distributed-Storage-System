#include "raid_manager.hpp"

namespace dsi
{

RaidManager::RaidManager(size_t minion_size, size_t n_of_minion)
	: m_minion_size(minion_size), m_num_of_minions(n_of_minion)
{}

void RaidManager::AddMinionProxy(MinionProxy* minion, size_t min_offset)
{
	size_t idx = min_offset / m_minion_size;

	m_minion_proxy_vector.insert(m_minion_proxy_vector.begin() + idx, minion);
}

std::vector<raid_devider_t> RaidManager::SendDevider(char* data)
{
	DataForTest l_dft;
	memcpy(&l_dft, data, sizeof(DataForTest));
	std::vector<raid_devider_t> dvider;

	size_t new_offset = l_dft.offset;
	size_t new_len = 0;

	for (size_t i = 0; l_dft.len > 0; ++i)
	{

		if (l_dft.len >= m_minion_size)
		{
			new_len = m_minion_size;
		}
		else
		{
			new_len = (l_dft.len) % (m_minion_size);
		}
		raid_devider_t new_dvider;
		new_dvider.proxy = m_minion_proxy_vector[i];
		new_dvider.dvider.first = new_offset - (i * m_minion_size);
		new_dvider.dvider.second = new_len;

		dvider.push_back(new_dvider);

		l_dft.len -= new_len;

		new_offset += (new_len);
	}

	return dvider;
}

} // namespace dsi