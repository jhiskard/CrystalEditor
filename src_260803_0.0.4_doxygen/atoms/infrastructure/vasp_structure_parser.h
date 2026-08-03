/**
 * @file vasp_structure_parser.h
 * @brief POSCAR/CONTCAR 계열 VASP 구조 파일을 내부 구조 데이터로 변환하는 파서 선언.
 */
#pragma once

#include <array>
#include <istream>
#include <string>
#include <vector>

namespace atoms {
namespace infrastructure {

/**
 * @brief VASP 구조 블럭에서 추출한 격자, 원소, 원자 좌표 정보.
 *
 * POSCAR/CONTCAR 본문과 CHGCAR의 구조 영역을 공통으로 표현한다. 파싱 실패 시
 * `success`는 false로 유지되고 `errorMessage`에 실패 원인이 기록된다.
 */
struct VaspStructure {
    /// 파싱 성공 여부.
    bool success = false;

    /// 실패 시 사용자에게 전달할 진단 메시지.
    std::string errorMessage;

    /// POSCAR 첫 줄의 시스템 이름 또는 설명 문자열.
    std::string systemName;

    /// POSCAR 배율 줄의 첫 번째 값. 음수이면 목표 셀 부피 의미를 보존한다.
    float scale = 1.0f;

    /// Cartesian 좌표와 격자에 적용되는 축별 배율.
    std::array<float, 3> coordinateScale = {1.0f, 1.0f, 1.0f};

    /// 배율 적용이 끝난 3x3 격자 벡터.
    float lattice[3][3] = {};

    /// 원소 또는 종(species) 이름 목록. VASP 4 형식에서는 제목에서 추론된다.
    std::vector<std::string> elements;

    /// `elements`와 같은 순서로 대응되는 원자 개수 목록.
    std::vector<int> atomCounts;

    /// 파일에 기록된 원자 좌표. Direct이면 분율 좌표, Cartesian이면 배율 적용 좌표다.
    std::vector<std::array<float, 3>> positions;

    /// 좌표계가 Direct 계열이면 true, Cartesian/Kartesian 계열이면 false.
    bool isDirect = true;

    /// Selective dynamics 줄이 존재했는지 여부.
    bool hasSelectiveDynamics = false;
};

/**
 * @brief VASP 구조 파일의 구조 영역을 파싱하고 형식을 판별하는 무상태 유틸리티.
 */
class VaspStructureParser {
public:
    /**
     * @brief 스트림에서 POSCAR/CONTCAR 형식의 구조 데이터를 파싱한다.
     * @param stream 읽을 입력 스트림.
     * @return 파싱 결과와 구조 데이터.
     */
    static VaspStructure parse(std::istream& stream);

    /**
     * @brief 문자열 내용을 POSCAR/CONTCAR 구조 데이터로 파싱한다.
     * @param content 파일 전체 내용 또는 구조 블럭 문자열.
     * @return 파싱 결과와 구조 데이터.
     */
    static VaspStructure parseFromString(const std::string& content);

    /**
     * @brief 스트림 내용이 POSCAR/CONTCAR 구조로 해석 가능한지 확인한다.
     * @param stream 검사할 입력 스트림. 가능한 경우 원래 읽기 위치로 복원된다.
     * @return 구조 파싱에 성공하면 true.
     */
    static bool looksLikePoscar(std::istream& stream);

    /**
     * @brief 파일 경로의 내용이 POSCAR/CONTCAR 구조로 해석 가능한지 확인한다.
     * @param filePath 검사할 파일 경로.
     * @return 파일을 열고 구조 파싱에 성공하면 true.
     */
    static bool looksLikePoscarFile(const std::string& filePath);
};

} // namespace infrastructure
} // namespace atoms
