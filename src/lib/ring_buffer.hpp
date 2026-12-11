#pragma once

#include <stddef.h>

namespace lib {

  template <typename T, size_t Capacity>
  class RingBuffer {
    // One slot is kept empty to distinguish between full and empty states without a separate counter
    static_assert(Capacity >= 2, "RingBuffer capacity must be at least 2");

   public:
    bool push(const T& item) noexcept {
      const size_t nextHead = nextIndex(mHead);
      if (nextHead == mTail) {
        return false;  // Buffer is full; drop newest item
      }

      mBuffer[mHead] = item;
      mHead = nextHead;
      return true;
    }

    bool pop(T& item) noexcept {
      if (isEmpty()) {
        return false;
      }

      item = mBuffer[mTail];
      mTail = nextIndex(mTail);
      return true;
    }

    bool isEmpty() const noexcept {
      return mHead == mTail;
    }

    bool isFull() const noexcept {
      return nextIndex(mHead) == mTail;
    }

    void clear() noexcept {
      mTail = mHead;
    }

   private:
    static inline constexpr bool IS_POWER_OF_TWO = (Capacity & (Capacity - 1)) == 0;

    // Power-of-two capacities use a fast bitwise AND instead of expensive integer division
    static constexpr size_t nextIndex(size_t current) noexcept {
      if constexpr (IS_POWER_OF_TWO) {
        return (current + 1) & (Capacity - 1);
      } else {
        return (current + 1) % Capacity;
      }
    }

    T mBuffer[Capacity]{};

    // Marked volatile so the compiler does not cache indices across IRQ and main thread contexts
    volatile size_t mHead = 0;
    volatile size_t mTail = 0;
  };

}  // namespace lib
