/**
 * @file charge_density_ui.h
 * @brief 전하 밀도, 부피 그리드, 슬라이스, 자기화 화살표 UI를 선언한다.
 *
 * @details ChargeDensityUI는 CHGCAR 파서 결과와 XSF/mesh 기반 그리드 데이터를
 * ChargeDensityRenderer 및 MagnetizationArrowRenderer에 연결하는 ImGui 패널이다.
 * 등가면, 다중 등가면, 2D 슬라이스, 히스토그램, PNG 다운로드용 미리보기 캐시,
 * 자기화 벡터 샘플의 UI 상태를 직접 보관한다. 실제 원자/구조 상태, mesh tree,
 * renderer scene 등록은 AtomsSceneRuntime와 MeshManager 계층에 위임한다.
 *
 * @warning 그리드 visibility, slice window/level, iso value, magnetization arrow 상태는
 * renderer 캐시와 UI 캐시가 함께 움직인다. 새 표시 모드를 추가할 때는 메인 renderer,
 * 보조 renderer, preview texture, histogram overlay 동기화 경로를 함께 확인해야 한다.
 */
#pragma once
#include <cstddef>
#include <memory>
#include <string>
#include <array>
#include <chrono>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "../infrastructure/chgcar_parser.h"
#include "../../data/infrastructure/magnetization_arrow_renderer.h"
#include "../../common/colormap.h"

class AtomsSceneRuntime;

namespace data {
namespace infrastructure {
class ChargeDensityRenderer;
}
}

namespace atoms {
namespace infrastructure {
class ChgcarParser;
}
namespace domain {
struct AtomInfo;
}

namespace ui {

/**
 * @brief Atoms UI에서 전하 밀도 기반 표시 기능을 조정하는 패널.
 *
 * @details render() 계열 함수는 ImGui 컨트롤을 그리고 사용자의 입력을 renderer 상태에
 * 즉시 반영한다. 파일에서 직접 읽은 CHGCAR 데이터와 AtomsSceneRuntime가 전달한 복수 grid
 * 데이터를 모두 처리하며, grid별 visibility와 slice 표시 설정을 별도로 보존한다.
 *
 * @note 구조/원자 데이터의 생성과 VTK scene 소유권은 이 class가 갖지 않는다.
 * @warning clear()와 새 데이터 로드는 OpenGL texture 및 VTK renderer 상태를 지운다.
 */
class ChargeDensityUI {
public:
    /**
     * @brief 외부 grid mesh를 전하 밀도 renderer가 읽을 수 있는 형태로 보관한다.
     *
     * @details values는 XSF grid 순서를 따른 원본 스칼라 값이며,
     * buildParseResultFromGridEntry()에서 renderer 내부 인덱스 순서로 재배열된다.
     */
    struct GridDataEntry {
        std::string name;                         ///< UI와 visibility map에 사용하는 grid 이름.
        std::array<int, 3> dims = {0, 0, 0};      ///< x, y, z 축 grid 해상도.
        float origin[3] = {0.0f, 0.0f, 0.0f};    ///< grid 원점의 Cartesian 좌표.
        float vectors[3][3] = {};                ///< grid cell을 구성하는 basis vector.
        infrastructure::GridCoordinateConvention coordinateConvention =
            infrastructure::GridCoordinateConvention::PeriodicPoint; ///< 원본 grid 좌표 해석 방식.
        std::vector<float> values;                ///< scalar field 값 배열.
    };

    /**
     * @brief toolbar/simple list에 노출할 등가면 grid 표시 상태.
     */
    struct SimpleGridEntry {
        std::string name;  ///< grid 이름.
        bool visible = false; ///< 등가면 계열 표시 여부.
    };

    /**
     * @brief toolbar/slice list에 노출할 2D slice grid 표시 상태.
     */
    struct SliceGridEntry {
        std::string name;  ///< grid 이름.
        bool visible = false; ///< slice 표시 여부.
    };

    /**
     * @brief 자기화 화살표 UI tree에 표시할 atom 단위 항목.
     */
    struct MagnetizationArrowEntry {
        uint32_t atomId = 0;        ///< 표시/숨김 상태를 추적하는 atom id.
        std::string element;        ///< element symbol.
        std::string label;          ///< UI label.
        bool visible = true;        ///< 이 atom의 arrow 표시 여부.
        bool isSurrounding = false; ///< surrounding atom에서 만든 sample인지 여부.
        uint32_t originalAtomId = 0; ///< surrounding atom이 참조하는 원본 atom id.
    };

    /**
     * @brief 원본 atom과 그 주변 atom arrow를 묶은 tree 항목.
     */
    struct MagnetizationArrowTreeEntry {
        MagnetizationArrowEntry original; ///< tree root로 표시할 원본 atom 항목.
        bool hasOriginalArrow = false;    ///< 원본 atom 자체의 sample 존재 여부.
        std::vector<MagnetizationArrowEntry> surrounding; ///< 원본 atom에 묶인 surrounding sample 목록.
    };

