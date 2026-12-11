# Limit Order Book (C++23)

A compact, low-overhead **Limit Order Book & Matching Engine** built in modern C++23 as a learning project applying.

## Features
- **Price-Time Priority (FIFO) Matching:** Executes incoming limit orders across resting price levels with price improvement at the resting order's price.
- **Data Structures:**
  - `std::map` + `std::list` per price level for sorted bids/asks (`GetBestBid` / `GetBestAsk` in $O(1)$) and stable FIFO iterators.
  - `std::unordered_map` index (`OrderId` → list iterator) for $O(1)$ order lookup and fast cancellation (`CancelOrder`).
- **Deterministic Integer Pricing:** `Order::SOrder` and `Order::STrade` use fixed-width `std::int64_t` fields to avoid floating-point rounding issues.
- **Sanitizer-Verified:** Built with `-Wall -Wextra -Wpedantic` and AddressSanitizer + UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`).

## Build & Run
```bash
cmake --preset default
cmake --build build
./build/OrderBook
```

## Project Structure
- `include/Order.h` — `SIDE`, `SOrder`, and `STrade` data types
- `include/OrderBook.h` / `source/OrderBook.cpp` — `COrderBook` matching, cancellation, and top-of-book queries
- `tests/OrderBookTests.cpp` — Full/partial fills, price improvement, multi-level FIFO sweeps, cancellation, and validation edge cases
- `main.cpp` — Test runner entry point
