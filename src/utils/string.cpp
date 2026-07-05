#include "../../src/utils/string.hpp"

#include <array>

#ifdef _DEBUG
#indlude <cstdio>
#endif

#include "types.hpp"

namespace {
constexpr std::array<U32, 256> createTableCRC32(const U32 gen_polynomial) noexcept {
    std::array<U32, 256> table;
    for (U16 i = 0; i < 256; i++) {
        U32 current = static_cast<U32>(i << 24);
        for (U8 bit = 0; bit < 8; bit++) {
            if ((current & 0x8000'0000) != 0)
                current = (U32)((current << 1) ^ gen_polynomial);
            else
                current <<= 1;
        }

        table[i] = current;
    }

    return table;
}

constexpr auto crc_table = createTableCRC32(0x1234'5678);

constexpr U32 crc32(const char* str) noexcept {
#ifdef _DEBUG
    printf("Calling function crc32(str)\n");
#endif
    U32 shift_register = 0x0000'0000;

    for (auto it = str; *it != '\0'; ++it) {
        U8 byte = static_cast<U8>((shift_register >> 24) ^ static_cast<U8>(*it));
        shift_register = (shift_register << 8) ^ crc_table[byte];
    }

    return shift_register;
}
}  // namespace

namespace utils::string {
WChar* getLocalizedString(const char* str) noexcept;

IStringPool::SID IStringPool::intern(const char* str) noexcept {
#ifdef _DEBUG
    printf("Calling method IStringPool::intern(str)\n");
#endif
    SID sid = crc32(str);
    if (table_[sid] == nullptr)
        table_.insert(sid, str);
    return sid;
}
}  // namespace utils::string
