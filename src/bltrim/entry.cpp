#include "blcore/blcore.h"
#include "blcore/plugin/plugin.h"
#include "blcore/plugin/plugin_api_v1.h"
#include "bltrim/config.h"
#include "bltrim/patches.h"
#include "bltrim/util/util.h"

#include <string_view>

namespace {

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
    const bltrim::Config config{bltrim::plugin_dir() / "bltrim.toml"};
    bltrim::install_thread_stack_limit(config);
    bltrim::install_sound_recompression(config);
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
