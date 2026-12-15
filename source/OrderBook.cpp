#include "OrderBook.h"

#include "Order.h"
#include "RandomOrderGenerator.h"

namespace OrderBookInternals {
constexpr auto kMinPrice = 1;
constexpr auto kMaxPrice = 100'000;
constexpr auto kMaxOrderId = 1'000'001;
} // namespace OrderBookInternals

COrderBook::COrderBook() {
	const auto size = (OrderBookInternals::kMaxPrice - OrderBookInternals::kMinPrice) + 1;
	mAsks.resize(size);
	mBids.resize(size);
	mOrderIds.resize(OrderBookInternals::kMaxOrderId, -1);
}

COrderBook::~COrderBook() {
	mBids.clear();
	mAsks.clear();
	mOrderIds.clear();
}

void COrderBook::AddOrder(Order::SOrder order, std::vector<Order::STrade> &tradesOut) {

	using namespace OrderBookInternals;
	tradesOut.clear();
	if (!IsValidOrder(order)) [[unlikely]] {
		return;
	}

	if (order.Side == Order::SIDE::Buy) {
		while (order.Quantity > 0 && mBestAsk != -1 && mBestAsk <= order.Price) {
			const auto offset = mBestAsk - kMinPrice;
			auto &limits = mAsks[offset];
			auto &node = mPool[limits.headIdx].order;

			auto tradeQuantitiy = std::min(order.Quantity, node.Quantity);
			order.Quantity -= tradeQuantitiy;
			node.Quantity -= tradeQuantitiy;
			tradesOut.emplace_back(Order::STrade{
			    .BuyOrderId = order.OrderId,
			    .SellOrderId = node.OrderId,
			    .Quantity = tradeQuantitiy,
			    .Price = node.Price,
			});

			if (node.Quantity == 0) {
				const auto headIdx = limits.headIdx;
				Pop(limits, headIdx);
				mOrderIds[node.OrderId] = -1;
				mPool.RemoveFromPool(headIdx);
				if (limits.headIdx == -1) {
					AdvanceBestAsk();
				}
			}
		}

	} else {
		while (order.Quantity > 0 && mBestBid != -1 && mBestBid >= order.Price) {
			const auto offset = mBestBid - kMinPrice;
			auto &limits = mBids[offset];
			auto &node = mPool[limits.headIdx].order;

			auto tradeQuantitiy = std::min(order.Quantity, node.Quantity);
			node.Quantity -= tradeQuantitiy;
			order.Quantity -= tradeQuantitiy;
			tradesOut.emplace_back(Order::STrade{
			    .BuyOrderId = node.OrderId,
			    .SellOrderId = order.OrderId,
			    .Quantity = tradeQuantitiy,
			    .Price = node.Price,
			});

			if (node.Quantity == 0) {
				const auto headIdx = limits.headIdx;
				Pop(limits, headIdx);
				mOrderIds[node.OrderId] = -1;
				mPool.RemoveFromPool(headIdx);
				if (limits.headIdx == -1) {
					AdvanceBestBid();
				}
			}
		}
	}

	if (order.Quantity > 0) {
		const auto freeIdx = mPool.AddToPool(order);
		if (freeIdx == -1) [[unlikely]] {
			return;
		}
		mOrderIds[order.OrderId] = freeIdx;
		const auto offset = order.Price - kMinPrice;

		if (order.Side == Order::SIDE::Buy) {
			PushBack(mBids[offset], freeIdx);
			if (mBestBid == -1 || order.Price > mBestBid) {
				mBestBid = order.Price;
			}
		} else {
			PushBack(mAsks[offset], freeIdx);
			if (mBestAsk == -1 || order.Price < mBestAsk) {
				mBestAsk = order.Price;
			}
		}
	}
}

bool COrderBook::CancelOrder(std::int64_t orderId) {
	if (orderId < 0 || orderId >= static_cast<std::int64_t>(mOrderIds.size()) || mOrderIds[orderId] < 0) [[unlikely]] {
		return false;
	}
	const auto poolIdx = mOrderIds[orderId];
	auto &order = mPool[poolIdx].order;
	auto offset = order.Price - OrderBookInternals::kMinPrice;
	if (order.Side == Order::SIDE::Buy) {
		auto &level = mBids[offset];
		Pop(level, poolIdx);
		if (level.headIdx == -1 && order.Price == mBestBid) {
			AdvanceBestBid();
		}
	} else {
		auto &level = mAsks[offset];
		Pop(level, poolIdx);
		if (level.headIdx == -1 && order.Price == mBestAsk) {
			AdvanceBestAsk();
		}
	}

	mPool.RemoveFromPool(poolIdx);
	mOrderIds[orderId] = -1;
	return true;
}

std::int64_t COrderBook::GetBestBid() const { return mBestBid; }

std::int64_t COrderBook::GetBestAsk() const { return mBestAsk; }

bool COrderBook::IsValidOrder(const Order::SOrder &order) const {
	if (order.OrderId <= 0) {
		return false;
	}

	if (order.Quantity <= 0) {
		return false;
	}

	if (order.Price < OrderBookInternals::kMinPrice || order.Price > OrderBookInternals::kMaxPrice) {
		return false;
	}

	if (order.OrderId < 0 || order.OrderId >= static_cast<std::int64_t>(mOrderIds.size()) ||
	    mOrderIds[order.OrderId] >= 0) {
		return false;
	}

	return true;
}

void COrderBook::PushBack(SPriceLimits &level, std::int32_t nodeIdx) {
	if (nodeIdx == -1) {
		return;
	}
	auto &node = mPool[nodeIdx];
	node.nIdx = -1;

	if (level.headIdx == -1) {
		node.pIdx = -1;
		level.headIdx = level.tailIdx = nodeIdx;
		return;
	}
	node.pIdx = level.tailIdx;
	mPool[level.tailIdx].nIdx = nodeIdx;
	level.tailIdx = nodeIdx;
}

void COrderBook::Pop(SPriceLimits &level, std::int32_t nodeIdx) {
	auto &node = mPool[nodeIdx];

	if (node.pIdx != -1) {
		mPool[node.pIdx].nIdx = node.nIdx;
	} else {
		level.headIdx = node.nIdx;
	}

	if (node.nIdx != -1) {
		mPool[node.nIdx].pIdx = node.pIdx;
	} else {
		level.tailIdx = node.pIdx;
	}
	node.pIdx = -1;
	node.nIdx = -1;
}

void COrderBook::AdvanceBestBid() {
	using namespace OrderBookInternals;
	if (mBestBid == -1) {
		return;
	}

	while (mBestBid >= kMinPrice && mBids[mBestBid - kMinPrice].headIdx == -1) {
		--mBestBid;
	}

	if (mBestBid < kMinPrice) {
		mBestBid = -1;
		return;
	}
}

void COrderBook::AdvanceBestAsk() {
	using namespace OrderBookInternals;

	if (mBestAsk == -1) {
		return;
	}

	while (mBestAsk <= kMaxPrice && mAsks[mBestAsk - kMinPrice].headIdx == -1) {
		++mBestAsk;
	}

	if (mBestAsk > kMaxPrice) {
		mBestAsk = -1;
		return;
	}
}