    /**
     * @brief element symbol 기준으로 묶은 자기화 화살표 tree 그룹.
     */
    struct MagnetizationArrowElementGroupEntry {
        std::string element; ///< 그룹의 element symbol.
        std::vector<MagnetizationArrowTreeEntry> atoms; ///< 해당 element의 atom tree 항목.
    };

    /**
     * @brief AtomsSceneRuntime와 연결된 charge density UI를 생성한다.
     *
     * @param[in] atomsSceneRuntime 구조, renderer, mesh tree 접근을 제공하는 상위 객체.
     *
     * @pre atomsSceneRuntime는 일반 render 경로에서 non-null이어야 한다.
     */
    explicit ChargeDensityUI(::AtomsSceneRuntime* atomsSceneRuntime);

    /**
     * @brief VTK/OpenGL preview resource를 정리한다.
     */
    ~ChargeDensityUI();

    /**
     * @brief Charge Density 패널의 파일/grid 선택 및 등가면 UI를 렌더링한다.
     */
    void render();

    /**
     * @brief 데이터 크기, 값 범위, 히스토그램 정보를 렌더링한다.
     */
    void renderDataInformation();

    /**
     * @brief 현재 활성 charge density 데이터의 2D slice control과 preview를 렌더링한다.
     */
    void renderSliceViewer();

    /**
     * @brief magnetization_x/y/z grid로부터 만든 자기화 화살표 control을 렌더링한다.
     */
    void renderMagnetizationArrowViewer();

    /**
     * @brief CHGCAR/charge density 파일을 파싱해 renderer와 UI 상태에 적재한다.
     *
     * @param[in] filePath 로드할 파일 경로.
     * @return 파싱과 renderer 적재가 모두 성공하면 true.
     *
     * @post 기존 grid/arrow/preview 상태가 초기화되고 새 파일명이 m_loadedFileName에 저장된다.
     */
    bool loadFile(const std::string& filePath);

    /**
     * @brief 현재 charge density 데이터와 관련 renderer/cache/UI 상태를 모두 지운다.
     */
    void clear();

    /**
     * @brief 메인 charge density renderer에 표시 가능한 데이터가 있는지 확인한다.
     *
     * @return renderer가 존재하고 데이터가 적재되어 있으면 true.
     */
    bool hasData() const;

    /**
     * @brief 이미 파싱된 CHGCAR 결과를 메인 charge density 데이터로 적재한다.
     *
     * @param[in] result ChgcarParser가 만든 parse 결과.
     * @return renderer 적재가 성공하면 true.
     */
    bool loadFromParseResult(const infrastructure::ChgcarParser::ParseResult& result);    

    /**
     * @brief 외부 구조 로더가 만든 복수 grid data entry를 UI에 등록한다.
     *
     * @param[in] entries 이동해 소유할 grid entry 목록.
     *
     * @post visibility map, slice 설정, magnetization arrow source cache가 새 entry 기준으로 재구성된다.
     */
    void setGridDataEntries(std::vector<GridDataEntry>&& entries);

    /**
     * @brief 등록된 외부 grid entry가 있는지 확인한다.
     */
    bool hasGridDataEntries() const;

    /**
     * @brief 등가면 표시용 grid 목록과 visibility 상태를 반환한다.
     */
    std::vector<SimpleGridEntry> getSimpleGridEntries() const;

    /**
     * @brief 2D slice 표시용 grid 목록과 visibility 상태를 반환한다.
     */
    std::vector<SliceGridEntry> getSliceGridEntries() const;

    /**
     * @brief 지정한 grid의 등가면 계열 visibility를 변경한다.
     *
     * @param[in] gridName 대상 grid 이름.
     * @param[in] visible 표시 여부.
     * @return grid를 찾고 visibility 처리에 성공하면 true.
     */
    bool setSimpleGridVisible(const std::string& gridName, bool visible);

    /**
     * @brief 지정한 grid의 slice visibility를 변경한다.
     */
    bool setSliceGridVisible(const std::string& gridName, bool visible);

    /**
     * @brief grid 이름으로 정보/등가면용 활성 grid를 선택한다.
     */
    bool selectSimpleGridByName(const std::string& gridName);

    /**
     * @brief grid 이름으로 slice용 활성 grid를 선택한다.
     */
    bool selectSliceGridByName(const std::string& gridName);

    /**
     * @brief grid를 선택하고 등가면 표시를 켠다.
     */
    bool activateIsosurfaceGridByName(const std::string& gridName);

    /**
     * @brief grid를 선택하고 slice 표시를 켠다.
     */
    bool activateSliceGridByName(const std::string& gridName);

    /**
     * @brief 정보 패널이 참조할 grid를 선택하고 histogram source를 동기화한다.
     */
    bool selectGridDataForInformationByName(const std::string& gridName);

    /**
     * @brief 모든 등가면 grid visibility를 일괄 변경한다.
     */
    void setAllSimpleGridVisible(bool visible);

