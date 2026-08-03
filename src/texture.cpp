/**
 * @file texture.cpp
 * @brief Image buffer를 GL_TEXTURE_2D로 업로드하고 texture resource 수명을 관리한다.
 *
 * @details Toolbar icon 등 UI bitmap resource를 WebGL/OpenGL texture로 변환한다. 생성 시 filter,
 * wrap mode, mipmap을 설정하며, destructor에서 glDeleteTextures()로 GPU resource를 해제한다.
 *
 * @warning Texture::New()는 image nullptr를 검사하지 않는다. 호출자는 Image::New() 실패 여부를 먼저
 * 확인해야 한다.
 */
#include "texture.h"


TextureUPtr Texture::New(const Image* image) {
    TextureUPtr texture = TextureUPtr(new Texture());
    texture->createTexture();
    texture->setTextureFromImage(image);
    return std::move(texture);
}

Texture::~Texture() {
    if (m_Texture) {
        glDeleteTextures(1, &m_Texture);
    }
}

void Texture::Bind() const {
    glBindTexture(GL_TEXTURE_2D, m_Texture);
}

void Texture::setFilter(uint32_t minFilter, uint32_t magFilter) const {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter);
}

void Texture::setWrap(uint32_t sWrap, uint32_t tWrap) const {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, sWrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, tWrap);
}

void Texture::createTexture() {
    glGenTextures(1, &m_Texture);
    Bind();
    // Mipmap을 사용하려면 min filter가 mipmap filter 계열이어야 한다.
    setFilter(GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR);
    setWrap(GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);
}

void Texture::setTextureFromImage(const Image* image) {
    GLenum format = GL_RGBA;
    switch (image->GetChannelCount()) {
    case 1:
        format = GL_RED;
        break;
    case 2:
        format = GL_RG;
        break;
    case 3:
        format = GL_RGB;
        break;
    default:
        break;
    }

    m_Width = image->GetWidth();
    m_Height = image->GetHeight();
    m_Format = format;  // Internal format and image format should be identical for WebGL.
    m_Type = GL_UNSIGNED_BYTE;

    // CPU image data를 현재 bind된 GL texture object로 복사한다.
    glTexImage2D(GL_TEXTURE_2D,
        0, m_Format, m_Width, m_Height,  // Describe data on GPU. 0: Mipmap level
        0, format, m_Type, image->GetData());  // Describe data on CPU. 0: Border size

    // 축소 표시 품질을 위해 mipmap chain을 생성한다.
    glGenerateMipmap(GL_TEXTURE_2D);
}
