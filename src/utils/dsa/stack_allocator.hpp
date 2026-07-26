/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#ifndef SRC_UTILS_DSA_STACK_ALLOCATOR_HPP_
#define SRC_UTILS_DSA_STACK_ALLOCATOR_HPP_

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

namespace utils::dsa {
class StackAllocator {
 public:
    // Types mentioned in C++'s Container named requirements.
    using value_type = uint8_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using size_type = std::size_t;

    using Marker = uint8_t*;

    StackAllocator() noexcept = default;

    /**
     * @brief Construct a new Stack Allocator object with the given total size.
     * 
     * @param n_bytes 
     */
    explicit
    StackAllocator(const size_type n_bytes) noexcept;

    StackAllocator(const StackAllocator&) noexcept = delete;
    StackAllocator& operator=(const StackAllocator&) noexcept = delete;

    StackAllocator(const StackAllocator&& other) noexcept :
        top_marker_(std::move(other.top_marker_)),
        base_marker_(std::move(other.base_marker_)),
        n_(std::move(other.n_))
    {}
    StackAllocator operator=(const StackAllocator&& other) noexcept { return std::move(other); }

    ~StackAllocator() noexcept;

    /**
     * @brief Returns a marker to the current top.
     * 
     * @return Marker 
     */
    Marker
    marker() const noexcept { return top_marker_; }

    /**
     * @brief Empties the stack to the specified marker.
     * 
     * @param marker
     */
    void
    free_to_marker(Marker marker) noexcept;

    /**
     * @brief Clears the entire stack.
     * 
     */
    void
    clear() noexcept;

    /**
     * @brief Allocates an n-byte block to the stack.
     * 
     * @tparam T: A trivially-destructible type.
     * @param n: The number of bytes to allocate.
     * @return T*: A pointer to the newly-allocated block.
     */
    template<class T = uint8_t>
    T*
    allocate(size_type n) noexcept
        requires(std::is_trivially_destructible_v<T>);

    /**
     * @brief Allocates a new block of a given size at a specified alignment.
     *
     * Appends the new block to the nearest alignment after the marker.
     *
     * @tparam T: a trivially destructible type.
     * @param n: How many blocks of the specified alignment to allocate.
     * @param alignment: a multiple of 2 describing the alignment
     *                   (alignment <= 256).
     * @return T*: pointer to the start of the block.
     */
    template<class T>
    T*
    allocate_aligned(size_type n, uint16_t alignment) noexcept;

    size_type
    size() const noexcept { return (size_type)top_marker_ - (size_type)base_marker_; }

    size_type
    max_size() const noexcept { return SIZE_MAX; }

    bool
    empty() const noexcept { return !(top_marker_ == base_marker_); }

    void
    swap(StackAllocator&& other) noexcept {
        StackAllocator tmp(std::move(*this));
        *this = std::move(other);
        other = std::move(tmp);
    }

    bool
    operator==(const StackAllocator&) const noexcept { return true; }

    bool
    operator!=(const StackAllocator&) const noexcept { return false; }

 private:
    Marker top_marker_ = nullptr;
    Marker base_marker_ = nullptr;
    size_type n_ = 0;
};
}  // namespace utils::dsa

#endif  // SRC_UTILS_DSA_STACK_ALLOCATOR_HPP_