    /**
     * @brief 모든 slice grid visibility를 일괄 변경한다.
     */
    void setAllSliceGridVisible(bool visible);

    /**
     * @brief 하나 이상의 등가면 grid가 표시 상태인지 반환한다.
     */
    bool isAnySimpleGridVisible() const;

    /**
     * @brief 하나 이상의 slice grid가 표시 상태인지 반환한다.
     */
    bool isAnySliceGridVisible() const;

    /**
     * @brief magnetization_x/y/z grid 조합으로 arrow data를 만들 수 있는지 반환한다.
     */
    bool hasMagnetizationArrowData() const;

    /**
     * @brief 자기화 화살표가 현재 scene에 표시되는 상태인지 반환한다.
     */
    bool isMagnetizationArrowVisible() const;

    /**
     * @brief 자기화 화살표 전체 표시 상태를 변경한다.
     */
    void setMagnetizationArrowVisible(bool visible);

    /**
     * @brief 현재 구조에서 샘플링 가능한 자기화 화살표 항목을 반환한다.
     */
    std::vector<MagnetizationArrowEntry> getMagnetizationArrowEntries() const;

    /**
     * @brief 원본 atom과 주변 atom을 묶은 자기화 화살표 tree 항목을 반환한다.
     */
    std::vector<MagnetizationArrowTreeEntry> getMagnetizationArrowTreeEntries() const;

    /**
     * @brief element symbol 기준으로 묶은 자기화 화살표 tree 그룹을 반환한다.
     */
    std::vector<MagnetizationArrowElementGroupEntry> getMagnetizationArrowElementGroups() const;

    /**
     * @brief 단일 atom arrow visibility를 변경한다.
     */
    bool setMagnetizationArrowEntryVisible(uint32_t atomId, bool visible);

    /**
     * @brief 여러 atom arrow visibility를 한 번에 변경한다.
     */
    bool setMagnetizationArrowEntriesVisible(const std::vector<uint32_t>& atomIds, bool visible);

    /**
     * @brief 모든 자기화 화살표 항목 visibility를 변경한다.
     */
    void setAllMagnetizationArrowEntriesVisible(bool visible);

    /**
     * @brief 자기화 화살표 그룹 visibility를 변경한다.
     */
    void setMagnetizationArrowGroupVisible(bool visible);

    /**
     * @brief 하나 이상의 자기화 화살표 항목이 visible인지 확인한다.
     */
    bool isAnyMagnetizationArrowEntryVisible() const;

    /**
     * @brief 모든 자기화 화살표 항목이 visible인지 확인한다.
     */
    bool areAllMagnetizationArrowEntriesVisible() const;

    /**
     * @brief 자기화 화살표 모드를 선택하고 다른 charge density 표시 모드를 끈다.
     */
    bool selectMagnetizationArrow();

    /**
     * @brief atom visibility나 주변 atom 구성이 바뀐 뒤 자기화 arrow sample을 다시 만든다.
     */
    void refreshMagnetizationArrowSamples();

    /**
     * @brief 현재 데이터가 외부 grid entry에서 로드되었는지 반환한다.
     */
    bool isLoadedFromGrid() const { return m_loadedFromGrid; }

    /**
     * @brief 현재 로드된 파일 또는 grid 표시 이름을 반환한다.
     */
    const std::string& getLoadedDataName() const { return m_loadedFileName; }

    /**
     * @brief 외부 mesh tree의 grid visibility 변경을 내부 renderer visibility와 동기화한다.
     */
    bool handleGridMeshVisibilityChange(const std::string& gridName, bool visible);

    /**
     * @brief 지정 grid의 slice renderer data가 준비되어 있는지 확인하고 필요하면 적재한다.
     */
    bool ensureSliceDataForGrid(const std::string& gridName);

    /**
     * @brief 단일 등가면 표시 flag를 반환한다.
     */
    bool isIsosurfaceVisible() const { return m_showIsosurface; }

    /**
     * @brief 단일/다중 등가면 중 하나라도 실제 표시되는지 확인한다.
     */
    bool isAnyIsosurfaceVisible() const;

    /**
     * @brief 다중 등가면 표시 flag를 반환한다.
     */
    bool isMultipleIsosurfacesVisible() const { return m_showMultipleIsosurfaces; }

    /**
     * @brief slice 표시 flag를 반환한다.
     */
    bool isSliceVisible() const { return m_showSlice; }

    /**
     * @brief 단일 등가면 표시 상태를 변경한다.
     */
    void setIsosurfaceVisible(bool visible);

    /**
     * @brief 양/음 다중 등가면 표시 상태를 변경한다.
     */
    void setMultipleIsosurfacesVisible(bool visible);

    /**
     * @brief 등가면 관련 group visibility를 일괄 변경한다.
     */
    void setIsosurfaceGroupVisible(bool visible);

    /**
     * @brief slice 표시 상태를 변경하고 preview cache를 dirty로 표시한다.
     */
    void setSliceVisible(bool visible);

