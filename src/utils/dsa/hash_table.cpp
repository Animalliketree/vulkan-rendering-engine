#include "hash_table.hpp"

namespace utils::dsa {
template<class K, class V>
void HashTable<K, V>::insert(const K key, const V value) noexcept {
    values_[key] = value;
}
}  // namespace utils::dsa
