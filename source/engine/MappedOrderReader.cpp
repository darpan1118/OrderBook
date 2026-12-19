#include "engine/MappedOrderReader.h"

#include <stdexcept>
#include <sys/mman.h>
#include <type_traits>

CMappedOrderReader::CMappedOrderReader(const std::string &filePath) {
	static_assert(std::is_trivially_copyable_v<Order::SOrder>);
	mFD = ::open(filePath.c_str(), O_RDONLY);
	if (mFD < 0) {
		throw std::runtime_error("Unable to open the file");
	}

	struct stat st{};
	if (::fstat(mFD, &st) < 0 || st.st_size <= 0 || ((st.st_size % sizeof(Order::SOrder)) != 0)) {
		::close(mFD);
		throw std::runtime_error("Invalid or corrupted data");
	}

	mSize = st.st_size;

	mData = ::mmap(nullptr, mSize, PROT_READ, MAP_PRIVATE | MAP_POPULATE, mFD, 0);
	if (mData == MAP_FAILED) {
		::close(mFD);
		throw std::runtime_error("Unable to read file from memory");
	}

	::close(mFD);
	::madvise(mData, mSize, MADV_SEQUENTIAL);
}

CMappedOrderReader::~CMappedOrderReader() {
	if (mData) {
		::munmap(mData, mSize);
		mData = nullptr;
	}
}

std::span<const Order::SOrder> CMappedOrderReader::GetOrders() const noexcept {
	const auto size = mSize / sizeof(Order::SOrder);
	return std::span(static_cast<const Order::SOrder *>(mData), size);
}