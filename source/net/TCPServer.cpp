#include "net/TCPServer.h"

#include "net/UniqueFd.h"

#include <arpa/inet.h>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <string_view>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <unistd.h>

CTCPServer::CTCPServer(std::uint16_t port, std::string ip) : mPort(port), mIp(ip) {}
CTCPServer::~CTCPServer() {
	if (mEpollFd.IsValid()) {
		for (auto &[key, client] : mClients) {
			epoll_ctl(mEpollFd.Get(), EPOLL_CTL_DEL, key, nullptr);
		}
	}
	mClients.clear();
}

bool CTCPServer::Start() {
	mListenFd = CUniqueFD(socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0));
	if (!mListenFd.IsValid()) {
		std::cerr << "unable to open socket \n";
		return false;
	}
	int opt = 1;
	if (setsockopt(mListenFd.Get(), SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
		std::cerr << "setsockopt(SO_REUSEADDR) failed \n";
		return false;
	}
	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_port = htons(mPort);

	if (mIp.empty()) {
		addr.sin_addr.s_addr = htonl(INADDR_ANY);
	} else if (inet_pton(AF_INET, mIp.c_str(), &addr.sin_addr) != 1) {
		std::cerr << "Invalid IP address = " << mIp << "\n";
		return false;
	}

	if (bind(mListenFd.Get(), reinterpret_cast<const sockaddr *>(&addr), sizeof(addr)) == -1) {
		std::cerr << "bind() failed\n";
		return false;
	}

	if (listen(mListenFd.Get(), SOMAXCONN) == -1) {
		std::cerr << "listen() failed\n";
		return false;
	}

	mEpollFd = CUniqueFD(epoll_create1(EPOLL_CLOEXEC));
	if (!mEpollFd.IsValid()) {
		std::cerr << "unable to create lists \n";
		return false;
	}

	epoll_event ev{};
	ev.events = EPOLLIN;
	ev.data.fd = mListenFd.Get();
	if (epoll_ctl(mEpollFd.Get(), EPOLL_CTL_ADD, mListenFd.Get(), &ev) == -1) {
		std::cerr << "epoll_ctl(ADD listen) failed\n";
		return false;
	}
	mIsRunning = true;
	return true;
}

void CTCPServer::Run() { /*Loops while running is true, repeatedly calling Poll(-1).*/
	while (mIsRunning) {
		int eCount = Poll(100);
		if (eCount < 0) {
			std::cerr << "epoll_wait() fatal error\n";
			break;
		}

		for (int i = 0; i < eCount; ++i) {
			int fd = mEvents[i].data.fd;
			std::uint32_t flags = mEvents[i].events;

			if (fd == mListenFd.Get()) {
				auto rawClientFd = accept4(mListenFd.Get(), nullptr, nullptr, SOCK_NONBLOCK | SOCK_CLOEXEC);
				if (rawClientFd == -1) {
					if (errno != EAGAIN && errno != EWOULDBLOCK) {
						std::cerr << "accept4() failed\n";
					}
					continue;
				}
				CUniqueFD clientFd(rawClientFd);
				int one = 1;
				setsockopt(clientFd.Get(), IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));

				epoll_event clientEv{};
				clientEv.events = EPOLLIN | EPOLLRDHUP;
				clientEv.data.fd = clientFd.Get();
				if (epoll_ctl(mEpollFd.Get(), EPOLL_CTL_ADD, clientFd.Get(), &clientEv) == -1) {
					std::cerr << "epoll_ctl(ADD client) failed\n";
					continue;
				}

				int key = clientFd.Get();
				mClients.emplace(key, std::move(clientFd));
				std::cout << "Client connected: fd" << key << "\n";
			} else if (flags & (EPOLLERR | EPOLLHUP)) {
				DisconnectClient(fd);
			} else if (flags & EPOLLIN) {
				HandleRead(fd);
			} else if (flags & EPOLLHUP) {
				DisconnectClient(fd);
			}
		}
	}
}

void CTCPServer::Stop() { mIsRunning = false; }

int CTCPServer::Poll(int timeout) {
	while (mIsRunning) {

		int val = epoll_wait(mEpollFd.Get(), mEvents, kMaxEvents, timeout);

		if (val == -1 && errno == EINTR) {
			continue;
		}

		return val;
	}
	return 0;
}

void CTCPServer::HandleRead(int fd) {
	char buffer[4096];
	ssize_t bytesRead = recv(fd, buffer, sizeof(buffer), 0);

	if (bytesRead > 0) {
		std::cout << "fd " << fd << " (" << bytesRead
		          << " bytes): " << std::string_view(buffer, static_cast<std::size_t>(bytesRead)) << '\n';
	} else if (bytesRead == 0) {
		DisconnectClient(fd);
	} else {
		if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
			return;
		}
		DisconnectClient(fd);
	}
}

void CTCPServer::DisconnectClient(int fd) {
	epoll_ctl(mEpollFd.Get(), EPOLL_CTL_DEL, fd, nullptr);
	mClients.erase(fd);
	std::cout << "Client Disconnected: fd " << fd << "\n";
}
