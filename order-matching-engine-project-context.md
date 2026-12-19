# Low-Latency C++ Order Matching Engine — Project Context

## 1. Current Architecture & Data Layout

* **Pool (`COrderPool` in `Pool.cpp`):** Flat contiguous `std::vector<Order::SOrderNode>` pre-allocated once at startup. Uses an intrusive singly-linked free list via `mFreeNode` and `nIdx` for O(1) allocation and recycling with zero heap allocations on the hot path.
* **Order Types (`Order.h`):**
  * `Order::SIDE` (`uint8_t`: `Buy`, `Sell`)
  * `Order::SOrder` (16 bytes): `int32_t OrderId`, `int32_t Quantity`, `int32_t Price`, `SIDE Side`
  * `Order::STrade` (16 bytes): `int32_t BuyOrderId`, `int32_t SellOrderId`, `int32_t Quantity`, `int32_t Price`
  * `Order::SOrderNode` (24 bytes): `SOrder order`, `int32_t pIdx{-1}`, `int32_t nIdx{-1}` (intrusive doubly-linked list node)
* **Order Book (`COrderBook` in `OrderBook.cpp`):**
  * **Price Levels:** Direct-indexed flat vectors (`mBids`, `mAsks`) spanning `kMinPrice = 1` to `kMaxPrice = 100'000`. Each level tracks `headIdx` and `tailIdx` (`-1` when empty).
  * **Order Lookup:** Direct-indexed `std::vector<int32_t> mOrderIds` sized to `kMaxOrderId = 1'000'001` (\~4 MB), initialized to `-1`.
  * **Top-of-Book Tracking:** `mBestBid` and `mBestAsk` (default `-1`), updated via `AdvanceBestBid()` / `AdvanceBestAsk()` tick-by-tick scans when a level empties.
  * **Hot-Path Functions:** `AddOrder`, `CancelOrder`, `PushBack`, `Pop`, `AdvanceBestBid`, `AdvanceBestAsk`.
* **Workload Generator (`RandomOrderGenerator.h`):** Writes `1,000,000` raw binary `Order::SOrder` structs to `orders.bin` (prices `95–105`, quantities `1–10`, 50/50 Buy/Sell). *Note: Delete and regenerate `orders.bin` whenever `sizeof(Order::SOrder)` changes.*

## 2. Engineering Constraints & Working Style

* **Zero heap allocations** on the hot path.
* Use `[[unlikely]]` strictly on rare error / out-of-bounds guards (`!IsValidOrder`, `freeIdx == -1`, invalid `CancelOrder`), never on normal business logic.
* **Iterative workflow:** Build a clean working baseline → measure with `taskset -c 0 perf stat -d` (and save raw output to `benchmarks/`) → replace one bottleneck at a time → keep the old baseline runnable for differential testing.
* **Learning preference:** Plain-English explanation of the logic and data flow first, small focused steps, and box-by-box index tracing on paper before refactoring.

## 3. Verified Benchmark History (`perf stat`)

Command: `taskset -c 0 perf stat -d ./build/release/OrderBook`\
Workload: `1,000,000` synthetic orders (prices `95–105`, quantities `1–10`, 50/50 Buy/Sell).

| Metric | Baseline (`std::map` + `std::list`) | Flat Pool v1 (`10M` IDs, 40 B node) | Flat Pool v2 (`1M` IDs, 24 B node, `[[unlikely]]`) |
| --- | ---: | ---: | ---: |
| Matching loop | \~87 ms | 24 ms | **22 ms** |
| Trades executed | — | 741,022 | 742,009 |
| Total elapsed | — | 42.67 ms | 31.17 ms |
| User / Sys time | — | 31.59 ms / 10.52 ms | 24.88 ms / 5.96 ms |
| `LLC-loads` | — | 11,108 (77.7% miss) | 7,219 (68.1% miss) |
| `L1-dcache-load-misses` | — | 161,158 | 197,896 |
| `branch-misses` | — | 2,189,925 (5.4%) | 2,132,340 (5.6%) |
| `insn_per_cycle` | — | 1.3 (at 2.8 GHz) | 1.6 (at 3.7 GHz) |
| `tma_backend_bound` | — | 30.2% | 16.8% |
| `tma_frontend_bound` | — | 20.9% | 27.4% |
| `tma_bad_speculation` | — | 28.3% | 32.3% |
| `tma_retiring` | — | 20.5% | 23.5% |
| `page-faults` | — | 1,666 | 1,747 |

*Caveats:* v1 and v2 used freshly regenerated random `orders.bin` files, hardware counters were multiplexed (\~51–78% enabled), and CPU boost frequency varied (`2.8 GHz` vs. `3.7 GHz`). Baseline `std::map` hardware counters were not archived before merging the flat-pool refactor.

## 4. Phased Evolution Roadmap

### Phase 1: TCP Networking (Decoupled Framing + Swappable Backends)

* **v1 (LL Baseline):** Single-client blocking TCP server with fixed-size binary framing feeding `COrderBook`.
* **v2 (Low-Latency):** Non-blocking edge-triggered `epoll` (`EPOLLET`, drain until `EAGAIN`, `TCP_NODELAY`, pre-allocated per-connection buffers). Test single-threaded core-pinned vs. handing off via the existing lock-free **SPSC ring buffer** (`alignas(64)` cache-line padding, `acquire`/`release` ordering).
* **v3 (ULL Experiment):** Add an `io_uring` backend behind the same server interface and benchmark syscall counts and `p50`/`p99`/`p99.9` tail latency against `epoll`.

### Phase 2: Engine Core Upgrades for Real Market Data

* **Arbitrary Order IDs:** Replace dense `mOrderIds` vector with a baseline `std::unordered_map<uint64_t, int32_t>`, then evolve to a pre-allocated power-of-2 flat open-addressing hash map (linear probing, zero hot-path allocations).
* **Sparse Prices:** Replace tick-by-tick `AdvanceBestBid`/`Ask` scans with a 64-bit occupancy bitmap (`std::countl_zero` / `std::countr_zero`).
* **Multi-Symbol:** Map dense `Stock Locate` IDs to a flat array of per-symbol books.
* **Optional micro-optimizations:** Unify Buy/Sell matching loops via `mBooks[2]` and `mBestPrices[2]` to shrink L1 I-cache footprint (`tma_frontend_bound`).

### Phase 3: NASDAQ TotalView-ITCH 5.0 Replay

* Parse real historical `.gz` captures (2-byte big-endian length prefix) and handle MoldUDP64 framing concepts.
* Decode big-endian integers, 6-byte nanosecond timestamps, and `Price (4)` for core book messages: `A`, `F`, `E`, `C`, `X`, `D`, `U` (plus `R` for ticker mapping).
* Run a thin **Book Reconstructor** mode reusing `COrderPool` and price-level queues alongside the matching engine mode.

## 5. Portfolio & Testing Practices

* Maintain a simple reference implementation (e.g., `std::map` + `std::deque`) for **differential testing** against fast versions.
* Save raw `perf stat` dumps into `benchmarks/` before every major refactor.
* Keep `orders.bin`, build directories, and raw data files in `.gitignore`.
* Document known limitations honestly in `README.md`.