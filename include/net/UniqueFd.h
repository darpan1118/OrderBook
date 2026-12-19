#pragma once

#include <unistd.h>
#include <utility>

class CUniqueFD {
  public:
	explicit CUniqueFD(int fd = -1) noexcept : mFd(fd >= 0 ? fd : -1) {}

	~CUniqueFD() { Reset(); }

	CUniqueFD(const CUniqueFD &other) = delete;
	CUniqueFD operator=(const CUniqueFD &other) = delete;

	CUniqueFD(CUniqueFD &&other) noexcept : mFd(std::exchange(other.mFd, -1)) {}
	CUniqueFD &operator=(CUniqueFD &&other) noexcept {
		if (this != &other) {
			Reset(std::exchange(other.mFd, -1));
		}
		return *this;
	};

	int Get() const { return mFd; }
	bool IsValid() const { return mFd >= 0; }

	void Reset(int fd = -1) {
		if (mFd != fd) {
			if (mFd > 0) {
				::close(mFd);
			}
			mFd = (fd >= 0) ? fd : -1;
		}
	}
	int Release() { return std::exchange(mFd, -1); }

  private:
	int mFd{-1};
};
