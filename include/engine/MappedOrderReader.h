#pragma once

#include "engine/Order.h"

#include <fcntl.h>
#include <span>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

class CMappedOrderReader {
  public:
	explicit CMappedOrderReader(const std::string &filePath);

	CMappedOrderReader(const CMappedOrderReader &other) = delete;
	CMappedOrderReader operator=(const CMappedOrderReader &other) = delete;

	CMappedOrderReader(CMappedOrderReader &&other) noexcept = delete;
	CMappedOrderReader &operator=(CMappedOrderReader &&other) noexcept = delete;

	~CMappedOrderReader();

	std::span<const Order::SOrder> GetOrders() const noexcept;

  private:
	int mFD{-1};
	void *mData{nullptr};
	std::size_t mSize{0};
};