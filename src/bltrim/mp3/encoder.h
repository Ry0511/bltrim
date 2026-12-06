#ifndef BLTRIM_MP3_ENCODER_H
#define BLTRIM_MP3_ENCODER_H

#include <cstdint>
#include <span>
#include <vector>

namespace bltrim {

[[nodiscard]] std::vector<uint8_t> ogg_to_mp3(std::span<const uint8_t> ogg, uint32_t quality);

}  // namespace bltrim

#endif  // BLTRIM_MP3_ENCODER_H
