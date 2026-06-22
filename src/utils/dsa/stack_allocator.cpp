#include "stack_allocator.hpp"
#include <cassert>
#include <cstdint>

namespace utils::dsa {
StackAllocator::StackAllocator(const size_type n_bytes) noexcept :
        n_(n_bytes) {
    base_marker_ = new uint8_t(n_);
}

StackAllocator::~StackAllocator() noexcept {
    delete base_marker_;
    base_marker_ = nullptr;
    top_marker_ = nullptr;
}

void StackAllocator::freeToMarker(Marker marker) noexcept {
    while (top_marker_ != marker) {
        *top_marker_ = 0;
        top_marker_--;
    }
}

void StackAllocator::clear() noexcept {
    freeToMarker(base_marker_);
}

void* StackAllocator::allocate(size_type n) noexcept {
    void* marker = top_marker_;
    top_marker_ += n;
    return marker;
}
}  // namespace utils::dsa
