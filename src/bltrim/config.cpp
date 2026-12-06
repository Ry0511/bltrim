#include "bltrim/config.h"

#include "blcore/blcore.h"
#include "blcore/util/logging.h"

#include <optional>
#include <string_view>

namespace bltrim {

namespace fs = blcore::fs;

namespace {

void warn_invalid(std::string_view field) {
    BLCORE_WARN("invalid value for field {}, using default instead", field);
}

}  // namespace

Config::Config(const fs::path& path) {
    if (!fs::exists(path)) {
        return;
    }

    try {
        m_Table = toml::parse_file(path.wstring());
    } catch (const toml::parse_error& error) {
        BLCORE_ERROR(
            "failed to parse config file; {}: {}",
            error.source().begin.line,
            error.description()
        );
    }
}

bool Config::enable_stack_reserve_size() const {
    return get("bltrim.enable_stack_reserve_size", true);
}

uint32_t Config::stack_reserve_size_mb() const {
    constexpr uint32_t DEFAULT_MB{1};
    constexpr uint32_t MIN_MB{1};
    constexpr uint32_t MAX_MB{5};

    const uint32_t value = get("bltrim.stack_reserve_size_mb", DEFAULT_MB);
    if (value >= MIN_MB && value <= MAX_MB) {
        return value;
    }

    warn_invalid("bltrim.stack_reserve_size_mb");
    return DEFAULT_MB;
}

bool Config::enable_sound_recompression() const {
    return get("bltrim.enable_sound_recompression", true);
}

uint32_t Config::sound_recompression_quality() const {
    constexpr uint32_t DEFAULT_QUALITY{5};
    constexpr uint32_t MAX_QUALITY{9};

    const uint32_t value = get("bltrim.sound_recompression_quality", DEFAULT_QUALITY);
    if (value <= MAX_QUALITY) {
        return value;
    }

    warn_invalid("bltrim.sound_recompression_quality");
    return DEFAULT_QUALITY;
}

float Config::sound_recompression_min_duration() const {
    constexpr float DEFAULT_SECONDS{2.0F};

    const float value = get("bltrim.sound_recompression_min_duration", DEFAULT_SECONDS);
    if (value >= 0.0F) {
        return value;
    }

    warn_invalid("bltrim.sound_recompression_min_duration");
    return DEFAULT_SECONDS;
}

template <typename T>
T Config::get(std::string_view path, T fallback) const {
    const auto node = m_Table.at_path(path);

    if (!node) {
        return fallback;
    }

    if (const std::optional<T> value = node.value<T>(); value.has_value()) {
        return *value;
    }

    warn_invalid(path);
    return fallback;
}

}  // namespace bltrim
