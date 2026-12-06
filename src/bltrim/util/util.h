#ifndef BLTRIM_UTIL_UTIL_H
#define BLTRIM_UTIL_UTIL_H

#include "blcore/blcore.h"

#include <cstdint>
#include <span>

namespace bltrim {

[[nodiscard]] blcore::fs::path plugin_dir();

// 64-bit FNV-1a: https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function
[[nodiscard]] uint64_t fnv1a(std::span<const uint8_t> data);

}  // namespace bltrim

#endif  // BLTRIM_UTIL_UTIL_H
