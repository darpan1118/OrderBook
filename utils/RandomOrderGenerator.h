#pragma once

#include "engine/Order.h"

#include <fstream>
#include <random>

namespace OrderGenerator {

constexpr auto kAmount = 1'000'000;

inline void Generate() {
	auto rand = [](std::int32_t min, std::int32_t max) {
		static std::mt19937 gen(std::random_device{}());
		std::uniform_int_distribution<std::int32_t> dist(min, max);
		return dist(gen);
	};

	std::ofstream file("orders.bin", std::ios::binary);

	for (size_t i = 0; i < kAmount; ++i) {
		Order::SOrder order{.OrderId = static_cast<std::int32_t>(i + 1),
		                    .Quantity = rand(1, 10),
		                    .Price = rand(95, 105),
		                    .Side = static_cast<Order::SIDE>(rand(0, 1))};
		file.write(reinterpret_cast<const char *>(&order), sizeof(order));
	}
	file.close();
}

} // namespace OrderGenerator