    /**
     * @brief 현재 구조 visibility와 모든 charge density renderer visibility를 동기화한다.
     */
    void setStructureVisible(bool visible);

    /**
     * @brief volume mesh의 window/level과 color curve 설정을 slice 표시 설정으로 동기화한다.
     *
     * @param[in] gridName 대상 grid 이름. 비어 있으면 현재 활성 grid를 사용한다.
     * @param[in] window volume 표시 window 값.
     * @param[in] level volume 표시 level 값.
     * @param[in] colorMidpoint color transfer midpoint.
     * @param[in] colorSharpness color transfer sharpness.
     * @param[in] dataMin 원본 volume data 최솟값.
     * @param[in] dataMax 원본 volume data 최댓값.
     *
     * @post slice display range와 preview cache가 volume 표시 상태와 맞춰진다.
     */
    void syncSliceDisplayFromVolume(const std::string& gridName,
                                    double window,
                                    double level,
                                    double colorMidpoint,
                                    double colorSharpness,
                                    double dataMin,
                                    double dataMax);

    /// @name Animation control
    /// Toolbar에서 등가면 level sweep을 제어하기 위해 사용한다.
    /// @{

    /**
     * @brief 등가면 level 애니메이션이 재생 중인지 반환한다.
     */
    bool isPlaying() const { return m_isPlaying; }

    /**
     * @brief 현재 level부터 100%까지 진행하는 등가면 애니메이션을 시작한다.
     */
    void startAnimation(float durationSeconds = 10.0f);

    /**
     * @brief 진행 중인 등가면 애니메이션을 정지한다.
     */
    void stopAnimation();

    /**
     * @brief frame마다 경과 시간을 계산해 등가면 level을 갱신한다.
     */
    void updateAnimation();

    /**
     * @brief 현재 iso value를 전체 값 범위 기준 0.0~1.0 비율로 반환한다.
     */
    float getLevelPercent() const;

    /**
     * @brief iso value를 값 범위 기준 비율로 설정한다.
     *
     * @param[in] percent 0.0~1.0 범위의 level 비율.
     * @param[in] stopAnim true이면 수동 조작으로 보고 실행 중인 애니메이션을 멈춘다.
     */
    void setLevelPercent(float percent, bool stopAnim = true);

    /**
     * @brief 애니메이션 지속 시간을 반환한다.
     */
    float getAnimationDuration() const { return m_animationDuration; }

    /**
     * @brief 애니메이션 지속 시간을 설정한다.
     */
    void setAnimationDuration(float seconds) { m_animationDuration = seconds; }
    /// @}

private:
    /// @name Parent and renderer bridge
    /// @{
    ::AtomsSceneRuntime* m_atomsSceneRuntime; ///< 구조/mesh/renderer 접근을 위임하는 상위 객체.
    std::unique_ptr<data::infrastructure::ChargeDensityRenderer> m_renderer; ///< 현재 활성 grid를 그리는 메인 renderer.
    std::unordered_map<std::string, std::unique_ptr<data::infrastructure::ChargeDensityRenderer>> m_auxRenderers; ///< 복수 grid 동시 표시용 보조 renderer.
    std::unique_ptr<data::infrastructure::MagnetizationArrowRenderer> m_magnetizationArrowRenderer; ///< 자기화 벡터 sample renderer.
    /// @}

    static constexpr int kHistogramBinCount = 256; ///< value distribution graph bin 개수.

    /**
     * @brief 히스토그램 위에 어떤 표시 기준선을 겹쳐 그릴지 나타낸다.
     */
    enum class HistogramOverlayMode {
        None,       ///< overlay 없음.
        Isosurface, ///< iso value 또는 +/- iso value를 표시한다.
        WindowLevel ///< slice display range와 level을 표시한다.
    };

    /**
     * @brief 현재 data range 기준으로 재사용하는 value distribution cache.
     */
    struct HistogramCache {
        bool valid = false;             ///< bins가 현재 source와 범위에 대해 유효한지 여부.
        bool hasOutlierWarning = false; ///< 한 bin에 값이 과도하게 몰린 경우 warning 표시 여부.
        float minValue = 0.0f;          ///< histogram x축 최솟값.
        float maxValue = 0.0f;          ///< histogram x축 최댓값.
        uint64_t totalCount = 0;        ///< histogram에 반영된 finite value 개수.
        uint64_t maxCount = 0;          ///< y축 scale 산정에 쓰는 최대 bin count.
        std::vector<uint64_t> bins;     ///< bin별 count.
    };
    
