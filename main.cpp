#include "MappedOrderReader.h"
#include "Order.h"
#include "OrderBook.h"
#ifndef NDEBUG
#include "OrderBookTests.h"
#endif
#include "RandomOrderGenerator.h"

#include <chrono>
#include <cstdio>

int main() {
	OrderGenerator::Generate();
	CMappedOrderReader reader("orders.bin");
	COrderBook oBook;
	std::size_t totalTrades = 0;
	auto start = std::chrono::steady_clock::now();
	auto val = reader.GetOrders();
	for (auto &i : val) {
		totalTrades += oBook.AddOrder(i).size();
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
