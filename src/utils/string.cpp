#include "../../src/utils/string.hpp"

#include <array>

#ifdef _DEBUG
#indlude <cstdio>
#endif

#include <cstdint>

namespace {
constexpr std::array<uint32_t, 256>
create_table_crc_32(const uint32_t gen_polynomial) noexcept {
    std::array<uint32_t, 256> table;
    for (uint16_t i = 0; i < 256; i++) {
        uint32_t current = static_cast<uint32_t>(i << 24);
        for (uint8_t bit = 0; bit < 8; bit++) {
            if ((current & 0x8000'0000) != 0)
                current = (uint32_t)((current << 1) ^ gen_polynomial);
            else
                current <<= 1;
        }

        table[i] = current;
    }

    return table;
}

constexpr auto crc_table = create_table_crc_32(0x1234'5678);

constexpr uint32_t
crc_32(const char* str) noexcept {
#ifdef _DEBUG
    printf("Calling function crc_32(str)\n");
#endif
    uint32_t shift_register = 0x0000'0000;

    for (auto it = str; *it != '\0'; ++it) {
        uint8_t byte = static_cast<uint8_t>((shift_register >> 24) ^ static_cast<uint8_t>(*it));
        shift_register = (shift_register << 8) ^ crc_table[byte];
    }

    return shift_register;
}
}  // namespace

namespace utils::string {
wchar_t*
get_localized_string(const char* str) noexcept;

IStringPool::SID
IStringPool::intern(const char* str) noexcept {
#ifdef _DEBUG
    printf("Calling method IStringPool::intern(str)\n");
#endif
    SID sid = crc_32(str);
    if (table_[sid] == nullptr)
        table_.insert(sid, str);
    return sid;
}
}  // namespace utils::string
