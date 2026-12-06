#include "bltrim/patches.h"

#include "blcore/blcore.h"
#include "blcore/util/hook.h"
#include "blcore/util/logging.h"
#include "blcore/util/sigscan.h"
#include "bltrim/mp3/encoder.h"
#include "bltrim/mp3/sound_cache.h"
#include "bltrim/mp3/usoundnodewave.h"
#include "bltrim/util/util.h"

#include <libhat.hpp>

#include <span>
#include <string_view>
#include <vector>

namespace bltrim {

namespace hook = blcore::hook;
namespace sigscan = blcore::sigscan;

////////////////////////////////////////////////////////////////////////////////
// | SHARED |
////////////////////////////////////////////////////////////////////////////////

namespace {

struct CreateSoundExinfo {
    int32_t cbsize;
    uint32_t length;
};

using CreateInMemoryFn = int(__cdecl*)(void* buffer, USoundNodeWave* wave, void* device);
using CreateSoundFn = int(__stdcall*)(
    void* system,
    const char* name_or_data,
    uint32_t mode,
    CreateSoundExinfo* exinfo,
    void** sound
);

CreateInMemoryFn _fn_create_in_memory{nullptr};
CreateSoundFn _fn_create_sound{nullptr};

thread_local bool _recompress{false};

uint32_t _quality{0};
float _min_duration{0.0F};

SoundCache& sound_cache() {
    static SoundCache cache{};
    return cache;
}

}  // namespace

////////////////////////////////////////////////////////////////////////////////
// | HOOKS |
////////////////////////////////////////////////////////////////////////////////

namespace {

bool wants_mp3(const USoundNodeWave* wave) {
    constexpr uint32_t LOOPING_SOUND{0x2};
    constexpr uint32_t USE_TTS{0x8};
    return (wave->Flags() & (LOOPING_SOUND | USE_TTS)) == 0
           && wave->Duration() >= _min_duration;
}

// from the cache, or encoded now and added to it; empty if the Ogg can't be encoded
std::vector<uint8_t> mp3_for(std::span<const uint8_t> ogg) {
    const uint64_t hash = fnv1a(ogg);
    std::vector<uint8_t> mp3 = sound_cache().find(hash);
    if (mp3.empty()) {
        mp3 = ogg_to_mp3(ogg, _quality);
        if (!mp3.empty()) {
            sound_cache().append(hash, mp3);
        }
    }
    return mp3;
}

int __stdcall create_sound_hook(
    void* system,
    const char* name_or_data,
    uint32_t mode,
    CreateSoundExinfo* exinfo,
    void** sound
) {
    if (_recompress) {
        const std::span ogg{reinterpret_cast<const uint8_t*>(name_or_data), exinfo->length};
        const std::vector<uint8_t> mp3 = mp3_for(ogg);
        if (!mp3.empty()) {
            exinfo->length = static_cast<uint32_t>(mp3.size());
            const auto* data = reinterpret_cast<const char*>(mp3.data());
            return _fn_create_sound(system, data, mode, exinfo, sound);
        }
    }
    return _fn_create_sound(system, name_or_data, mode, exinfo, sound);
}

int __cdecl create_in_memory_hook(void* buffer, USoundNodeWave* wave, void* device) {
    _recompress = wants_mp3(wave);
    const int result = _fn_create_in_memory(buffer, wave, device);
    _recompress = false;
    return result;
}

}  // namespace

////////////////////////////////////////////////////////////////////////////////
// | PUBLIC API |
////////////////////////////////////////////////////////////////////////////////

bool install_sound_recompression(const Config& config) {

    if (!config.enable_sound_recompression()) {
        BLCORE_INFO("enable_sound_recompression is off in bltrim.toml");
        return true;
    }

    // open the cache file if it exists
    _quality = config.sound_recompression_quality();
    _min_duration = config.sound_recompression_min_duration();
    sound_cache().open(plugin_dir() / "bltrim-sounds.cache", _quality);

    constexpr auto CREATE_IN_MEMORY_SIG = hat::compile_signature<
        " 83 EC 70"                 // sub esp, 0x70
        " 56"                       // push esi
        " 8B 74 24 7C"              // mov esi, [esp + 0x7c] (Wave)
        " F6 46 50 08"              // test byte [esi + 0x50], 8 (bUseTTS)
        " 57"                       // push edi
        " C7 44 24 08 00 00 00 00"  // mov dword [esp + 8], 0
        " 74 08"                    // jz
        " 8B BE D8 00 00 00"        // mov edi, [esi + 0xd8] (RawPCMDataSize)
        " EB 15"                    // jmp
        " 8B 06"                    // mov eax, [esi]
        " 8B 90 5C 01 00 00"        // mov edx, [eax + 0x15c] (GetCompressedData)
        " 8B CE"                    // mov ecx, esi
        " FF D2"                    // call edx
        " 8B C8"                    // mov ecx, eax
        " E8"                       // call FUntypedBulkData::GetBulkDataSize
        >();
    void* create_in_memory = sigscan::find("UFMODAudioDevice create sound in memory", CREATE_IN_MEMORY_SIG);
    if (create_in_memory == nullptr) {
        return false;
    }

    void* create_sound{nullptr};
    constexpr std::string_view CREATE_SOUND_EXPORT{
        // look at how they mangled my boy...
        "?createSound@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDIPAUFMOD_CREATESOUNDEXINFO@@PAPAVSound@2@@Z"
    };
    const bool created = hook::create_export(
        L"fmodex",
        CREATE_SOUND_EXPORT,
        &create_sound_hook,
        &_fn_create_sound,
        &create_sound
    );
    if (!created || !hook::enable(create_sound)) {
        return false;
    }
    BLCORE_INFO("hooked FMOD::System::createSound at {}", create_sound);

    const bool installed = hook::install(
        "UFMODAudioDevice create sound in memory",
        create_in_memory,
        &create_in_memory_hook,
        &_fn_create_in_memory
    );
    if (!installed) {
        return false;
    }

    return true;
}

}  // namespace bltrim
