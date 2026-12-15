#pragma once

#include "Order.h"
#include "Pool.h"

#include <vector>

class COrderBook {
  public:
	COrderBook();
	~COrderBook();

	void AddOrder(Order::SOrder order, std::vector<Order::STrade> &tradesOut);
	bool CancelOrder(std::int64_t orderId);
	std::int64_t GetBestBid() const;
	std::int64_t GetBestAsk() const;

  private:
	struct SPriceLimits {
		std::int32_t headIdx{-1};
		std::int32_t tailIdx{-1};
	};

	bool IsValidOrder(const Order::SOrder &order) const;

	void PushBack(SPriceLimits &level, std::int32_t nodeIdx);
	void Pop(SPriceLimits &level, std::int32_t nodeIdx);
	void AdvanceBestBid();
	void AdvanceBestAsk();

  private:
	std::vector<SPriceLimits> mBids;
	std::vector<SPriceLimits> mAsks;
	std::vector<std::int32_t> mOrderIds;
	std::int32_t mBestAsk{-1};
	std::int32_t mBestBid{-1};
	COrderPool mPool;
};
