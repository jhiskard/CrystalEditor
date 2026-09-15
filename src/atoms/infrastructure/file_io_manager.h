/**
 * @file file_io_manager.h
 * @brief atomistic structure 파일과 XSF volumetric grid를 공통 import 결과로 변환하는 FileIOManager를 선언한다.
 *
 * @details FileIOManager는 FileLoader의 format별 parser 호출을 받아 XSF, POSCAR/CONTCAR,
 * CIF, MOL, FDF 구조 파일을 공통 ParseResult로 정규화하고, XSF DATAGRID_3D block은
 * Grid3DParseResult로 변환한다. 구조 결과는 AtomsSceneRuntime의 atom/cell 생성 경로로 전달되고,
 * grid 결과는 FileLoader/ChargeDensityUI가 mesh와 charge density entry로 적용한다.
 *
 * @warning 새 파일 포맷이나 grid 좌표 convention을 추가하면 FileLoader의 routing/apply callback,
 * AtomsSceneRuntime 적용 함수, ChargeDensityUI grid entry 생성 경로를 함께 확인해야 한다.
 */
#pragma once

#include "grid_coordinate_convention.h"

#include <chrono>
#include <cstdint>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

class AtomsSceneRuntime;

namespace atoms {
namespace infrastructure {

/**
 * @brief 구조 파일 parser 결과를 AtomsSceneRuntime가 소비할 수 있는 공통 형태로 정규화하는 manager.
 *
 * @details 이 클래스는 파일 선택, background thread 생성, viewer actor 등록을 담당하지 않는다.
 * FileLoader가 선택한 파일 경로를 넘기면, FileIOManager는 format별 세부 문법을 읽어 cell vector와
 * Cartesian atom 목록 또는 volumetric grid 묶음을 반환한다. 일부 legacy helper는 ParseResult를
 * 곧바로 AtomsSceneRuntime에 적용하는 초기화 경로도 제공한다.
 *
 * @note CHGCAR처럼 구조와 field가 함께 있는 포맷은 ChgcarParser가 별도로 담당한다.
 */
class FileIOManager {
public:
    /**
     * @brief 구조 parser가 반환하는 원자 하나의 symbol과 Cartesian 좌표.
     */
    struct AtomData {
        std::string symbol; ///< 원소 기호. 알 수 없는 원소는 일반적으로 "X"를 사용한다.
        float position[3]; ///< Cartesian 좌표.

        /**
         * @brief 원소 기호와 Cartesian 좌표로 AtomData를 만든다.
         */
        AtomData(const std::string& sym, float x, float y, float z)
            : symbol(sym) {
            position[0] = x;
            position[1] = y;
            position[2] = z;
        }
    };

    /**
     * @brief XSF/POSCAR/CIF/MOL/FDF 구조 import가 공유하는 parser 결과.
     *
     * @details cellVectors는 parser가 명시 cell을 찾지 못하는 포맷에서 identity로 시작한다.
     * atoms는 AtomsSceneRuntime가 그대로 atom sphere 생성에 사용할 Cartesian 좌표 목록이다.
     */
    struct ParseResult {
        bool success; ///< true이면 cellVectors와 atoms를 적용할 수 있다.
        float cellVectors[3][3]; ///< real-space lattice vector 3개.
        std::vector<AtomData> atoms; ///< Cartesian atom 목록.
        std::string errorMessage; ///< 실패 시 사용자 popup/log에 전달할 메시지.

        /**
         * @brief 실패 상태와 identity cell 기본값으로 초기화한다.
         */
        ParseResult() : success(false) {
            for (int i = 0; i < 3; i++) {
                for (int j = 0; j < 3; j++) {
                    cellVectors[i][j] = (i == j) ? 1.0f : 0.0f;
                }
            }
        }
    };

    /**
     * @brief 단일 XSF DATAGRID_3D block의 scalar field와 geometry.
     *
     * @details FileLoader는 vectors가 축 정렬이면 vtkImageData로, 기울어진 cell이면 vtkStructuredGrid
     * 또는 resampled image data로 변환한다.
     */
    struct Grid3DResult {
        std::string label; ///< DATAGRID_3D label. 없으면 FileLoader에서 보정될 수 있다.
        int dims[3] { 0, 0, 0 }; ///< i/j/k 방향 grid sample 개수.
        float origin[3] { 0.0f, 0.0f, 0.0f }; ///< grid origin.
        float vectors[3][3] { {0.0f, 0.0f, 0.0f},
                              {0.0f, 0.0f, 0.0f},
                              {0.0f, 0.0f, 0.0f} }; ///< grid axis vector 3개.
        GridCoordinateConvention coordinateConvention =
            GridCoordinateConvention::CellCentered; ///< values가 cell 내부 어느 위치를 나타내는지.
        std::vector<float> values; ///< scalar values. 크기는 dims[0] * dims[1] * dims[2]여야 한다.
    };

