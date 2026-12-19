#pragma once

#include "net/UniqueFd.h"

#include <atomic>
#include <cstdint>
#include <string>
#include <sys/epoll.h>
#include <unordered_map>

class CTCPServer {
  public:
	explicit CTCPServer(std::uint16_t port, std::string ip);
	~CTCPServer();

	bool Start();
	void Run();
	void Stop();
	int Poll(int timeout);

  private:
	void HandleRead(int fd);
	void DisconnectClient(int fd);

  private:
	constexpr static int kMaxEvents = 64;

	CUniqueFD mListenFd;
	CUniqueFD mEpollFd;
	std::atomic_bool mIsRunning{false};
	std::uint16_t mPort{};
	std::string mIp{};

	std::unordered_map<int, CUniqueFD> mClients;
	epoll_event mEvents[kMaxEvents];
};