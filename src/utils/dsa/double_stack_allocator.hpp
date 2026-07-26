#ifndef SRC_UTILS_DSA_DOUBLE_STACK_ALLOCATOR_
#define SRC_UTILS_DSA_DOUBLE_STACK_ALLOCATOR_

#include <cstddef>
#include <cstdint>

#include "stack_allocator.hpp"

#ifdef _DEBUG
#include <cstdio>
#endif

namespace utils::dsa {
class DoubleStackAllocator {
 public:
    using value_type = uint8_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using size_type = std::size_t;

    using Marker = uint8_t*;

    DoubleStackAllocator() noexcept = delete;

    /**
     * @brief Construct the double stack with stacks of equal size.
     * 
     * @param n: the number of bytes pre-allocated to each stack.
     */
    DoubleStackAllocator(size_type n) noexcept : stack_{StackAllocator(n), StackAllocator(n)}{
#ifdef _DEBUG
        printf("Calling DoubleStackAllocator constructor\n");
#endif
    }

    /**
     * @brief Swaps the current buffer with the other buffer.
     * 
     */
    inline void
    swap_buffers() noexcept { idx_ = (uint8_t)!idx_; }

    /**
     * @brief Clears the current buffer.
     * 
     */
    inline void
    clear_current_buffer() noexcept { stack_[idx_].clear(); }

    /**
     * @brief Allocate n bytes to the current buffer.
     * 
     * @tparam T: a trivially destructible type.
     * @param n: number of bytes to allocate.
     * @return T*: a pointer to the new block.
     */
    template<class T>
    inline T*
    allocate(size_type n) noexcept { return stack_[idx_].allocate<T>(n); }

    /**
     * @brief Returns the number of elements in the current stack.
     * 
     * @return size_type
     */
    inline size_type
    size() const noexcept { return stack_[idx_].size(); }

    /**
     * @brief Removes elements from the current stack until it reaches the
     * specified size.
     * 
     * @param target: the final size of the current stack. 
     */
    inline void
    free_to_marker(Marker marker) noexcept { stack_[idx_].free_to_marker(marker); }

 private:
    uint8_t idx_ = 0;
    StackAllocator stack_[2];
};
}  // namespace utils::dsa

#endif  // SRC_UTILS_DSA_DOUBLE_STACK_ALLOCATOR_
