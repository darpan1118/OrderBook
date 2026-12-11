#include "OrderBook.h"

#include <algorithm>
#include <iostream>

/*
std::flat_map<std::int64_t, std::list<Order::SOrder>, std::greater<std::int64_t>> mBids;
    std::flat_map<std::int64_t, std::list<Order::SOrder>, std::less<std::int64_t>> mAsks;
    std::map<int, Order::SOrder> mOrderIdMap;
*/

void COrderBook::AddOrder(const Order::SOrder& order) {
    if(order.OrderId <= 0) {
        std::cerr << "Error :OrderId must be greater than 0 \n";
        return;
    }
    
    if(order.Quantity <= 0) {
        std::cerr << "Error :Quantity must be greater than 0 \n";
        return;
    }

    if(mOrderIds.find(order.OrderId) != mOrderIds.end()) {
        std::cerr << "Error :OrderId already exists \n";
        return;
    }

    if (order.Price <= 0) {
        std::cerr << "Error :Price must be greater than 0 \n";
        return;
    }

    if (order.Side == Order::SIDE::Buy) {
        auto& orderList = mBids[order.Price];
        auto listIt = orderList.insert(orderList.end(), order);
        mOrderIds[order.OrderId] = {order.Side, order.Price, listIt};
    } else {
        auto& orderList = mAsks[order.Price];
        auto listIt = orderList.insert(orderList.end(), order);
        mOrderIds[order.OrderId] = {order.Side, order.Price, listIt};
    }
}

bool COrderBook::CancelOrder(int orderId) {
    auto it = mOrderIds.find(orderId);
    if (it == mOrderIds.end()) {
        return false; // Order not found
    }

    const auto& orderLocation = it->second;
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