#pragma once

#include <cstdint>

namespace Order {
enum class SIDE : uint8_t { Buy, Sell };

struct SOrder {
	std::int64_t OrderId{0};
	std::int64_t Quantity{0};
	std::int64_t Price{0};
	SIDE Side{SIDE::Buy};
};

struct STrade {
	std::int64_t BuyOrderId{0};
	std::int64_t SellOrderId{0};
	std::int64_t Quantity{0};
	std::int64_t Price{0};
};

} // namespace Order