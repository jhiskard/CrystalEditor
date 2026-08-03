/**
 * @file poscar_parser.cpp
 * @brief POSCAR/CONTCAR 파일 또는 문자열 입력을 VaspStructureParser로 연결하는 wrapper 구현.
 */
#include "poscar_parser.h"

#include <fstream>
#include <sstream>

namespace atoms {
namespace infrastructure {

PoscarParser::ParseResult PoscarParser::parse(const std::string& filePath) {
    ParseResult result;

    // 파일 입력 wrapper는 파일 열기 실패를 자체 오류로 기록하고, 문법 처리는 VASP 구조 파서에 맡긴다.
    std::ifstream file(filePath);
    if (!file.is_open()) {
        result.errorMessage = "Failed to open file: " + filePath;
        return result;
    }

    result.structure = VaspStructureParser::parse(file);
    result.success = result.structure.success;
    result.errorMessage = result.structure.errorMessage;
    return result;
}

PoscarParser::ParseResult PoscarParser::parseFromString(const std::string& content) {
    ParseResult result;

    // 문자열 입력도 스트림으로 감싸 파일 입력과 동일한 VASP 구조 파싱 규칙을 공유한다.
    std::istringstream stream(content);
    result.structure = VaspStructureParser::parse(stream);
    result.success = result.structure.success;
    result.errorMessage = result.structure.errorMessage;
    return result;
}

} // namespace infrastructure
} // namespace atoms
