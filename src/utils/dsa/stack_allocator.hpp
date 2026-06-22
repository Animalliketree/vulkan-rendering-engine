#include <cstdint>
namespace utils::dsa {
class StackAllocator {
 public:
    // Types mentioned in C++'s Container named requirements.
    using value_type = uint8_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using size_type = std::size_t;

    using Marker = uint8_t*;

    constexpr StackAllocator() noexcept = default;

    /**
     * @brief Construct a new Stack Allocator object with the given total size.
     * 
     * @param n_bytes 
     */
    StackAllocator(const size_type n_bytes) noexcept;

    StackAllocator(const StackAllocator&) noexcept {}

    ~StackAllocator() noexcept;

    /**
     * @brief Returns a marker to the current top.
     * 
     * @return Marker 
     */
    Marker marker() const noexcept { return top_marker_; }

    /**
     * @brief Empties the stack to the specified marker.
     * 
     * @param marker
     */
    void freeToMarker(Marker marker) noexcept;

    /**
     * @brief Clears the entire stack.
     * 
     */
    void clear() noexcept;

    /**
     * @brief Allocates a new block of a given size from the top of the stack.
     * 
     * @return pointer for the array.
     */
    void* allocate(size_type n) noexcept;

    size_type size() const noexcept { return top_marker_ - base_marker_; }
    size_type max_size() const noexcept { return SIZE_MAX; }
    bool empty() const noexcept { return !(top_marker_ == base_marker_); }

    void swap(StackAllocator& other) noexcept {
        StackAllocator tmp = *this;
        *this = other;
        other = tmp;
    }

    bool operator==(const StackAllocator&) const noexcept { return true; }

    bool operator!=(const StackAllocator* other) const noexcept
    { return !(this == other); }

 private:
    Marker top_marker_ = nullptr;
    Marker base_marker_ = nullptr;
    size_type n_ = 0;
};
}  // namespace utils::dsa
