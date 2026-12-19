#ifndef NDEBUG
#include "OrderBookTests.h"

#include "engine/OrderBook.h"

#include <cassert>
#include <iostream>
#include <vector>

namespace Tests {

Order::SOrder Buy(std::int32_t id, std::int32_t qty, std::int32_t price) {
	return {.OrderId = id, .Quantity = qty, .Price = price, .Side = Order::SIDE::Buy};
}

Order::SOrder Sell(std::int32_t id, std::int32_t qty, std::int32_t price) {
	return {.OrderId = id, .Quantity = qty, .Price = price, .Side = Order::SIDE::Sell};
}

void AssertTrade(const Order::STrade &trade, std::int32_t buyId, std::int32_t sellId, std::int32_t qty,
                 std::int32_t price) {
	assert(trade.BuyOrderId == buyId);
	assert(trade.SellOrderId == sellId);
	assert(trade.Quantity == qty);
	assert(trade.Price == price);
}

void TestBuyFullFill() {
	COrderBook book;
	std::vector<Order::STrade> trades;
	book.AddOrder(Sell(1, 10, 100), trades);
	assert(trades.empty());
	assert(book.GetBestAsk() == 100);
	assert(book.GetBestBid() == -1);

	book.AddOrder(Buy(2, 10, 100), trades);
	assert(trades.size() == 1);
	AssertTrade(trades[0], 2, 1, 10, 100);
	assert(book.GetBestBid() == -1);
	assert(book.GetBestAsk() == -1);
}

void TestBuyPriceImprovement() {
	COrderBook book;
	std::vector<Order::STrade> trades;
	book.AddOrder(Sell(1, 10, 100), trades);
	assert(trades.empty());

	book.AddOrder(Buy(2, 10, 105), trades);
	assert(trades.size() == 1);
	AssertTrade(trades[0], 2, 1, 10, 100);
	assert(book.GetBestBid() == -1);
	assert(book.GetBestAsk() == -1);
}

void TestBuyPartialFillAndCancel() {
	COrderBook book;
	std::vector<Order::STrade> trades;
	book.AddOrder(Sell(1, 4, 100), trades);
	assert(trades.empty());

	book.AddOrder(Buy(2, 10, 100), trades);
	assert(trades.size() == 1);
	AssertTrade(trades[0], 2, 1, 4, 100);
	assert(book.GetBestAsk() == -1);
	assert(book.GetBestBid() == 100);

	assert(book.CancelOrder(2) == true);
	assert(book.GetBestBid() == -1);
	assert(book.CancelOrder(1) == false);
}

void TestBuyMultiLevelFifoSweep() {
	COrderBook book;
	std::vector<Order::STrade> trades;
	book.AddOrder(Sell(1, 5, 100), trades);
	assert(trades.empty());
	book.AddOrder(Sell(2, 7, 100), trades);
	assert(trades.empty());
	book.AddOrder(Sell(3, 8, 101), trades);
	assert(trades.empty());

	book.AddOrder(Buy(4, 25, 101), trades);
	assert(trades.size() == 3);
	AssertTrade(trades[0], 4, 1, 5, 100);
	AssertTrade(trades[1], 4, 2, 7, 100);
	AssertTrade(trades[2], 4, 3, 8, 101);
	assert(book.GetBestAsk() == -1);
	assert(book.GetBestBid() == 101);
}

void TestSellFullFill() {
	COrderBook book;
	std::vector<Order::STrade> trades;
	book.AddOrder(Buy(1, 10, 100), trades);
	assert(trades.empty());
	assert(book.GetBestBid() == 100);
	assert(book.GetBestAsk() == -1);

	book.AddOrder(Sell(2, 10, 100), trades);
	assert(trades.size() == 1);
	AssertTrade(trades[0], 1, 2, 10, 100);
	assert(book.GetBestBid() == -1);
	assert(book.GetBestAsk() == -1);
	assert(book.CancelOrder(1) == false);
	assert(book.CancelOrder(2) == false);
}

void TestSellPriceImprovement() {
	COrderBook book;
	std::vector<Order::STrade> trades;
	book.AddOrder(Buy(1, 10, 105), trades);
	assert(trades.empty());

	book.AddOrder(Sell(2, 10, 100), trades);
	assert(trades.size() == 1);
	AssertTrade(trades[0], 1, 2, 10, 105);
	assert(book.GetBestBid() == -1);
	assert(book.GetBestAsk() == -1);
}

void TestSellPartialFillAndCancel() {
	COrderBook book;
	std::vector<Order::STrade> trades;
	book.AddOrder(Buy(1, 4, 100), trades);
	assert(trades.empty());

	book.AddOrder(Sell(2, 10, 100), trades);
	assert(trades.size() == 1);
	AssertTrade(trades[0], 1, 2, 4, 100);
	assert(book.GetBestBid() == -1);
	assert(book.GetBestAsk() == 100);

	assert(book.CancelOrder(2) == true);
	assert(book.GetBestAsk() == -1);
	assert(book.CancelOrder(1) == false);
}

void TestSellMultiLevelFifoSweep() {
	COrderBook book;
	std::vector<Order::STrade> trades;
	book.AddOrder(Buy(1, 5, 101), trades);
	assert(trades.empty());
	book.AddOrder(Buy(2, 7, 101), trades);
	assert(trades.empty());
	book.AddOrder(Buy(3, 8, 100), trades);
	assert(trades.empty());

	book.AddOrder(Sell(4, 25, 100), trades);
	assert(trades.size() == 3);
	AssertTrade(trades[0], 1, 4, 5, 101);
	AssertTrade(trades[1], 2, 4, 7, 101);
	AssertTrade(trades[2], 3, 4, 8, 100);
	assert(book.GetBestBid() == -1);
	assert(book.GetBestAsk() == 100);
}

void TestSellNoCrossAndPartialFill() {
	COrderBook book;
	std::vector<Order::STrade> trades;
	book.AddOrder(Buy(1, 10, 100), trades);
	assert(trades.empty());
	book.AddOrder(Sell(2, 5, 105), trades);
	assert(trades.empty());
	assert(book.GetBestBid() == 100);
	assert(book.GetBestAsk() == 105);

	book.AddOrder(Sell(3, 4, 100), trades);
	assert(trades.size() == 1);
	AssertTrade(trades[0], 1, 3, 4, 100);
	assert(book.GetBestBid() == 100);

	book.AddOrder(Sell(4, 6, 100), trades);
	assert(trades.size() == 1);
	AssertTrade(trades[0], 1, 4, 6, 100);
	assert(book.GetBestBid() == -1);
	assert(book.GetBestAsk() == 105);
}

void TestInvalidOrders() {
	COrderBook book;
	std::vector<Order::STrade> trades;
	for (const auto &invalid : {
	         Buy(0, 10, 100),
	         Sell(-1, 10, 100),
	         Buy(1, 0, 100),
	         Sell(2, -5, 100),
	         Buy(3, 10, 0),
	         Sell(4, 10, -50),
	     }) {
		book.AddOrder(invalid, trades);
		assert(trades.empty());
	}
	assert(book.GetBestBid() == -1);
	assert(book.GetBestAsk() == -1);
}

void TestDuplicateIdAndCancelFailures() {
	COrderBook book;
	std::vector<Order::STrade> trades;
	assert(book.CancelOrder(999) == false);

	book.AddOrder(Buy(10, 5, 100), trades);
	assert(trades.empty());
	book.AddOrder(Buy(10, 8, 105), trades); // duplicate resting ID
	assert(trades.empty());
	book.AddOrder(Sell(10, 5, 100), trades); // duplicate ID even on crossing side
	assert(trades.empty());
	assert(book.GetBestBid() == 100);
	assert(book.GetBestAsk() == -1);

	assert(book.CancelOrder(10) == true);
	assert(book.CancelOrder(10) == false);
	assert(book.GetBestBid() == -1);
}

void TestBuyNoCross() {
	COrderBook book;
	std::vector<Order::STrade> trades;
	book.AddOrder(Sell(1, 5, 105), trades);
	assert(trades.empty());
	book.AddOrder(Buy(2, 5, 100), trades);
	assert(trades.empty());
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
