#pragma once

#include "Order.h"

#include <vector>

class COrderPool {
  public:
	explicit COrderPool(std::int32_t size = 1'000'000);
	~COrderPool();

	std::int32_t AddToPool(const Order::SOrder &node);
	bool RemoveFromPool(std::int32_t idxToRemove);

	Order::SOrderNode &Get(std::int32_t idx);
	Order::SOrderNode &operator[](std::int32_t idx);

  private:
	std::int32_t mSize{0};
	std::vector<Order::SOrderNode> mOrderPool;
	std::int32_t mFreeNode{0};
};