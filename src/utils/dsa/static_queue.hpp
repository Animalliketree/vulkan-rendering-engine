#ifndef SRC_UTILS_DSA_QUEUE_HPP_
#define SRC_UTILS_DSA_QUEUE_HPP_

#include <cassert>
#include <cstddef>
#include <type_traits>
#include <utility>

namespace utils::dsa {
template<class T, std::size_t N>
class StaticQueue {
 public:
    using value_type = T;
    using reference = value_type&;
    using const_reference = const value_type&;
    using size_type = std::size_t;

    StaticQueue() noexcept
        requires (std::is_default_constructible_v<T> && std::is_trivially_destructible_v<T>)
        = default;

    /**
     * @brief Test whether the queue is empty.
     * 
     * @return true if the queue is empty.
     * @return false if the queue is not empty.
     */
    bool
    empty() const noexcept { return count_ == 0; }

    /**
     * @brief Test whether the queue is full.
     * 
     * @return true if the queue is full.
     * @return false if the queue is not full.
     */
    bool
    full() const noexcept { return count_ == N; }

    /**
     * @brief Return the queue size.
     * 
     * @return size_type
     */
    size_type
    size() const noexcept { return count_; }

    size_type
    capacity() const noexcept { return N; }

    /**
     * @brief Retrieve the next element in the queue.
     * 
     * @return The first element in the queue.
     */
    value_type
    dequeue() noexcept {
        assert(count_ != 0);
        reference item = data_[start_];
        start_ = (start_ + 1) % N;
        --count_;
        return item;
    }

    /**
     * @brief Copy a new item to the queue.
     * 
     * @param val
     */
    void
    enqueue(const value_type& val) noexcept {
        assert(count_ < N);
        data_[end_] = val;
        end_ = (end_ + 1) % N;
        ++count_;
    }

    /**
     * @brief Move a new item to the queue.
     * 
     * @param val 
     */
    void
    enqueue(value_type&& val) noexcept {
        assert(count_ < N);
        data_[end_] = std::move(val);
        end_ = (end_ + 1) % N;
        ++count_;
    }

    /**
     * @brief Construct and add a new element to the queue.
     * 
     * @tparam Args
     * @param args: the arguments for the value_type constructor.
     */
    template<class... Args>
    void
    enqueue(Args&&... args) noexcept {
        assert(count_ < N);
        data_[end_] = value_type(args...);
        end_ = (end_ + 1) % N;
        ++count_;
    }

 private:
    T data_[N]{};
    size_type start_ = 0;
    size_type end_ = 0;
    size_type count_ = 0;
};
} // namespace utils::dsa

#endif // SRC_UTILS_DSA_QUEUE_HPP_
