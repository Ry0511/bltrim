#ifndef BLTRIM_MP3_SOUND_CACHE_H
#define BLTRIM_MP3_SOUND_CACHE_H

#include "blcore/blcore.h"

#include <cstdint>
#include <span>
#include <unordered_map>
#include <vector>

namespace bltrim {

class SoundCache {
   public:
    void open(const blcore::fs::path& path, uint32_t quality);

    [[nodiscard]] std::vector<uint8_t> find(uint64_t hash) const;
    void append(uint64_t hash, std::span<const uint8_t> mp3);

   private:
    struct Slot {
        uint64_t offset;
        uint64_t size;
    };

    void build_index();

    blcore::fs::path m_Path;
    std::unordered_map<uint64_t, Slot> m_Index;
};

}  // namespace bltrim

#endif  // BLTRIM_MP3_SOUND_CACHE_H
