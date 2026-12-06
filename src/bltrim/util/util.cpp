#include "bltrim/util/util.h"

#include "blcore/blcore.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <array>
#include <cstdint>
#include <span>

namespace bltrim {

namespace fs = blcore::fs;

fs::path plugin_dir() {
    HMODULE module{nullptr};
    GetModuleHandleExW(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&plugin_dir),
        &module
    );
    std::array<wchar_t, MAX_PATH> path{};
    GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
    return fs::path{path.data()}.parent_path();
}

uint64_t fnv1a(std::span<const uint8_t> data) {
    constexpr uint64_t OFFSET_BASIS{0xCBF29CE484222325};
    constexpr uint64_t PRIME{0x100000001B3};

    uint64_t hash = OFFSET_BASIS;
    for (const uint8_t byte : data) {
        hash = (hash ^ byte) * PRIME;
    }
    return hash;
}

}  // namespace bltrim