    /// @name Loaded data and histogram state
    /// @{
    std::string m_loadedFileName; ///< 현재 renderer에 적재된 파일명 또는 grid 이름.
    bool m_fileLoaded = false; ///< 메인 renderer에 데이터가 적재되었는지 여부.
    std::array<int, 3> m_gridShape = {0, 0, 0}; ///< 현재 활성 grid의 x/y/z 크기.
    float m_minValue = 0.0f; ///< 현재 활성 grid 값 범위의 최솟값.
    float m_maxValue = 0.0f; ///< 현재 활성 grid 값 범위의 최댓값.
    std::vector<GridDataEntry> m_gridDataEntries; ///< 외부 구조 파일에서 전달된 복수 grid 원본 데이터.
    int m_selectedGridDataIndex = 0; ///< combo와 정보 패널이 참조하는 grid entry index.
    bool m_loadedFromGrid = false; ///< 파일 직접 로드가 아닌 GridDataEntry 기반 로드 여부.
    HistogramCache m_histogramCache; ///< 정보 패널의 value distribution cache.
    std::vector<float> m_histogramSourceValues; ///< histogram을 재구성할 때 사용하는 원본 scalar 값.
    bool m_histogramLogScale = false; ///< histogram y축에 log count를 적용할지 여부.
    bool m_histogramOutlierPopupShownForCurrentData = false; ///< 현재 데이터에 warning popup을 한 번만 띄우기 위한 flag.
    HistogramOverlayMode m_histogramOverlayMode = HistogramOverlayMode::None; ///< histogram overlay 모드.
    std::unordered_map<std::string, bool> m_simpleGridVisibility; ///< grid key별 등가면 visibility.
    std::unordered_map<std::string, bool> m_sliceGridVisibility; ///< grid key별 slice visibility.
    std::unordered_map<std::string, float> m_simpleGridIsoValues; ///< grid key별 단일 iso value.
    std::unordered_map<std::string, std::array<float, 4>> m_simpleGridIsoColors; ///< grid key별 RGBA iso color.
    /// @}

    /// @name Isosurface UI state
    /// @{
    bool m_showIsosurface = false; ///< 단일 등가면 표시 여부.
    bool m_structureVisible = true; ///< charge density가 붙은 구조 표시 여부.
    float m_isoValue = 0.0f; ///< 단일 등가면 threshold 값.
    float m_isoColor[4] = {0.0f, 0.5f, 1.0f, 0.7f}; ///< 단일 등가면 RGBA color.
    bool m_autoIsoValue = true; ///< 데이터 범위 기반 기본 iso value 자동 계산 여부.
    int m_isoDirectInputTarget = 0; ///< slider 대신 직접 입력 중인 iso field id.
    bool m_isoDirectInputFocus = false; ///< 직접 입력 field에 keyboard focus를 줄지 여부.
    bool m_showMultipleIsosurfaces = false; ///< 양/음 등가면 동시 표시 여부.
    float m_isoValuePositive = 0.0f; ///< 양수 등가면 threshold.
    float m_isoValueNegative = 0.0f; ///< 음수 등가면 threshold.
    float m_isoColorPositive[4] = {1.0f, 0.0f, 0.0f, 0.6f}; ///< 양수 등가면 RGBA color.
    float m_isoColorNegative[4] = {0.0f, 0.0f, 1.0f, 0.6f}; ///< 음수 등가면 RGBA color.
    /// @}

    /// @name Slice UI state
    /// @{
    bool m_showSlice = false; ///< 2D slice 표시 여부.
    int m_slicePlane = 0; ///< preset plane 또는 Miller mode enum index.
    int m_sliceMillerH = 1; ///< Miller h index.
    int m_sliceMillerK = 1; ///< Miller k index.
    int m_sliceMillerL = 1; ///< Miller l index.
    float m_slicePosition = 0.5f; ///< slice 위치 비율.
    bool m_autoRange = true; ///< slice 표시 범위를 데이터 min/max로 자동 설정할지 여부.
    float m_displayMin = 0.0f; ///< slice color mapping 최솟값.
    float m_displayMax = 1.0f; ///< slice color mapping 최댓값.
    float m_sliceColorMidpoint = 0.5f; ///< slice color transfer midpoint.
    float m_sliceColorSharpness = 0.0f; ///< slice color transfer sharpness.
    bool m_hasSyncedVolumeDisplaySettings = false; ///< volume window/level에서 동기화한 설정 존재 여부.
    double m_lastSyncedVolumeWindow = 0.0; ///< 마지막으로 받은 volume window 값.
    double m_lastSyncedVolumeLevel = 0.0; ///< 마지막으로 받은 volume level 값.
    double m_lastSyncedColorMidpoint = 0.5; ///< 마지막으로 받은 color midpoint.
    double m_lastSyncedColorSharpness = 0.0; ///< 마지막으로 받은 color sharpness.
    double m_lastSyncedDataMin = 0.0; ///< 마지막으로 받은 volume data 최솟값.
    double m_lastSyncedDataMax = 1.0; ///< 마지막으로 받은 volume data 최댓값.
    /// @}

    /**
     * @brief magnetization_x/y/z grid를 원자 위치에서 샘플링하기 위한 vector field cache.
     */
    struct MagnetizationArrowData {
        bool available = false; ///< x/y/z component가 모두 유효한지 여부.
        std::array<int, 3> dims = {0, 0, 0}; ///< component grid 공통 크기.
        float lattice[3][3] = {}; ///< fractional 변환에 사용할 grid lattice.
        float inverseLattice[3][3] = {}; ///< Cartesian atom 위치를 fractional grid 좌표로 바꾸는 역행렬.
        std::vector<float> x; ///< sigma x component 값.
        std::vector<float> y; ///< sigma y component 값.
        std::vector<float> z; ///< sigma z component 값.
    };

