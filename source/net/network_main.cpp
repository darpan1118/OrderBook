#include "net/TCPServer.h"

#include <iostream>
#include <thread>

int main() {
	CTCPServer server(9000, "127.0.0.1");
	if (!server.Start()) {
		std::cerr << "Unable to start server\n";
		return 1;
	}

	std::cout << "Listening on 127.0.0.1:9000(Press Enter to stop)\n";

	std::thread stopper([&server] {
		std::cin.get();
		server.Stop();
	});

	server.Run();
	stopper.join();

	std::cout << "Server stopped cleanly\n";

	return 0;
}