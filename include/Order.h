#pragma once

#include <cstdint>

namespace Order {
    enum class SIDE : uint8_t {
        Buy,
        Sell
    };

    struct alignas(32) SOrder {
        std::int64_t OrderId{0};
        std::int64_t Quantity{0};
        SIDE Side{SIDE::Buy};
        std::int64_t Price{0};
    };

    struct alignas(32) STrade {
        std::int64_t BuyOrderId{0};
        std::int64_t SellOrderId{0};
        std::int64_t Quantity{0};
        std::int64_t Price{0};
    };

}