    /**
     * @brief 하나의 logical grid를 high/medium/low 품질 값으로 묶은 결과.
     *
     * @details FileLoader는 high dataset을 기본 mesh로 만들고, medium/low는 interaction LOD나
     * volume 품질 전환에 사용할 수 있도록 Mesh에 함께 등록한다.
     */
    struct Grid3DSet {
        Grid3DResult high; ///< 원본 해상도 grid.
        Grid3DResult medium; ///< 2배 간격 downsample grid.
        Grid3DResult low; ///< 4배 간격 downsample grid.
        bool hasMedium = false; ///< medium grid가 실제로 원본보다 줄어든 경우 true.
        bool hasLow = false; ///< low grid가 실제로 원본보다 줄어든 경우 true.
    };

    /**
     * @brief XSF DATAGRID_3D 파일 전체의 parser 결과.
     *
     * @details XSF grid 파일은 volumetric grid와 ATOMS/cell payload를 함께 가질 수 있다.
     * grids는 charge density/volume mesh로 적용되고, atoms/cellVectors는 같은 structure에
     * atomistic scene을 함께 구성하는 데 사용된다.
     */
    struct Grid3DParseResult {
        bool success = false; ///< true이면 grids에 하나 이상의 DATAGRID_3D 결과가 있다.
        std::vector<Grid3DSet> grids; ///< 파일 안에서 찾은 DATAGRID_3D block 목록.
        std::vector<AtomData> atoms; ///< DATAGRID 앞 ATOMS block에서 읽은 atom payload.
        bool hasCellVectors = false; ///< grid vector를 cell vector 후보로 추출했는지 여부.
        bool cellVectorsConsistent = true; ///< 여러 grid block의 vector가 같은지 여부.
        float cellVectors[3][3] {
            {1.0f, 0.0f, 0.0f},
            {0.0f, 1.0f, 0.0f},
            {0.0f, 0.0f, 1.0f}
        }; ///< ATOMS payload와 함께 적용할 cell vector 후보.
        std::string errorMessage; ///< 실패 시 사용자 popup/log에 전달할 메시지.
    };

    /**
     * @brief FileIOManager를 생성한다.
     *
     * @param[in] parent legacy initializeStructure* helper에서 사용할 AtomsSceneRuntime 포인터.
     */
    explicit FileIOManager(::AtomsSceneRuntime* parent);

    /**
     * @brief FileIOManager 수명 종료 로그를 남긴다.
     */
    ~FileIOManager();

    /**
     * @brief XSF structure 파일을 ParseResult로 읽는다.
     *
     * @param[in] filePath 읽을 XSF 파일 경로.
     * @return cell vector와 Cartesian atom 목록.
     */
    ParseResult loadXSFFile(const std::string& filePath);

    /**
     * @brief POSCAR/CONTCAR 파일을 ParseResult로 읽는다.
     */
    ParseResult loadPOSCARFile(const std::string& filePath);

    /**
     * @brief CIF 파일을 ParseResult로 읽는다.
     */
    ParseResult loadCIFFile(const std::string& filePath);

    /**
     * @brief MOL V2000 파일을 ParseResult로 읽는다.
     */
    ParseResult loadMOLFile(const std::string& filePath);

    /**
     * @brief SIESTA FDF 구조 파일을 ParseResult로 읽는다.
     */
    ParseResult loadFDFFile(const std::string& filePath);

    /**
     * @brief XSF DATAGRID_3D 파일을 grid/atoms payload로 읽는다.
     *
     * @return high/medium/low grid 묶음과 optional ATOMS/cell payload.
     */
    Grid3DParseResult load3DGridXSFFile(const std::string& filePath);

    /**
     * @brief XSF 파일을 읽고 결과를 즉시 AtomsSceneRuntime 구조 상태에 적용한다.
     *
     * @param[in] filePath 읽을 XSF 파일 경로.
     * @param[in] parent 적용 대상 AtomsSceneRuntime.
     * @param[out] errorMessage 실패 시 원인 메시지.
     * @param[out] outNewAtomIds 생성된 atom id 목록을 받을 선택 포인터.
     * @return 적용 성공 여부.
     *
     * @note FileLoader의 현재 주 import 흐름은 parse 결과를 Apply... callback에서 적용한다.
     */
    bool initializeStructureFromXSF(
        const std::string& filePath,
        ::AtomsSceneRuntime* parent,
        std::string& errorMessage,
        std::vector<uint32_t>* outNewAtomIds = nullptr);