    /// @name Magnetization arrow UI state
    /// @{
    MagnetizationArrowData m_magnetizationArrowData; ///< 자기화 component grid cache.
    bool m_magnetizationArrowSelected = false; ///< toolbar/tree에서 arrow mode가 선택되었는지 여부.
    bool m_magnetizationArrowVisible = false; ///< arrow renderer 표시 여부.
    std::unordered_map<uint32_t, bool> m_magnetizationArrowVisibilityByAtomId; ///< atom id별 arrow visibility.
    float m_arrowScaleFactor = 10.0f; ///< vector 크기를 scene 단위로 변환하는 scale.
    float m_arrowLengthScale = 1.0f; ///< shaft 길이 scale.
    float m_headScaleFactor = 1.0f; ///< arrow head 전체 scale.
    float m_headRadiusFactor = 1.0f; ///< arrow head 반지름 scale.
    float m_headHeightFactor = 1.0f; ///< arrow head 높이 scale.
    int m_arrowDirectInputTarget = 0; ///< 직접 입력 중인 arrow control id.
    bool m_arrowDirectInputFocus = false; ///< arrow 직접 입력 field focus flag.
    int m_saxis[3] = {0, 0, 1}; ///< VASP SAXIS 방향.
    int m_lastValidSaxis[3] = {0, 0, 1}; ///< 0,0,0 입력을 되돌리기 위한 마지막 유효 SAXIS.
    float m_arrowColor[3] = {0.95f, 0.25f, 0.15f}; ///< arrow RGB color.
    /// @}

    /// @name Animation state
    /// @{
    bool m_isPlaying = false; ///< 등가면 level animation 재생 여부.
    float m_animationDuration = 10.0f; ///< 기본 animation 지속 시간(초).
    std::chrono::steady_clock::time_point m_animationStartTime; ///< animation 시작 시각.
    float m_animationStartLevel = 0.0f; ///< animation 시작 시점의 level 비율.
    /// @}

    /// @name UI rendering helpers
    /// @{
    
    struct GridMeshEntry {
        int32_t id = -1; ///< MeshManager tree id.
        std::string name; ///< mesh/grid 표시 이름.
        bool visible = false; ///< 현재 volume mesh actor visibility.
    };

    std::vector<GridMeshEntry> collectGridMeshes() const;
    void renderFileSection();
    void renderInfoSection();
    void renderValueDistributionGraph();
    void renderIsosurfaceSection(const std::vector<GridMeshEntry>& gridMeshes);
    void renderSliceControls();
    void renderSlicePreview();
    void renderMagnetizationArrowSection();
    /// @}

    /**
     * @brief slice preview를 만들 renderer와 UI label을 묶는다.
     */
    struct SliceRenderTarget {
        std::string key; ///< preview/cache map key.
        std::string label; ///< preview 아래 표시할 UI label.
        data::infrastructure::ChargeDensityRenderer* renderer = nullptr; ///< slice image source renderer.
    };

    /**
     * @brief slice preview와 popup에 재사용하는 CPU pixel 및 OpenGL texture cache.
     */
    struct SlicePreviewCache {
        std::vector<uint8_t> pixels; ///< RGBA CPU pixel buffer.
        int width = 0; ///< pixel buffer width.
        int height = 0; ///< pixel buffer height.
        int requestedWidth = 0; ///< popup capture 요청 width.
        int requestedHeight = 0; ///< popup capture 요청 height.
        int textureWidth = 0; ///< 현재 GL texture width.
        int textureHeight = 0; ///< 현재 GL texture height.
        uint32_t texture = 0; ///< OpenGL texture id.
        bool flipVerticallyWhenRendering = true; ///< ImGui::Image UV를 상하 반전할지 여부.
        bool dirty = true; ///< source/settings 변경으로 재생성이 필요한지 여부.
        bool ready = false; ///< texture 표시가 가능한 상태인지 여부.
    };

    /**
     * @brief grid별 slice display range와 volume 동기화 정보를 저장한다.
     */
    struct SliceDisplaySettings {
        bool autoRange = true; ///< 자동 범위 사용 여부.
        float displayMin = 0.0f; ///< color mapping 최솟값.
        float displayMax = 1.0f; ///< color mapping 최댓값.
        float colorMidpoint = 0.5f; ///< color transfer midpoint.
        float colorSharpness = 0.0f; ///< color transfer sharpness.
        bool hasSyncedVolumeDisplaySettings = false; ///< volume window/level 동기화 여부.
        double lastSyncedVolumeWindow = 0.0; ///< 마지막 volume window.
        double lastSyncedVolumeLevel = 0.0; ///< 마지막 volume level.
        common::ColorMapPreset lastSyncedColorPreset = common::ColorMapPreset::Rainbow; ///< 마지막 volume colormap preset.
        double lastSyncedColorMidpoint = 0.5; ///< 마지막 color midpoint.
        double lastSyncedColorSharpness = 0.0; ///< 마지막 color sharpness.
        double lastSyncedDataMin = 0.0; ///< 마지막 volume data 최솟값.
        double lastSyncedDataMax = 1.0; ///< 마지막 volume data 최댓값.
    };
    
