#ifndef SRC_UTILS_STRING_HPP_
#define SRC_UTILS_STRING_HPP_

#include "types.hpp"
#include "dsa/hash_table.hpp"

namespace utils::string {
using SID = U32;

constexpr SID internString(const char* str) noexcept;
WChar* getLocalizedString(const char* str) noexcept;
}  // namespace utils::string

namespace utils::string::global {
static dsa::HashTable<::utils::string::SID, const char*> string_table;
}  // namespace utils::string::global

#endif  // SRC_UTILS_STRING_HPP_
