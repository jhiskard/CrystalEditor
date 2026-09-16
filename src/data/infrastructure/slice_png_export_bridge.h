#pragma once

#include <cstdint>

namespace data::infrastructure {

void DownloadSlicePng(
    const uint8_t* data,
    int width,
    int height,
    const char* filename,
    int nameLength);

} // namespace data::infrastructure
