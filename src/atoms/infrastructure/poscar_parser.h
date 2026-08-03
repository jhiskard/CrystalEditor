/**
 * @file poscar_parser.h
 * @brief POSCAR/CONTCAR 입력을 VASP 구조 파서로 위임하는 wrapper 파서 선언.
 *
 * @details 실제 POSCAR 문법 처리(scale factor, lattice, 원소/count, 좌표계,
 * Selective dynamics 등)는 VaspStructureParser가 담당한다. 이 클래스는 파일 경로와
 * 문자열 입력을 같은 ParseResult 형태로 감싸 FileIOManager가 사용할 수 있게 한다.
 */
#pragma once

#include "vasp_structure_parser.h"

#include <string>

namespace atoms {
namespace infrastructure {

/**
 * @brief POSCAR/CONTCAR 파일 또는 문자열 입력을 VaspStructureParser로 전달하는 무상태 유틸리티.
 */
class PoscarParser {
public:
    /**
     * @brief POSCAR wrapper 파싱 결과.
     */
    struct ParseResult {
        /// 파싱 성공 여부.
        bool success = false;

        /// 파일 열기 실패 또는 VASP 구조 파싱 실패 시의 진단 메시지.
        std::string errorMessage;

        /// VaspStructureParser가 반환한 구조 데이터.
        VaspStructure structure;
    };

    /**
     * @brief 파일 경로의 POSCAR/CONTCAR 내용을 파싱한다.
     * @param filePath 읽을 POSCAR/CONTCAR 파일 경로.
     * @return 파일 열기와 VASP 구조 파싱 결과.
     */
    static ParseResult parse(const std::string& filePath);

    /**
     * @brief 문자열 내용을 POSCAR/CONTCAR 구조로 파싱한다.
     * @param content POSCAR/CONTCAR 전체 내용 또는 구조 블럭 문자열.
     * @return VASP 구조 파싱 결과.
     */
    static ParseResult parseFromString(const std::string& content);
};

} // namespace infrastructure
} // namespace atoms
