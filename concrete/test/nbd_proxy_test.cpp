#include "framework.hpp"
#include "framework_interfaces.hpp"
#include "nbd_proxy.hpp"
#include <cstring>
#include <iostream>
#include <map>
#include <unistd.h>

namespace dsi
{

char* data = new char[134217728];

template <class KEY> class NBDReadCommand : public ICommand
{
public:
	NBDReadCommand(ITaskData<KEY>* task) : m_task(task) {}
	void Run() override
	{
		NBDData<KEY>* task = dynamic_cast<NBDData<KEY> *>(m_task);
		char* buffer = task->GetBuffer();
		memcpy(buffer, (char*)data + task->GetOffset(), task->GetLen());
		// std::cout << buffer << std::endl;
		auto* logger = Singleton<Logger>::GetInstance("./logs/log.txt");
		logger->Log(Logger::INFO,
			std::string("Read command called with buffer ") + data);
		std::lock_guard<std::mutex> lock(task->GetMtx());
		struct nbd_reply reply = task->GetReply();
		WriteAll(task->GetSockFD(), (char*)&reply, sizeof(struct nbd_reply));
		WriteAll(task->GetSockFD(), buffer, task->GetLen());
	}

private:
	ITaskData<KEY>* m_task;
};

template <class KEY> class NBDWriteCommand : public ICommand
{
public:
	NBDWriteCommand(ITaskData<KEY>* task) : m_task(task) {}
	void Run() override
	{

		NBDData<KEY>* task = dynamic_cast<NBDData<KEY> *>(m_task);
		char* buffer = task->GetBuffer();
		{
			std::lock_guard<std::mutex> lock(task->GetMtx());

			ReadAll(task->GetSockFD(), buffer, task->GetLen());
		}
		memcpy((char*)data + task->GetOffset(), buffer, task->GetLen());
		// std::cout << (char*)data + task->GetOffset() << std::endl;
		auto* logger = Singleton<Logger>::GetInstance("./logs/log.txt");
		logger->Log(Logger::INFO,
			std::string("Write command called with buffer ") + data);
		std::lock_guard<std::mutex> lock(task->GetMtx());
		struct nbd_reply reply = task->GetReply();
		WriteAll(task->GetSockFD(), (char*)&reply, sizeof(struct nbd_reply));
	}

private:
	ITaskData<KEY>* m_task;
};
template <class KEY> class NBDFlushCommand : public ICommand
{
public:
	NBDFlushCommand(ITaskData<KEY>* task) : m_task(task) {}
	void Run() override
	{

		NBDData<KEY>* task = dynamic_cast<NBDData<KEY> *>(m_task);

		auto* logger = Singleton<Logger>::GetInstance("./logs/log.txt");
		logger->Log(Logger::INFO, std::string("Flush command Invoked"));
		std::lock_guard<std::mutex> lock(task->GetMtx());
		struct nbd_reply reply = task->GetReply();
		WriteAll(task->GetSockFD(), (char*)&reply, sizeof(struct nbd_reply));
	}

private:
	ITaskData<KEY>* m_task;
};

template <class KEY> class NBDTrimCommand : public ICommand
{
public:
	NBDTrimCommand(ITaskData<KEY>* task) : m_task(task) {}
	void Run() override
	{

		NBDData<KEY>* task = dynamic_cast<NBDData<KEY> *>(m_task);

		auto* logger = Singleton<Logger>::GetInstance("./logs/log.txt");
		logger->Log(Logger::INFO, std::string("Flush command Invoked"));
		std::lock_guard<std::mutex> lock(task->GetMtx());
		struct nbd_reply reply = task->GetReply();
		WriteAll(task->GetSockFD(), (char*)&reply, sizeof(struct nbd_reply));
	}

private:
	ITaskData<KEY>* m_task;
};

template <class KEY> class NBDDisconnectCommand : public ICommand
{
public:
	NBDDisconnectCommand(dsi::ITaskData<KEY>* task) : m_task(task) {}
	void Run() override
	{
		char logdata[1000];
		NBDData<KEY>* task = dynamic_cast<NBDData<KEY> *>(m_task);
		sprintf(logdata,
			"Entered ReadCommand with arguments\nSocketFD = %d\nLen = "
			"%ld\nOffset = %ld\nReplyMagic = %u",
			task->GetSockFD(), task->GetLen(), task->GetOffset(),
			task->GetReply().magic);


		delete[] task->GetBuffer();
	}

private:
	ITaskData<KEY>* m_task;
};

template <class KEY> ICommand* createReadCommand(ITaskData<KEY>* task)
{
	auto* logger = Singleton<Logger>::GetInstance("./logs/log.txt");
	logger->Log(Logger::INFO, "Creating read command");
	return new NBDReadCommand<KEY>(task);
}
template <class KEY> ICommand* createWriteCommand(ITaskData<KEY>* task)
{
	auto* logger = Singleton<Logger>::GetInstance("./logs/log.txt");
	logger->Log(Logger::INFO, "Creating Write command");
	return new NBDWriteCommand<KEY>(task);
}
template <class KEY> ICommand* createFlushCommand(ITaskData<KEY>* task)
{
	auto* logger = Singleton<Logger>::GetInstance("./logs/log.txt");
	logger->Log(Logger::INFO, "Creating Flush command");
	return new NBDFlushCommand<KEY>(task);
}
template <class KEY> ICommand* createTRIMCommand(ITaskData<KEY>* task)
{
	auto* logger = Singleton<Logger>::GetInstance("./logs/log.txt");
	logger->Log(Logger::INFO, "Creating TRIM command");
	return new NBDTrimCommand<KEY>(task);
}
template <class KEY> ICommand* DisconnectCreator(dsi::ITaskData<KEY>* task)
{
	return new NBDDisconnectCommand<KEY>(task);
}

} // namespace dsi

