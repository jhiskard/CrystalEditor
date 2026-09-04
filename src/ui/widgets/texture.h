/**
 * @file texture.h
 * @brief Image pixel buffer를 OpenGL/WebGL texture resource로 변환하는 wrapper를 선언한다.
 *
 * @details Texture는 GL_TEXTURE_2D object id, texture size, upload format을 소유한다.
 * Toolbar icon rendering에서는 Image::New()로 읽은 PNG data를 Texture::New()로 GPU에 올린 뒤
 * ImGui::ImageButton()에서 texture id를 사용한다.
 *
 * @warning OpenGL context가 생성된 뒤에 Texture를 만들어야 하며, context가 파괴된 뒤 destructor가
 * glDeleteTextures()를 호출하지 않도록 수명 순서를 확인해야 한다.
 */
#pragma once

#include "../../macro/ptr_macro.h"
#include "image.h"

// GLFW
#define GLFW_INCLUDE_ES3    // Include OpenGL ES 3.0 headers
#define GLFW_INCLUDE_GLEXT  // Include to OpenGL ES extension headers
#include <GLFW/glfw3.h>

DECLARE_PTR(Texture)
/**
 * @brief GL_TEXTURE_2D resource를 RAII 방식으로 관리한다.
 *
 * @details createTexture()에서 texture object를 만들고 기본 filter/wrap 상태를 설정한 뒤,
 * setTextureFromImage()에서 Image의 pixel data를 GPU로 업로드한다.
 *
 * @note 이 클래스는 image file을 직접 읽지 않는다. file I/O와 CPU buffer 소유권은 Image가 담당한다.
 */
class Texture {
public:
    /**
     * @brief Image 객체의 pixel data로 Texture를 생성한다.
     *
     * @param[in] image 업로드할 source image. nullptr가 아니어야 하며 data가 유효해야 한다.
     * @return 생성된 TextureUPtr.
     *
     * @pre 현재 thread에 유효한 OpenGL/WebGL context가 바인딩되어 있어야 한다.
     */
    static TextureUPtr New(const Image* image);

    /**
     * @brief GL texture object를 삭제한다.
     */
    ~Texture();

    /**
     * @brief OpenGL texture id를 반환한다.
     *
     * @return glGenTextures()로 생성된 GL texture object id.
     */
    uint32_t Get() const { return m_Texture; }
    /**
     * @brief texture width를 pixel 단위로 반환한다.
     */
    int32_t GetWidth() const { return m_Width; }
    /**
     * @brief texture height를 pixel 단위로 반환한다.
     */
    int32_t GetHeight() const { return m_Height; }

    /**
     * @brief 이 texture를 GL_TEXTURE_2D target에 bind한다.
     */
    void Bind() const;

private:
    Texture() = default;

    /// @name OpenGL texture state
    /// @{
    uint32_t m_Texture { 0 };
    int32_t m_Width { 0 };
    int32_t m_Height { 0 };
    uint32_t m_Format { GL_RGBA };
    uint32_t m_Type { GL_UNSIGNED_BYTE };
    /// @}

    /**
     * @brief 현재 bind된 GL_TEXTURE_2D의 min/mag filter를 설정한다.
     */
    void setFilter(uint32_t minFilter, uint32_t magFilter) const;    
    /**
     * @brief 현재 bind된 GL_TEXTURE_2D의 S/T wrap mode를 설정한다.
     */
    void setWrap(uint32_t sWrap, uint32_t tWrap) const;
    /**
     * @brief GL texture object를 생성하고 기본 sampler 상태를 설정한다.
     */
    void createTexture();
    /**
     * @brief Image의 pixel data를 현재 texture object에 업로드한다.
     */
    void setTextureFromImage(const Image* image);
};
