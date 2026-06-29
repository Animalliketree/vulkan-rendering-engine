/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#ifndef SRC_UTILS_DSA_HASH_TABLE_HPP_
#define SRC_UTILS_DSA_HASH_TABLE_HPP_

#include <type_traits>

namespace utils::dsa {
template<class K, class V>
class HashTable {
 public:
    using KeyType = K;
    using ValueType = V;
    using SizeType = std::size_t;

    explicit HashTable(const SizeType size = 256) noexcept :
            size_(size) {
        static_assert(std::is_integral_v<K>, "Key type should be integral!");
        values_ = new V[size_]{};
    }
    HashTable(const HashTable&) = delete;
    HashTable(const HashTable&&) = delete;
    ~HashTable() noexcept { delete[] values_; }

    inline void insert(const K key, const V value) noexcept { values_[key % size_] = value; }

    HashTable<K, V>& operator=(const HashTable&) = delete;
    HashTable<K, V>& operator=(const HashTable&&) = delete;
    inline V& operator[](const K key) const noexcept { return values_[key % size_]; }

 private:
    V* values_ = nullptr;
    SizeType size_;
};
}  // namespace utils::dsa

#endif  // SRC_UTILS_DSA_HASH_TABLE_HPP_
