/**
 * @file image.h
 * @brief stb_image로 로드한 CPU-side image buffer를 소유하는 wrapper를 선언한다.
 *
 * @details Image는 toolbar icon처럼 GPU texture로 올리기 전의 원본 pixel data를 보관한다.
 * 파일 로딩과 stb_image buffer 해제만 담당하며, OpenGL texture 생성과 sampler 상태 설정은
 * Texture 클래스가 담당한다.
 *
 * @warning Image::New()는 파일 로드 실패 시 nullptr를 반환한다. 호출자는 Texture::New()에
 * 전달하기 전에 반환값을 확인해야 한다.
 */
#pragma once

#include "../../macro/ptr_macro.h"

// Standard library
#include <memory>
#include <string>

DECLARE_PTR(Image)
/**
 * @brief stb_image가 반환한 pixel buffer와 image metadata를 RAII 방식으로 관리한다.
 *
 * @details 생성은 New() factory를 통해서만 수행하고, 성공한 경우 m_Data가 stb_image 소유 규칙에
 * 맞는 buffer를 가리킨다. destructor에서 stbi_image_free()로 buffer를 해제한다.
 *
 * @note 이 클래스는 GPU resource를 만들지 않는다. Texture::New()가 Image의 data/size/channel 정보를
 * 읽어 GL_TEXTURE_2D로 업로드한다.
 */
class Image {
public:
    /**
     * @brief image file을 읽어 Image 객체를 생성한다.
     *
     * @param[in] filePath 로드할 image file path. WASM 실행 시에는 virtual filesystem 기준 경로다.
     * @param[in] flipVertical true이면 stb_image가 로드한 pixel row를 상하 반전한다.
     * @return 로드 성공 시 ImageUPtr, 실패 시 nullptr.
     *
     * @warning 반환된 Image의 pixel data는 Image 객체 수명 동안만 유효하다.
     */
    static ImageUPtr New(const char* filePath, bool flipVertical = true);

    /**
     * @brief stb_image로 할당된 pixel buffer를 해제한다.
     */
    ~Image();

    /**
     * @brief image pixel buffer의 시작 주소를 반환한다.
     *
     * @return 8-bit channel pixel data pointer. 로드 실패 객체는 생성되지 않으므로 일반적으로 nullptr가 아니다.
     */
    const uint8_t* GetData() const { return m_Data; }
    /**
     * @brief image width를 pixel 단위로 반환한다.
     */
    int32_t GetWidth() const { return m_Width; }
    /**
     * @brief image height를 pixel 단위로 반환한다.
     */
    int32_t GetHeight() const { return m_Height; }
    /**
     * @brief image channel count를 반환한다.
     *
     * @return 1, 2, 3, 4 등의 channel count. Texture에서 OpenGL format 결정에 사용한다.
     */
    int32_t GetChannelCount() const { return m_ChannelCount; }

private:
    Image() = default;

    /// @name Loaded image state
    /// @{
    // Texture upload에는 2의 거듭제곱 크기가 가장 효율적이지만, 실제 크기는 원본 image를 따른다.
    int32_t m_Width { 0 };
    int32_t m_Height { 0 };
    int32_t m_ChannelCount { 0 };
    uint8_t* m_Data { nullptr };
    /// @}

    /**
     * @brief stb_image를 사용해 file을 읽고 m_Data와 metadata를 채운다.
     *
     * @param[in] filepath 로드할 image file path.
     * @param[in] flipVertical texture coordinate convention에 맞춰 상하 반전할지 여부.
     * @return 로드 성공 여부.
     *
     * @warning stbi_set_flip_vertically_on_load()는 stb_image의 전역 설정에 영향을 준다.
     */
    bool loadWithStb(const char* filepath, bool flipVertical);
};
