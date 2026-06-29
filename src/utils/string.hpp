#ifndef SRC_UTILS_STRING_HPP_
#define SRC_UTILS_STRING_HPP_

#include "types.hpp"
#include "../../src/utils/dsa/hash_table.hpp"

namespace utils::string {
WChar* getLocalizedString(const char* str) noexcept;

class IStringPool {
 public:
    using SID = U32;
    IStringPool(const IStringPool&) = delete;
    IStringPool(const IStringPool&&) = delete;

    static IStringPool& get() noexcept {
        static IStringPool instance;
        return instance;
    }

    SID intern(const char* str) noexcept;
    const char* find(const SID id) const noexcept { return table_[id % size_]; }

 private:
    const U32 size_ = 256;

    IStringPool() noexcept : table_(size_) {}

    utils::dsa::HashTable<SID, const char*> table_;
};
}  // namespace utils::string

#endif  // SRC_UTILS_STRING_HPP_
