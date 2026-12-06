#include "blcore/blcore.h"
#include "blcore/plugin/plugin.h"
#include "blcore/plugin/plugin_api_v1.h"
#include "bltrim/config.h"
#include "bltrim/patches.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <array>
#include <string_view>

namespace {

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

void BLCORE_CALL get_name(const char** out_name, size_t* out_size) {
    constexpr std::string_view NAME{"bltrim"};
    *out_name = NAME.data();
    *out_size = NAME.size();
}

void BLCORE_CALL get_version(blcore::PluginVersion_v1* out) {
    *out = blcore::PluginVersion_v1{
        .major = BLTRIM_VERSION_MAJOR,
        .minor = BLTRIM_VERSION_MINOR,
        .patch = BLTRIM_VERSION_PATCH,
    };
}

blcore::ApiResult BLCORE_CALL on_load() {
    const bltrim::Config config{plugin_dir() / "bltrim.toml"};
    bltrim::install_thread_stack_limit(config);
    return blcore::API_OK;
}

void BLCORE_CALL on_shutdown() {}

}  // namespace

BLCORE_PLUGIN_ENTRY(handle) {
    const blcore::PluginApi_v1 api{
        .get_name = &get_name,
        .get_version = &get_version,
        .on_load = &on_load,
        .on_shutdown = &on_shutdown,
    };
    return blcore::register_api(handle, api);
}
