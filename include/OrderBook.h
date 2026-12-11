#pragma once

#include "Order.h"

#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

class COrderBook {
  public:
	std::vector<Order::STrade> AddOrder(Order::SOrder order);
	bool CancelOrder(std::int64_t orderId);
	std::optional<std::int64_t> GetBestBid() const;
	std::optional<std::int64_t> GetBestAsk() const;

  private:
	bool IsValidOrder(const Order::SOrder &order) const;
	Order::STrade MatchOrder(Order::SOrder &order, std::list<Order::SOrder> &orderList);

  private:
	struct OrderLocation {
		Order::SIDE Side;
		std::int64_t Price;
		std::list<Order::SOrder>::iterator listIt;
	};
	std::map<std::int64_t, std::list<Order::SOrder>, std::greater<std::int64_t>> mBids;
	std::map<std::int64_t, std::list<Order::SOrder>, std::less<std::int64_t>> mAsks;
	std::unordered_map<std::int64_t, OrderLocation> mOrderIds;
};
