/**
 * @file chgcar_parser.h
 * @brief VASP CHGCAR 파일의 구조 block과 volumetric density block을 파싱하는 ChgcarParser를 선언한다.
 *
 * @details ChgcarParser는 POSCAR/CONTCAR와 같은 VASP 구조 header를 먼저 읽고, 이어지는 charge
 * density, spin density, non-collinear magnetization block을 volumetric field로 정규화한다.
 * FileLoader는 이 결과를 AtomsSceneRuntime와 ChargeDensityUI 적용 단계로 넘기며, 이 parser는 파일
 * 선택 UI나 VTK dataset 생성을 담당하지 않는다.
 *
 * @warning CHGCAR block 순서나 normalization 정책을 바꾸면 FileLoader::ApplyChgcarParseResult(),
 * AtomsSceneRuntime::LoadChgcarParsedData(), ChargeDensityUI grid entry 생성, magnetization arrow
 * renderer의 component 이름 규칙을 함께 확인해야 한다.
 */
#pragma once

#include "grid_coordinate_convention.h"

#include <array>
#include <functional>
#include <istream>
#include <string>
#include <vector>

namespace atoms {
namespace infrastructure {

/**
 * @brief CHGCAR 구조/전하밀도/magnetization 데이터를 공통 parse result로 변환하는 stateless parser.
 *
 * @details public parse API는 파일 경로 또는 문자열을 입력으로 받고, 내부적으로
 * VaspStructureParser를 통해 구조 block을 읽은 뒤 density block을 순차적으로 파싱한다.
 * VASP file order로 들어온 volumetric values는 renderer/UI가 쓰는 내부 order로 재배열된다.
 */
class ChgcarParser {
public:
    /**
     * @brief 긴 CHGCAR parsing 중 progress를 보고하는 callback.
     *
     * @param[in] progress 0.0~1.0 범위의 파일 읽기 진행률.
     */
    using ProgressCallback = std::function<void(float)>;

    /**
     * @brief 하나의 volumetric scalar field block.
     *
     * @details 첫 block은 보통 total charge density이고, 두 번째 block은 collinear spin의
     * magnetization density이다. non-collinear CHGCAR에서는 sigma_1/2/3 magnetization block이
     * 이어질 수 있다.
     */
    struct VolumetricBlock {
        std::string label; ///< UI와 renderer에서 구분할 block label.
        std::array<int, 3> gridShape = {0, 0, 0}; ///< nx, ny, nz grid shape.
        std::vector<float> density; ///< 내부 order로 재배열되고 volume-normalized된 scalar values.
        float minValue = 0.0f; ///< density 최솟값.
        float maxValue = 0.0f; ///< density 최댓값.
    };

    /**
     * @brief VASP augmentation occupancy section을 보존하는 block.
     *
     * @details augmentation line은 charge density grid가 아니므로 renderer에 직접 쓰지 않는다.
     * 다음 grid shape line이 나오기 전까지의 non-grid line을 보존해 parser가 block boundary를
     * 잃지 않도록 한다.
     */
    struct AugmentationBlock {
        size_t afterVolumetricBlockIndex = 0; ///< 이 augmentation이 뒤따르는 volumetric block index.
        bool isImaginary = false; ///< imaginary augmentation marker가 포함되었는지 여부.
        std::vector<std::string> lines; ///< 원본 augmentation text line.
    };

    /**
     * @brief CHGCAR 전체 parse 결과.
     *
     * @details 구조 정보는 VaspStructureParser 결과를 그대로 담고, volumetricBlocks에는 파일에서 읽은
     * charge/magnetization field가 label과 함께 저장된다. gridShape/density/minValue/maxValue와
     * spinDensity는 기존 적용 코드와 호환하기 위한 legacy 대표 필드이다.
     */
    struct ParseResult {
        bool success = false; ///< true이면 구조와 하나 이상의 volumetric block을 적용할 수 있다.
        std::string errorMessage; ///< 실패 시 FileLoader popup/log에 전달할 메시지.

        std::string systemName; ///< VASP system/comment line.
        float scale = 1.0f; ///< POSCAR style scale factor.
        float lattice[3][3] = {}; ///< scale 적용 후 lattice vector.
        float gridOrigin[3] = {0.0f, 0.0f, 0.0f}; ///< CHGCAR grid origin. 현재는 원점 기준이다.
        GridCoordinateConvention coordinateConvention =
            GridCoordinateConvention::PeriodicPoint; ///< VASP volumetric grid sample convention.

        std::vector<std::string> elements; ///< element symbol 목록.
        std::vector<int> atomCounts; ///< element별 atom count.
        std::vector<std::array<float, 3>> positions; ///< atom 좌표. isDirect에 따라 Direct 또는 Cartesian 의미.
        bool isDirect = true; ///< positions 좌표계가 Direct인지 여부.

        std::array<int, 3> gridShape = {0, 0, 0}; ///< 대표 charge density grid shape.
        std::vector<float> density; ///< 대표 charge density values.
        float minValue = 0.0f; ///< 대표 charge density 최솟값.
        float maxValue = 0.0f; ///< 대표 charge density 최댓값.

        bool hasSpinPolarization = false; ///< collinear spin block에서 spin_up/down 파생 block을 만들었는지 여부.
        std::vector<float> spinDensity; ///< legacy magnetization density field.

        std::vector<VolumetricBlock> volumetricBlocks; ///< charge/magnetization/derived spin field 목록.
        std::vector<AugmentationBlock> augmentationBlocks; ///< grid 사이 augmentation text block 목록.
    };

    /**
     * @brief 파일 경로에서 CHGCAR를 파싱한다.
     *
     * @param[in] filePath 읽을 CHGCAR 파일 경로.
     * @param[in] progressCallback 선택 progress callback.
     * @return 구조와 volumetric field parse 결과.
     */
    static ParseResult parse(const std::string& filePath, ProgressCallback progressCallback = nullptr);

    /**
     * @brief 메모리 문자열에서 CHGCAR 내용을 파싱한다.
     *
     * @param[in] content CHGCAR text.
     * @return 구조와 volumetric field parse 결과.
     *
     * @note test fixture나 이미 메모리에 올라온 payload를 검증할 때 사용하는 경로이다.
     */
    static ParseResult parseFromString(const std::string& content);

private:
    /**
     * @brief stream 앞쪽의 VASP 구조 block을 ParseResult 구조 필드로 복사한다.
     */
    static bool parseStructureBlock(std::istream& stream, ParseResult& result);

    /**
     * @brief 구조 block 뒤의 CHGCAR volumetric density block들을 순차적으로 파싱한다.
     *
     * @param[in,out] stream 구조 block 이후 위치에 놓인 입력 stream.
     * @param[in,out] result density와 augmentation 결과를 채울 parse result.
     * @param[in] progressCallback 선택 progress callback.
     * @param[in] totalSize 파일 기반 progress 계산에 사용할 전체 크기. 문자열 parser에서는 0이다.
     * @return 하나 이상의 volumetric block을 읽으면 true.
     */
    static bool parseDensityData(std::istream& stream,
                                 ParseResult& result,
                                 const ProgressCallback& progressCallback = nullptr,
                                 std::streampos totalSize = 0);
};

} // namespace infrastructure
} // namespace atoms
