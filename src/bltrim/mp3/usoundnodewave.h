#ifndef BLTRIM_MP3_USOUNDNODEWAVE_H
#define BLTRIM_MP3_USOUNDNODEWAVE_H

#include "blcore/blcore.h"
#include "blcore/ue3/mapping/field.h"
#include "blcore/ue3/mapping/layout.h"
#include "blcore/ue3/uobject/uobject.h"

#include <cstdint>

namespace blcore::bl1 {

struct USoundNodeWave {
    using Flags = ue3::Field<uint32_t, 0x50>;
    using Duration = ue3::Field<float, 0x78>;
};

}  // namespace blcore::bl1

namespace bltrim {

struct USoundNodeWave : blcore::ue3::UObject {
    BLCORE_MAPPED_CLASS(USoundNodeWave)

    BLCORE_UE3_FIELD(Flags)
    BLCORE_UE3_FIELD(Duration)
};

}  // namespace bltrim

#endif  // BLTRIM_MP3_USOUNDNODEWAVE_H
