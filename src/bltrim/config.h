#ifndef BLTRIM_CONFIG_H
#define BLTRIM_CONFIG_H

#include "blcore/blcore.h"

#include <toml++/toml.hpp>

#include <cstdint>
#include <string_view>

namespace bltrim {

class Config {
   public:
    Config() = default;
    ~Config() = default;

    explicit Config(const blcore::fs::path& path);

    [[nodiscard]] bool enable_stack_reserve_size() const;
    [[nodiscard]] uint32_t stack_reserve_size_mb() const;
    [[nodiscard]] bool enable_sound_recompression() const;
    [[nodiscard]] uint32_t sound_recompression_quality() const;
    [[nodiscard]] float sound_recompression_min_duration() const;

   private:
    toml::table m_Table;

    template <typename T>
    [[nodiscard]] T get(std::string_view path, T fallback) const;
};

}  // namespace bltrim

#endif  // BLTRIM_CONFIG_H