    /// @name Data loading and renderer synchronization helpers
    /// @{

    /**
     * @brief ParseResult를 renderer에 적재하고 UI/cache 상태를 새 데이터 기준으로 동기화한다.
     */
    bool loadFromParseResultInternal(const infrastructure::ChgcarParser::ParseResult& result,
                                     const std::string& name,
                                     bool loadedFromGrid,
                                     bool resetIsosurface);

    /**
     * @brief GridDataEntry index를 기본 옵션으로 로드한다.
     */
    bool loadFromGridEntry(int index);

    /**
     * @brief GridDataEntry를 ParseResult로 변환한 뒤 메인 renderer에 로드한다.
     */
    bool loadFromGridEntryInternal(int index, bool resetIsosurface, bool syncVisibility);

    /**
     * @brief 이름을 대소문자 무시 방식으로 비교해 grid entry index를 찾는다.
     */
    int findGridEntryIndexByName(const std::string& name) const;

    /**
     * @brief 복수 grid 동시 표시를 위해 보조 renderer를 준비한다.
     */
    bool ensureAuxRendererForGrid(const std::string& gridName);

    /**
     * @brief GridDataEntry를 ChgcarParser::ParseResult 형태로 재구성한다.
     */
    bool buildParseResultFromGridEntry(int index, infrastructure::ChgcarParser::ParseResult& result) const;

    /**
     * @brief grid mesh visibility map을 실제 MeshManager actor visibility와 맞춘다.
     */
    void syncGridMeshVisibility(const std::string& selectedName);

    /**
     * @brief 모든 charge density 관련 renderer의 표시 상태를 현재 UI flag와 동기화한다.
     */
    void updateAllRendererVisibility();
    /// @}

    /// @name Magnetization arrow helpers
    /// @{

    /**
     * @brief magnetization_x/y/z grid를 찾아 자기화 vector field cache를 만든다.
     */
    void rebuildMagnetizationArrowData();

    /**
     * @brief 자기화 arrow sample, style, visibility를 renderer에 반영한다.
     */
    void updateMagnetizationArrowRenderer();

    /**
     * @brief 현재 structure atom 위치에서 자기화 vector field를 샘플링한다.
     */
    bool buildMagnetizationArrowSamples(
        std::vector<data::infrastructure::MagnetizationArrowSample>& samples) const;

    /**
     * @brief 자기화 arrow tree에서 사용할 atom label을 만든다.
     */
    std::string makeMagnetizationArrowLabel(
        const domain::AtomInfo& atom,
        const std::unordered_map<uint32_t, size_t>& originalSerialByAtomId) const;

    /**
     * @brief 자기화 arrow control 값을 기본값으로 되돌린다.
     */
    void resetMagnetizationArrowControls();

    /**
     * @brief 현재 SAXIS가 0 vector가 아닌지 확인한다.
     */
    bool validSaxis() const;

    /**
     * @brief 잘못된 SAXIS 입력을 마지막 유효 값으로 되돌린다.
     */
    void restoreLastValidSaxis();
    /// @}

    /// @name Grid visibility and iso settings helpers
    /// @{

    /**
     * @brief 정규화된 grid key의 등가면 visibility를 반환한다.
     */
    bool isSimpleGridVisibleByKey(const std::string& key) const;

    /**
     * @brief 정규화된 grid key의 slice visibility를 반환한다.
     */
    bool isSliceGridVisibleByKey(const std::string& key) const;

    /**
     * @brief grid key별 저장된 iso value를 반환한다.
     */
    float getIsoValueForGridKey(const std::string& key) const;

    /**
     * @brief 활성 grid에 저장된 iso color/value를 현재 UI 상태로 복원한다.
     */
    void syncIsoColorFromLoadedGrid();

    /**
     * @brief 현재 UI의 iso color/value를 활성 grid key에 저장한다.
     */
    void storeIsoColorForLoadedGrid();

    /**
     * @brief grid key별 저장된 iso color를 반환한다.
     */
    std::array<float, 4> getIsoColorForGridKey(const std::string& key) const;
    /// @}

    /// @name Slice preview and display settings helpers
    /// @{

    /**
     * @brief 모든 active slice target의 preview cache를 갱신한다.
     */
    void updateSlicePreview();

    /**
     * @brief CPU pixel buffer를 OpenGL texture로 업로드한다.
     */
    void uploadSlicePreviewTexture(SlicePreviewCache& cache);

