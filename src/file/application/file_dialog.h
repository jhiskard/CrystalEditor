/**
 * @file file_dialog.h
 * @brief structure file dialog port를 선언한다.
 *
 * @details browser와 host별 file selection은 infrastructure adapter에 남긴다.
 * 이후 file use case가 FileLoader dialog helper를 직접 호출하지 않도록 하기 위한
 * 전환기 interface이다.
 */
#pragma once

namespace file::application {

class IFileDialog {
public:
    virtual ~IFileDialog() = default;

    virtual void OpenStructureFileDialog() = 0;
};

} // namespace file::application
