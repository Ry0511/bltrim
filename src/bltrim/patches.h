#ifndef BLTRIM_PATCHES_H
#define BLTRIM_PATCHES_H

#include "bltrim/config.h"

namespace bltrim {

bool install_thread_stack_limit(const Config& config);

bool install_sound_recompression(const Config& config);

}  // namespace bltrim

#endif  // BLTRIM_PATCHES_H