    /**
     * @brief slice preview/popup/download cache와 GL texture를 해제한다.
     */
    void clearSlicePreview();

    /**
     * @brief 현재 visibility에 따라 slice preview를 그릴 renderer 목록을 수집한다.
     */
    std::vector<SliceRenderTarget> collectSliceRenderTargets();

    /**
     * @brief 현재 활성 slice display settings key를 반환한다.
     */
    std::string getActiveSliceSettingsKey() const;

    /**
     * @brief grid key에 대응하는 volume colormap preset을 찾는다.
     */
    common::ColorMapPreset resolveSliceColorMapPresetForKey(const std::string& key) const;

    /**
     * @brief grid key의 slice display settings를 찾거나 기본값으로 생성한다.
     */
    SliceDisplaySettings& ensureSliceDisplaySettingsForKey(
        const std::string& key,
        const data::infrastructure::ChargeDensityRenderer* renderer = nullptr);

    /**
     * @brief grid key의 slice display settings를 조회한다.
     */
    const SliceDisplaySettings* findSliceDisplaySettingsForKey(const std::string& key) const;

    /**
     * @brief 현재 UI slice 표시 설정을 활성 grid key에 저장한다.
     */
    void storeSliceDisplaySettingsForLoadedGrid();

    /**
     * @brief 활성 grid key에 저장된 slice 표시 설정을 UI 상태로 복원한다.
     */
    void restoreSliceDisplaySettingsForLoadedGrid();

    /**
     * @brief UI slice plane/range/color curve 설정을 renderer에 적용한다.
     */
    void syncSliceSettingsForRenderer(data::infrastructure::ChargeDensityRenderer* renderer,
                                      const std::string& key);

    /**
     * @brief slice preview와 popup cache를 dirty로 표시한다.
     */
    void markSlicePreviewCachesDirty();

    /**
     * @brief 단일 slice target의 preview image와 texture를 갱신한다.
     */
    void updateSlicePreviewForTarget(const SliceRenderTarget& target);

    /**
     * @brief renderer의 slice 값을 RGBA image buffer로 rasterize한다.
     */
    bool buildSliceImageForRenderer(const data::infrastructure::ChargeDensityRenderer* renderer,
                                    const std::string& settingsKey,
                                    int targetWidth,
                                    int targetHeight,
                                    int millerMaxResolution,
                                    std::vector<uint8_t>& pixels,
                                    int& width,
                                    int& height) const;

    /**
     * @brief 메인 renderer의 slice 값을 RGBA image buffer로 rasterize한다.
     */
    bool buildSliceImage(int targetWidth,
                         int targetHeight,
                         int millerMaxResolution,
                         std::vector<uint8_t>& pixels,
                         int& width,
                         int& height) const;
    /// @}

    /// @name Isosurface, slice, histogram helpers
    /// @{

    /**
     * @brief 단일 등가면 renderer 상태를 UI flag와 grid visibility에 맞춘다.
     */
    void updateIsosurface();

    /**
     * @brief 양/음 다중 등가면 actor를 다시 구성한다.
     */
    void rebuildMultipleIsosurfaces();

    /**
     * @brief slice renderer visibility와 설정을 모든 renderer에 적용한다.
     */
    void updateSlice();

    /**
     * @brief 현재 값 범위에서 기본 iso value와 +/- iso value를 계산한다.
     */
    void calculateDefaultIsoValue();

    /**
     * @brief level 비율을 iso value로 변환하고 renderer에 반영한다.
     */
    void applyIsoValueFromPercent(float percent);

    /**
     * @brief histogram cache를 무효화한다.
     */
    void invalidateHistogramCache();

    /**
     * @brief histogram source values로 value distribution cache를 다시 만든다.
     */
    void rebuildHistogramCache();

    /**
     * @brief scalar 값을 histogram plot x 좌표로 변환한다.
     */
    float valueToHistogramX(float value, float plotX, float plotWidth) const;
    /// @}

    /// @name Slice preview resource state
    /// @{
    std::unordered_map<std::string, SlicePreviewCache> m_slicePreviewCaches; ///< key별 inline preview cache.
    std::unordered_map<std::string, SlicePreviewCache> m_slicePopupCaches; ///< key별 popup 원본 크기 preview cache.
    std::unordered_map<std::string, SliceDisplaySettings> m_sliceDisplaySettings; ///< key별 slice 표시 설정.
    bool m_slicePreviewDirty = false; ///< target 재수집 또는 cache 재생성이 필요한지 여부.
    std::string m_slicePopupKey; ///< 현재 열려 있거나 마지막으로 선택된 popup key.
    std::vector<uint8_t> m_sliceDownloadPixels; ///< Emscripten PNG 다운로드용 RGBA buffer.
    int m_sliceDownloadWidth = 0; ///< 다운로드 image width.
    int m_sliceDownloadHeight = 0; ///< 다운로드 image height.
    std::string m_sliceDownloadName; ///< 다운로드 파일명.
    /// @}
};

} // namespace ui
} // namespace atoms
