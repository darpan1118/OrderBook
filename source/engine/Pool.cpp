#include "engine/Pool.h"

#include "engine/Order.h"

#include <stdexcept>

COrderPool::COrderPool(std::int32_t size) : mSize(size) {
	if (mSize <= 0) {
		throw std::runtime_error("Invalid size");
	}
	mOrderPool.resize(mSize);
	for (std::int32_t i = 0; i < size - 1; ++i) {
		const auto next = i + 1;
		mOrderPool[i].nIdx = next < size ? next : -1;
	}
	mFreeNode = (size > 0) ? 0 : -1;
};

COrderPool::~COrderPool() { mOrderPool.clear(); }

std::int32_t COrderPool::AddToPool(const Order::SOrder &order) {
	if (mFreeNode < 0 || mFreeNode >= mSize) [[unlikely]] {
		return -1;
	}

	const std::int32_t nextIdx = mOrderPool[mFreeNode].nIdx;
	Order::SOrderNode node{
	    .order = order,
	    .pIdx = -1,
	    .nIdx = -1,
	};
	mOrderPool[mFreeNode] = node;
	const auto freeIdx = mFreeNode;
	mFreeNode = nextIdx;
	return freeIdx;
}

bool COrderPool::RemoveFromPool(std::int32_t idx) {
	if (idx < 0 || idx >= mSize) [[unlikely]] {
		return false;
	}

	mOrderPool[idx].nIdx = mFreeNode;
	mFreeNode = idx;
	return true;
}

Order::SOrderNode &COrderPool::Get(std::int32_t idx) { return mOrderPool[idx]; }
Order::SOrderNode &COrderPool::operator[](std::int32_t idx) { return mOrderPool[idx]; }