int main()
{
	using namespace dsi;

	std::map<std::pair<int, Reactor::Mode>, IInputProxy<int>*> callBacks;
	std::map<int, std::function<ICommand* (ITaskData<int>*)>> creators;

	Logger* logger = Singleton<Logger>::GetInstance("./logs/log.txt");
	// logger->Log(Logger::INFO, std::string("creating a Block of: " +
	// std::to_string(1024 * 1024 * 128)) + std::to_string(NBD_CMD_READ));
	NBDProxy<int> Calbk_mock("/dev/nbd0", 134217728);
	memset(data, 0, 134217728);

	callBacks.insert(std::make_pair(
		std::make_pair(Calbk_mock.GetFD(), Reactor::Mode::READ), &Calbk_mock));
	callBacks.insert(std::make_pair(
		std::make_pair(Calbk_mock.GetFD(), Reactor::Mode::WRITE), &Calbk_mock));
	logger->Log(Logger::INFO, std::string("make creator for read ") +
		std::to_string(NBD_CMD_READ));
	creators.insert(std::make_pair(NBD_CMD_READ, createReadCommand<int>));
	logger->Log(Logger::INFO, std::string("make creator for write ") +
		std::to_string(NBD_CMD_WRITE));
	creators.insert(std::make_pair(NBD_CMD_WRITE, createWriteCommand<int>));
	logger->Log(Logger::INFO, std::string("make creator for Flush ") +
		std::to_string(NBD_CMD_FLUSH));
	creators.insert(std::make_pair(NBD_CMD_FLUSH, createFlushCommand<int>));
	logger->Log(Logger::INFO, std::string("make creator for Trim ") +
		std::to_string(NBD_CMD_TRIM));
	creators.insert(std::make_pair(NBD_CMD_TRIM, createTRIMCommand<int>));
	creators.insert(std::make_pair(NBD_CMD_DISC, DisconnectCreator<int>));

	Framework<int> frameWork("./", callBacks, creators);

	frameWork.Start();

	return 0;
}
