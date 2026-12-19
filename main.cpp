#include "engine/MappedOrderReader.h"
#include "engine/Order.h"
#include "engine/OrderBook.h"

#include <filesystem>
#ifndef NDEBUG
#include "OrderBookTests.h"
#endif
#include "utils/RandomOrderGenerator.h"

#include <chrono>
#include <cstdio>

int main() {
	if (!std::filesystem::exists("orders.bin")) {
		OrderGenerator::Generate();
	}

	CMappedOrderReader reader("orders.bin");
	COrderBook oBook;
	std::size_t totalTrades = 0;
	auto val = reader.GetOrders();
	std::vector<Order::STrade> tradesOut;

	auto start = std::chrono::steady_clock::now();
	tradesOut.reserve(val.size());
	for (auto &i : val) {
		oBook.AddOrder(i, tradesOut);
		totalTrades += tradesOut.size();
	}

	auto end = std::chrono::steady_clock::now();

	printf("Loop took %lld ms \t total trades = %zu\n",
	       static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()),
	       totalTrades);
#ifndef NDEBUG
	Tests::RunAll();
#endif
	return 0;
}
