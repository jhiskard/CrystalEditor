/**
 * @file image.cpp
 * @brief stb_image 기반 image file loading과 pixel buffer 해제를 구현한다.
 *
 * @details Toolbar icon 등 작은 bitmap resource를 Image 객체로 읽어 들이고, Texture가 사용할 수 있는
 * width, height, channel count, raw pixel pointer를 제공한다. GPU upload는 이 파일에서 수행하지 않는다.
 *
 * @warning STB_IMAGE_IMPLEMENTATION은 하나의 translation unit에서만 정의되어야 한다.
 */
#include "image.h"
#include "../../config/log_config.h"

// stb_image
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>


Image::~Image() {
    if (m_Data) {
        stbi_image_free(m_Data);
        m_Data = nullptr;
    }
}

ImageUPtr Image::New(const char* filePath, bool flipVertical) {
    ImageUPtr image = ImageUPtr(new Image());
    if (!image->loadWithStb(filePath, flipVertical)) {
        return nullptr;
    }
    return std::move(image);
}

bool Image::loadWithStb(const char* filepath, bool flipVertical) {
    stbi_set_flip_vertically_on_load(flipVertical);
    m_Data = stbi_load(filepath, &m_Width, &m_Height, &m_ChannelCount, 0);

    if (!m_Data) {
        SPDLOG_ERROR("failed to load image: {}", filepath);
        return false;
    }
    return true;
}