    /**
     * @brief 이미 정규화된 cell/atom 데이터를 AtomsSceneRuntime domain/render 상태에 적용한다.
     *
     * @param[in] cellVectors 적용할 real-space cell vector.
     * @param[in] atomsData 생성할 atom 목록.
     * @param[in] parent 적용 대상 AtomsSceneRuntime.
     * @param[out] errorMessage 실패 시 원인 메시지.
     * @param[out] outNewAtomIds 생성된 atom id 목록을 받을 선택 포인터.
     * @return 적용 성공 여부.
     *
     * @post cellInfo, inverse matrix, unit cell, original atom sphere, visibility 상태가 갱신된다.
     */
    bool initializeStructure(
        const float cellVectors[3][3],
        const std::vector<AtomData>& atomsData,
        ::AtomsSceneRuntime* parent,
        std::string& errorMessage,
        std::vector<uint32_t>* outNewAtomIds = nullptr);

    /**
     * @brief 긴 파일 parsing 중 App progress popup에 전달할 callback을 설정한다.
     *
     * @param[in] callback 0.0~1.0 progress 값을 받을 함수.
     * @post progress throttle 상태가 초기화된다.
     */
    void SetProgressCallback(std::function<void(float)> callback);

    /**
     * @brief XSF 파일 저장 후보 API.
     *
     * @return 현재 구현은 항상 false를 반환한다.
     * @warning 실제 저장 기능으로 전환하려면 호출부, export format, error popup 정책을 함께 정리해야 한다.
     */
    bool saveXSFFile(const std::string& filePath,
                     const float cellVectors[3][3],
                     const std::vector<AtomData>& atoms);

    /**
     * @brief XSF atomic number를 원소 기호로 변환한다.
     *
     * @param[in] atomicNumber 0 기반 fallback "X"를 포함한 atomic number.
     * @return 유효한 번호이면 원소 기호, 범위 밖이면 "X".
     */
    static std::string getSymbolFromAtomicNumber(int atomicNumber);

    /**
     * @brief 파일 경로에서 소문자 확장자를 추출한다.
     *
     * @return 확장자가 없으면 빈 문자열.
     */
    static std::string getFileExtension(const std::string& filePath);

private:
    /// @name Apply target and progress state
    /// @{
    ::AtomsSceneRuntime* m_parent; ///< legacy initializeStructure* helper의 기본 parent. 소유하지 않는다.
    std::function<void(float)> m_progressCallback; ///< 긴 parser가 FileLoader/App에 progress를 보고하는 callback.
    float m_lastProgress { -1.0f }; ///< 마지막으로 callback에 보낸 progress 값.
    std::chrono::steady_clock::time_point m_lastProgressTime { }; ///< progress throttle 기준 시각.
    uint64_t m_progressCounter { 0 }; ///< line/token/value 단위 progress sampling counter.
    /// @}

    /**
     * @brief XSF structure 파일의 PRIMVEC/PRIMCOORD section을 직접 파싱한다.
     */
    ParseResult parseXSFFile(const std::string& filePath);

    /**
     * @brief PoscarParser를 통해 POSCAR/CONTCAR를 공통 ParseResult로 변환한다.
     */
    ParseResult parsePOSCARFile(const std::string& filePath);

    /**
     * @brief CIF cell/atom_site loop를 읽어 공통 ParseResult로 변환한다.
     */
    ParseResult parseCIFFile(const std::string& filePath);

    /**
     * @brief MOL V2000 counts/atom block을 공통 ParseResult로 변환한다.
     */
    ParseResult parseMOLFile(const std::string& filePath);

    /**
     * @brief FdfStructureParser 결과를 공통 ParseResult로 변환한다.
     */
    ParseResult parseFDFFile(const std::string& filePath);

    /**
     * @brief XSF DATAGRID_3D block을 high/medium/low grid 묶음으로 파싱한다.
     */
    Grid3DParseResult parse3DGridXSFFile(const std::string& filePath);

    /**
     * @brief 파일 stream 위치를 기준으로 progress callback을 throttling해 호출한다.
     *
     * @param[in,out] file 현재 parsing 중인 file stream.
     * @param[in] totalSize 전체 파일 크기.
     * @param[in] force true이면 시간/증가량 throttle을 건너뛴다.
     */
    void reportProgress(std::ifstream& file, std::streampos totalSize, bool force = false);

    /**
     * @brief PRIMVEC section의 한 줄을 cell vector 행으로 읽는다.
     */
    bool parsePrimvecLine(const std::string& line, int primvecLine,
                         float cellVectors[3][3]);

    /**
     * @brief PRIMCOORD atom line의 atomic number와 Cartesian 좌표를 AtomData로 변환한다.
     */
    bool parseAtomLine(const std::string& line, std::vector<AtomData>& atoms);

    /// @name Chemical symbol lookup
    /// @{
    static const char* s_chemicalSymbols[]; ///< atomic number index로 접근하는 원소 기호 table.
    static const size_t s_numElements; ///< s_chemicalSymbols table 크기.
    /// @}
};

} // namespace infrastructure
} // namespace atoms
