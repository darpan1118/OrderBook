#include "OrderBook.h"

std::vector<Order::STrade> COrderBook::AddOrder(Order::SOrder order) {
	std::vector<Order::STrade> trades;
	if (!IsValidOrder(order)) {
		return trades;
	}
	auto OnLoopFinished = [this, &order](std::list<Order::SOrder> &remainingOrderList) {
		auto remainingListIt = remainingOrderList.insert(remainingOrderList.end(), order);
		mOrderIds[order.OrderId] = {order.Side, order.Price, remainingListIt};
	};

	if (order.Side == Order::SIDE::Buy) {
		while (order.Quantity > 0 && !mAsks.empty() && order.Price >= mAsks.begin()->first) {
			auto &askList = mAsks.begin()->second;
			trades.push_back(MatchOrder(order, askList));
		}
	} else {
		while (order.Quantity > 0 && !mBids.empty() && order.Price <= mBids.begin()->first) {
			auto &bidList = mBids.begin()->second;
			trades.push_back(MatchOrder(order, bidList));
		}
	}

	if (order.Quantity > 0) {
		if (order.Side == Order::SIDE::Buy) {
			OnLoopFinished(mBids[order.Price]);
		} else {
			OnLoopFinished(mAsks[order.Price]);
		}
	}

	return trades;
}

bool COrderBook::CancelOrder(std::int64_t orderId) {
	auto it = mOrderIds.find(orderId);
	if (it == mOrderIds.end()) {
		return false; // Order not found
	}

	const auto &orderLocation = it->second;
	if (orderLocation.Side == Order::SIDE::Buy) {
		mBids[orderLocation.Price].erase(orderLocation.listIt);
		if (mBids[orderLocation.Price].empty()) {
			mBids.erase(orderLocation.Price);
		}
	} else {
		mAsks[orderLocation.Price].erase(orderLocation.listIt);
		if (mAsks[orderLocation.Price].empty()) {
			mAsks.erase(orderLocation.Price);
		}
	}

	mOrderIds.erase(it);
	return true;
}

std::optional<std::int64_t> COrderBook::GetBestBid() const {
	return mBids.empty() ? std::nullopt : std::optional<std::int64_t>(mBids.begin()->first);
}

std::optional<std::int64_t> COrderBook::GetBestAsk() const {
	return mAsks.empty() ? std::nullopt : std::optional<std::int64_t>(mAsks.begin()->first);
}

bool COrderBook::IsValidOrder(const Order::SOrder &order) const {
	if (order.OrderId <= 0) {
		return false;
	}

	if (order.Quantity <= 0) {
		return false;
	}

	if (mOrderIds.find(order.OrderId) != mOrderIds.end()) {
		return false;
	}

	if (order.Price <= 0) {
		return false;
	}

	return true;
}

Order::STrade COrderBook::MatchOrder(Order::SOrder &order, std::list<Order::SOrder> &orderList) {
	auto &askOrder = orderList.front();
	Order::STrade trade;
	trade.Price = askOrder.Price;
	if (order.Side == Order::SIDE::Buy) {
		trade.BuyOrderId = order.OrderId;
		trade.SellOrderId = askOrder.OrderId;
	} else {
		trade.BuyOrderId = askOrder.OrderId;
		trade.SellOrderId = order.OrderId;
	}

	if (order.Quantity >= askOrder.Quantity) {
		order.Quantity -= askOrder.Quantity;
		trade.Quantity = askOrder.Quantity;
		mOrderIds.erase(askOrder.OrderId);
		orderList.pop_front();
		if (orderList.empty()) {
			if (order.Side == Order::SIDE::Buy) {
				mAsks.erase(mAsks.begin());
			} else {
				mBids.erase(mBids.begin());
			}
		}
	} else {
		trade.Quantity = order.Quantity;
		askOrder.Quantity -= order.Quantity;
		order.Quantity = 0;
	}
	return trade;
}