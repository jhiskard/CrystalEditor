#pragma once

#include "common/colormap.h"

namespace mesh::domain {

enum class VolumeRenderMode {
    Surface = 0,
    Volume = 1
};

using VolumeColorPreset = common::ColorMapPreset;

enum class VolumeQuality {
    Low = 0,
    Medium = 1,
    High = 2
};

}  // namespace mesh::domain
