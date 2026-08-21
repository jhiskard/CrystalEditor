/**
 * @file structure_export_formatter.h
 * @brief structure export text formatter를 선언한다.
 *
 * @details Phase 5 책임 분리: XSF/CIF/MOL text 직렬화와 파일명 생성 규칙을 FileLoader에서
 * application 경계로 옮긴다. 출력 문자열 형식은 Phase 4와 동일하게 유지한다.
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace file::application {

/**
 * @brief export text를 만들 때 필요한 atom symbol과 Cartesian position snapshot.
 */
struct ExportAtom {
    std::string symbol; ///< 원소 기호.
    float position[3] {0.0f, 0.0f, 0.0f}; ///< Cartesian 좌표.
};

/**
 * @brief XSF/CIF/MOL export formatter가 공유하는 단일 structure snapshot.
 */
struct ExportData {
    std::string name; ///< export 기본 파일명과 CIF data block 이름.
    int32_t structureId = -1; ///< 현재 structure id.
    float cell[3][3] {
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f}
    }; ///< unit cell matrix. cell이 없으면 identity를 사용한다.
    bool hasCell = false; ///< source scene에 unit cell이 있는지 여부.
    std::vector<ExportAtom> atoms; ///< ORIGINAL atom snapshot.
};

/**
 * @brief path separator 뒤의 확장자만 제거해 export 기본 파일명을 만든다.
 */
std::string TrimExtension(const std::string& name);

/**
 * @brief 확장자 앞 점 유무와 빈 기본명을 보정해 최종 export 파일명을 만든다.
 */
std::string MakeExportFileName(const std::string& baseName, const char* extension);

/**
 * @brief ExportData를 XSF CRYSTAL/PRIMVEC/PRIMCOORD text로 직렬화한다.
 */
std::string BuildXsfContent(const ExportData& data);

/**
 * @brief ExportData를 minimal P1 CIF text로 직렬화한다.
 */
std::string BuildCifContent(const ExportData& data);

/**
 * @brief ExportData를 bond 정보가 없는 MDL MOL V2000 text로 직렬화한다.
 */
std::string BuildMolContent(const ExportData& data);

} // namespace file::application
