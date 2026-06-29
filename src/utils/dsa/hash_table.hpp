#ifndef SRC_UTILS_DSA_HASH_TABLE_HPP_
#define SRC_UTILS_DSA_HASH_TABLE_HPP_

#include <cstddef>
#include <type_traits>

namespace utils::dsa {
template<class K, class V>
class HashTable {
 public:
    using KeyType = K;
    using ValueType = V;
    using SizeType = std::size_t;

    HashTable(const SizeType size = sizeof(K) * 8) noexcept : size_(size) {
        static_assert(std::is_integral_v<K>, "Key type should be integral!");
        values_ = new V[size_];
    }
    HashTable(const HashTable&) = delete;
    HashTable(const HashTable&&) = delete;
    ~HashTable() noexcept { delete values_; }

    void insert(const K key, const V value) noexcept;

    HashTable<K, V>& operator=(const HashTable&) = delete;
    HashTable<K, V>& operator=(const HashTable&&) = delete;
    V& operator[](const K key) noexcept { return values_[key % size_]; }

 private:
    V* values_ = nullptr;
    SizeType size_;
};
}  // namespace utils::dsa

#endif  // SRC_UTILS_DSA_HASH_TABLE_HPP_
