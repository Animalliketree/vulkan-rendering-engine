/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#include "../../../src/utils/dsa/stack_allocator.hpp"

#include <cassert>
#include <type_traits>

#include "../../../src/utils/types.hpp"

#ifdef _DEBUG
#include <cstdio>
#endif

namespace utils::dsa {
StackAllocator::StackAllocator(const size_type n_bytes) noexcept :
        n_(n_bytes) {
#ifdef _DEBUG
    printf("Calling StackAllocator constructor\n");
#endif
    base_marker_ = new U8[n_];
}

StackAllocator::~StackAllocator() noexcept {
#ifdef _DEBUG
    printf("Calling StackAllocator destructor\n");
#endif
    delete base_marker_;
    base_marker_ = nullptr;
    top_marker_ = nullptr;
}

void StackAllocator::freeToMarker(Marker marker) noexcept {
#ifdef _DEBUG
    printf("Calling method StackAllocator::freeToMarker(marker)\n");
#endif
    assert(marker >= base_marker_);
    top_marker_ = marker;
}

void StackAllocator::clear() noexcept {
#ifdef _DEBUG
    printf("Calling method StackAllocator::clear()\n");
#endif
    freeToMarker(base_marker_);
}

template<class T>
T* StackAllocator::allocate(size_type n) noexcept {
#ifdef _DEBUG
    printf("Calling method StackAllocator::allocate(n)\n");
#endif
    static_assert(std::is_trivially_destructible_v<T>,
                  "Allocated data must be trivially destructible!");
    assert(n % sizeof(T) == 0);
    void* marker = top_marker_;
    top_marker_ += n;
    return marker;
}

template<class T>
T* StackAllocator::allocateAligned(
    size_type n,
    U16 alignment
) noexcept {
#ifdef _DEBUG
    printf("Calling method StackAllocator::allocateAligned(n, alignment)\n");
#endif
    static_assert(std::is_trivially_destructible_v<T>,
                  "Allocated data must be trivially destructible!");

    assert(alignment >= 1 && alignment <= 256);
    assert((alignment & (alignment - 1)) == 0);  // e.g. 0b1000 & 0b0111 = 0

    size_type raw_address = (size_type)top_marker_;

    // e.g. if raw_addr = 0b0101 = 5 && alignment = 0b0100 = 4, then
    // aligned_addr = (0b0101 + 0b0011) & ~(0b0011)
    //              = 0b1000 & 0b1100
    //              = 0b1000 = 8
    // So,  padding = 8 - 5 = 3
    size_type aligned_address = (raw_address + alignment - 1) &
                                ~(alignment - 1);
    size_type padding = aligned_address - raw_address;

    size_type total_bytes = n * alignment + padding;

    assert(((top_marker_ - base_marker_) + total_bytes) < n_);
    top_marker_ += total_bytes;

    return reinterpret_cast<T*>(aligned_address);
}
}  // namespace utils::dsa
