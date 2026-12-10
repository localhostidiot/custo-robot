#pragma once
#include <cstdint>
/* Equivalent to Clang's 32-bit rotate left, including shifts of zero or 32. */
#if defined(__GNUC__) && !defined(__clang__)
static inline std::uint32_t pilot_rotate_left32(std::uint32_t word, unsigned shift) {
    return (word << (shift & 31)) | (word >> ((0u - shift) & 31));
}
#define __builtin_rotateleft32 pilot_rotate_left32
#endif
