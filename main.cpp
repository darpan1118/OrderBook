#include "OrderBook.h"

#include <iostream>
#include <cassert>
#include <optional>

int main() {
    COrderBook orderBook;

    std::cout << "Size of SOrder: " << sizeof(Order::SOrder) << std::endl;
    std::cout << "Size of STrade: " << sizeof(Order::STrade) << std::endl;

    Order::SOrder order1{
        .OrderId = 1,
        .Quantity = 100,
        .Side = Order::SIDE::Buy,
        .Price = 50,
    };
    Order::SOrder order2{
        .OrderId = 2,
        .Quantity = 200,
        .Side = Order::SIDE::Sell,
        .Price = 60,
    };
    Order::SOrder order3{
        .OrderId = 3,
        .Quantity = 150,
        .Side = Order::SIDE::Buy,
        .Price = 0,
    };

    orderBook.AddOrder(order1);
    orderBook.AddOrder(order2);
    orderBook.AddOrder(order3);

    assert(orderBook.GetBestBid().value() == 55);
    assert(orderBook.GetBestAsk().value() == 60);

    bool cancelResult = orderBook.CancelOrder(order1.OrderId);
    assert(cancelResult == true);
    assert(orderBook.GetBestBid().value() == 55);

    cancelResult = orderBook.CancelOrder(order2.OrderId);
    assert(cancelResult == true);
    assert(orderBook.GetBestAsk() == std::nullopt);

    std::cout << "All tests passed!" << std::endl;

    return 0;
}