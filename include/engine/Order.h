#pragma once

#include <cstdint>

namespace Order {
enum class SIDE : uint8_t { Buy, Sell };

struct SOrder {
	std::int32_t OrderId{0};
	std::int32_t Quantity{0};
	std::int32_t Price{0};
	SIDE Side{SIDE::Buy};
};

struct STrade {
	std::int32_t BuyOrderId{0};
	std::int32_t SellOrderId{0};
	std::int32_t Quantity{0};
	std::int32_t Price{0};
};

struct SOrderNode {
	SOrder order;
	std::int32_t pIdx{-1};
	std::int32_t nIdx{-1};
};

} // namespace Order