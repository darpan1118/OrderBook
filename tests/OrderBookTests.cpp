#ifndef NDEBUG
#include "OrderBookTests.h"

#include "OrderBook.h"

#include <cassert>
#include <iostream>
#include <optional>

namespace Tests {

Order::SOrder Buy(std::int64_t id, std::int64_t qty, std::int64_t price) {
	return {.OrderId = id, .Quantity = qty, .Price = price, .Side = Order::SIDE::Buy};
}

Order::SOrder Sell(std::int64_t id, std::int64_t qty, std::int64_t price) {
	return {.OrderId = id, .Quantity = qty, .Price = price, .Side = Order::SIDE::Sell};
}

void AssertTrade(const Order::STrade &trade, std::int64_t buyId, std::int64_t sellId, std::int64_t qty,
                 std::int64_t price) {
	assert(trade.BuyOrderId == buyId);
	assert(trade.SellOrderId == sellId);
	assert(trade.Quantity == qty);
	assert(trade.Price == price);
}

void TestBuyFullFill() {
	COrderBook book;
	assert(book.AddOrder(Sell(1, 10, 100)).empty());
	assert(book.GetBestAsk() == 100);
	assert(book.GetBestBid() == std::nullopt);

	auto trades = book.AddOrder(Buy(2, 10, 100));
	assert(trades.size() == 1);
	AssertTrade(trades[0], 2, 1, 10, 100);
	assert(book.GetBestBid() == std::nullopt);
	assert(book.GetBestAsk() == std::nullopt);
}

void TestBuyPriceImprovement() {
	COrderBook book;
	assert(book.AddOrder(Sell(1, 10, 100)).empty());

	auto trades = book.AddOrder(Buy(2, 10, 105));
	assert(trades.size() == 1);
	AssertTrade(trades[0], 2, 1, 10, 100);
	assert(book.GetBestBid() == std::nullopt);
	assert(book.GetBestAsk() == std::nullopt);
}

void TestBuyPartialFillAndCancel() {
	COrderBook book;
	assert(book.AddOrder(Sell(1, 4, 100)).empty());

	auto trades = book.AddOrder(Buy(2, 10, 100));
	assert(trades.size() == 1);
	AssertTrade(trades[0], 2, 1, 4, 100);
	assert(book.GetBestAsk() == std::nullopt);
	assert(book.GetBestBid() == 100);

	assert(book.CancelOrder(2) == true);
	assert(book.GetBestBid() == std::nullopt);
	assert(book.CancelOrder(1) == false);
}

void TestBuyMultiLevelFifoSweep() {
	COrderBook book;
	assert(book.AddOrder(Sell(1, 5, 100)).empty());
	assert(book.AddOrder(Sell(2, 7, 100)).empty());
	assert(book.AddOrder(Sell(3, 8, 101)).empty());

	auto trades = book.AddOrder(Buy(4, 25, 101));
	assert(trades.size() == 3);
	AssertTrade(trades[0], 4, 1, 5, 100);
	AssertTrade(trades[1], 4, 2, 7, 100);
	AssertTrade(trades[2], 4, 3, 8, 101);
	assert(book.GetBestAsk() == std::nullopt);
	assert(book.GetBestBid() == 101);
}

void TestSellFullFill() {
	COrderBook book;
	assert(book.AddOrder(Buy(1, 10, 100)).empty());
	assert(book.GetBestBid() == 100);
	assert(book.GetBestAsk() == std::nullopt);

	auto trades = book.AddOrder(Sell(2, 10, 100));
	assert(trades.size() == 1);
	AssertTrade(trades[0], 1, 2, 10, 100);
	assert(book.GetBestBid() == std::nullopt);
	assert(book.GetBestAsk() == std::nullopt);
	assert(book.CancelOrder(1) == false);
	assert(book.CancelOrder(2) == false);
}

void TestSellPriceImprovement() {
	COrderBook book;
	assert(book.AddOrder(Buy(1, 10, 105)).empty());

	auto trades = book.AddOrder(Sell(2, 10, 100));
	assert(trades.size() == 1);
	AssertTrade(trades[0], 1, 2, 10, 105);
	assert(book.GetBestBid() == std::nullopt);
	assert(book.GetBestAsk() == std::nullopt);
}

void TestSellPartialFillAndCancel() {
	COrderBook book;
	assert(book.AddOrder(Buy(1, 4, 100)).empty());

	auto trades = book.AddOrder(Sell(2, 10, 100));
	assert(trades.size() == 1);
	AssertTrade(trades[0], 1, 2, 4, 100);
	assert(book.GetBestBid() == std::nullopt);
	assert(book.GetBestAsk() == 100);

	assert(book.CancelOrder(2) == true);
	assert(book.GetBestAsk() == std::nullopt);
	assert(book.CancelOrder(1) == false);
}

void TestSellMultiLevelFifoSweep() {
	COrderBook book;
	assert(book.AddOrder(Buy(1, 5, 101)).empty());
	assert(book.AddOrder(Buy(2, 7, 101)).empty());
	assert(book.AddOrder(Buy(3, 8, 100)).empty());

	auto trades = book.AddOrder(Sell(4, 25, 100));
	assert(trades.size() == 3);
	AssertTrade(trades[0], 1, 4, 5, 101);
	AssertTrade(trades[1], 2, 4, 7, 101);
	AssertTrade(trades[2], 3, 4, 8, 100);
	assert(book.GetBestBid() == std::nullopt);
	assert(book.GetBestAsk() == 100);
}

void TestSellNoCrossAndPartialFill() {
	COrderBook book;
	assert(book.AddOrder(Buy(1, 10, 100)).empty());
	assert(book.AddOrder(Sell(2, 5, 105)).empty());
	assert(book.GetBestBid() == 100);
	assert(book.GetBestAsk() == 105);

	auto trades = book.AddOrder(Sell(3, 4, 100));
	assert(trades.size() == 1);
	AssertTrade(trades[0], 1, 3, 4, 100);
	assert(book.GetBestBid() == 100);

	trades = book.AddOrder(Sell(4, 6, 100));
	assert(trades.size() == 1);
	AssertTrade(trades[0], 1, 4, 6, 100);
	assert(book.GetBestBid() == std::nullopt);
	assert(book.GetBestAsk() == 105);
}

void TestInvalidOrders() {
	COrderBook book;
	for (const auto &invalid : {
	         Buy(0, 10, 100),
	         Sell(-1, 10, 100),
	         Buy(1, 0, 100),
	         Sell(2, -5, 100),
	         Buy(3, 10, 0),
	         Sell(4, 10, -50),
	     }) {
		assert(book.AddOrder(invalid).empty());
	}
	assert(book.GetBestBid() == std::nullopt);
	assert(book.GetBestAsk() == std::nullopt);
}

void TestDuplicateIdAndCancelFailures() {
	COrderBook book;
	assert(book.CancelOrder(999) == false);

	assert(book.AddOrder(Buy(10, 5, 100)).empty());
	assert(book.AddOrder(Buy(10, 8, 105)).empty());  // duplicate resting ID
	assert(book.AddOrder(Sell(10, 5, 100)).empty()); // duplicate ID even on crossing side
	assert(book.GetBestBid() == 100);
	assert(book.GetBestAsk() == std::nullopt);

	assert(book.CancelOrder(10) == true);
	assert(book.CancelOrder(10) == false);
	assert(book.GetBestBid() == std::nullopt);
}

void TestBuyNoCross() {
	COrderBook book;
	assert(book.AddOrder(Sell(1, 5, 105)).empty());
	assert(book.AddOrder(Buy(2, 5, 100)).empty());
	assert(book.GetBestBid() == 100);
	assert(book.GetBestAsk() == 105);
}

void RunAll() {
	TestBuyFullFill();
	TestBuyPriceImprovement();
	TestBuyPartialFillAndCancel();
	TestBuyMultiLevelFifoSweep();

	TestSellFullFill();
	TestSellPriceImprovement();
	TestSellPartialFillAndCancel();
	TestSellMultiLevelFifoSweep();
	TestSellNoCrossAndPartialFill();

	TestInvalidOrders();
	TestDuplicateIdAndCancelFailures();
	TestBuyNoCross();

	std::cout << "All tests passed!" << std::endl;
}

} // namespace Tests
#endif
