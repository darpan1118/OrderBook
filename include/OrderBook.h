#pragma once

#include "Order.h"

#include <functional>
#include <unordered_map>
#include <map>
#include <list>
#include <optional>


class COrderBook { 
public:
    void AddOrder(const Order::SOrder& order);
    bool CancelOrder(int orderId);
    std::optional<std::int64_t> GetBestBid() const;
    std::optional<std::int64_t> GetBestAsk() const;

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
