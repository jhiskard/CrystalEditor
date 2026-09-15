/**
 * @file charge_density_ui.cpp
 * @brief ChargeDensityUI의 CHGCAR/grid 로드, 등가면, slice preview, 자기화 화살표 UI를 구현한다.
 *
 * @details 구현은 ImGui 입력을 UI 상태에 반영한 뒤 ChargeDensityRenderer,
 * MagnetizationArrowRenderer, MeshManager에 visibility와 표시 parameter를 동기화한다.
 * slice preview는 renderer capture를 우선 사용하고 실패 시 CPU rasterize fallback으로
 * RGBA buffer를 생성해 OpenGL texture와 WebAssembly PNG 다운로드에 재사용한다.
 */
#include "charge_density_ui.h"
#include "atoms/infrastructure/atoms_scene_runtime.h"
#include "../../mesh/application/volume_display_settings_service.h"
#include "../../data/infrastructure/charge_density_renderer.h"
#include "../../mesh/infrastructure/legacy_mesh_volume_settings_gateway.h"
#include "../../config/log_config.h"
#include "atoms/infrastructure/atom_manager.h"
#include "atoms/infrastructure/cell_manager.h"
#include "../../data/infrastructure/magnetization_arrow_renderer.h"
#include "mesh/application/mesh_manager.h"
#include "mesh/domain/lcrs_tree.h"
#include <vtkColorTransferFunction.h>
#include <vtkSmartPointer.h>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

#define GLFW_INCLUDE_ES3
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <limits>
#include <map>
#include <optional>
#include <utility>

namespace atoms {
namespace ui {

#ifdef __EMSCRIPTEN__
// WebAssembly build에서 slice preview RGBA buffer를 브라우저 PNG 파일로 저장하는 JS bridge.
EM_JS(void, download_slice_png, (const uint8_t* data, int width, int height, const char* filename, int nameLength), {
    const heap = (typeof HEAPU8 !== 'undefined') ? HEAPU8 :
                 ((typeof Module !== 'undefined' && Module.HEAPU8) ? Module.HEAPU8 :
                 ((typeof VtkModule !== 'undefined' && VtkModule.HEAPU8) ? VtkModule.HEAPU8 : null));
    if (!heap) {
        console.error("HEAPU8 is not available for PNG download.");
        return;
    }
    const w = Number(width);
    const h = Number(height);
    if (!Number.isFinite(w) || !Number.isFinite(h) || w <= 0 || h <= 0) {
        console.error("Invalid slice size for PNG download.");
        return;
    }
    const start = (typeof data === 'bigint') ? Number(data) : data;
    const size = w * h * 4;
    if (!start || !Number.isFinite(start) || !Number.isFinite(size) || size <= 0) {
        console.error("Invalid slice data for PNG download.");
        return;
    }
    const src = heap.subarray(start, start + size);
    const pixels = new Uint8ClampedArray(src);
    const canvas = document.createElement('canvas');
    canvas.width = w;
    canvas.height = h;
    const ctx = canvas.getContext('2d');
    if (!ctx) {
        console.error("Canvas 2D context is unavailable.");
        return;
    }
    const imageData = ctx.createImageData(w, h);
    imageData.data.set(pixels);
    ctx.putImageData(imageData, 0, 0);
    const name = (() => {
        if (!filename) {
            return 'slice.png';
        }
        const ptr = (typeof filename === 'bigint') ? Number(filename) : filename;
        if (!ptr || !Number.isFinite(ptr)) {
            return 'slice.png';
        }
        const len = Number(nameLength);
        if (!Number.isFinite(len) || len <= 0) {
            return 'slice.png';
        }
        const end = Math.min(ptr + len, heap.length);
        if (end <= ptr) {
            return 'slice.png';
        }
        try {
            return new TextDecoder('utf-8').decode(heap.subarray(ptr, end)) || 'slice.png';
        } catch (e) {
            return 'slice.png';
        }
    })();
    canvas.toBlob((blob) => {
        const link = document.createElement('a');
        link.href = URL.createObjectURL(blob);
        link.download = name || 'slice.png';
        document.body.appendChild(link);
        link.click();
        document.body.removeChild(link);
        setTimeout(() => URL.revokeObjectURL(link.href), 1000);
    }, 'image/png');
});
#endif

namespace {
// Grid별 slice 설정을 저장할 때 파일 직접 로드 경로와 grid entry 경로를 구분하는 예약 key.
constexpr const char* kMainSliceSettingsKey = "__main__";
constexpr float kArrowScaleFactorMin = 5.0f;
constexpr float kArrowScaleFactorMax = 30.0f;
constexpr float kDefaultArrowScaleFactor = 10.0f;
constexpr float kDefaultArrowLengthScale = 1.0f;
constexpr float kDefaultHeadScaleFactor = 1.0f;
constexpr float kDefaultHeadRadiusFactor = 1.0f;
constexpr float kDefaultHeadHeightFactor = 1.0f;
constexpr std::array<int, 3> kDefaultSaxis = {0, 0, 1};
constexpr std::array<float, 3> kDefaultArrowColor = {0.95f, 0.25f, 0.15f};

/**
 * @brief ASCII 기준 대소문자 무시 비교를 위해 문자열 복사본을 소문자로 변환한다.
 */
std::string toLowerCopy(const std::string& input) {
    std::string output = input;
    std::transform(output.begin(), output.end(), output.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return output;
}

/**
 * @brief grid name 비교에서 사용자 표시 이름의 대소문자 차이를 무시한다.
 */
bool equalsIgnoreCase(const std::string& a, const std::string& b) {
    return toLowerCopy(a) == toLowerCopy(b);
}

/**
 * @brief grid 이름이 magnetization_x/y/z component 이름인지 검사한다.
 */
bool isMagnetizationComponentName(const std::string& name, char component) {
    const std::string lower = toLowerCopy(name);
    const std::string prefix = std::string("magnetization_") + component;
    return lower.rfind(prefix, 0) == 0;
}

/**
 * @brief fractional 좌표를 주기 경계 조건을 적용한 가장 가까운 grid index로 변환한다.
 */
int nearestPeriodicGridIndex(double fractional, int dim) {
    if (dim <= 0) {
        return 0;
    }
    const double wrapped = fractional - std::floor(fractional);
    int index = static_cast<int>(std::floor(wrapped * static_cast<double>(dim) + 0.5));
    index %= dim;
    if (index < 0) {
        index += dim;
    }
    return index;
}

/**
 * @brief 큰 count 값을 UI label에 쓰기 위해 천 단위 쉼표가 포함된 문자열로 만든다.
 */
std::string formatIntegerWithCommas(int64_t value) {
    std::string sign;
    uint64_t absValue = 0;
    if (value < 0) {
        sign = "-";
        absValue = static_cast<uint64_t>(-(value + 1)) + 1;
    } else {
        absValue = static_cast<uint64_t>(value);
    }

    std::string digits = std::to_string(absValue);
    for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3) {
        digits.insert(static_cast<size_t>(i), ",");
    }
    return sign + digits;
}

/**
 * @brief volume window/level 값을 slice display range로 clamp한 결과.
 */
struct WindowLevelRange {
    float minValue = 0.0f;
    float maxValue = 1.0f;
};

/**
 * @brief volume window/level과 data range를 slice color mapping 범위로 해석한다.
 */
WindowLevelRange resolveWindowLevelRange(double dataMin, double dataMax, double window, double level) {
    if (!std::isfinite(dataMin) || !std::isfinite(dataMax)) {
        return {};
    }
    if (dataMax <= dataMin) {
        dataMax = dataMin + 1.0;
    }

    if (!std::isfinite(window) || window <= 0.0) {
        window = dataMax - dataMin;
    }
    if (window <= 0.0) {
        window = 1.0;
    }

    double minValue = level - window * 0.5;
    double maxValue = level + window * 0.5;
    if (minValue < dataMin) {
        minValue = dataMin;
    }
    if (maxValue > dataMax) {
        maxValue = dataMax;
    }
    if (minValue >= maxValue) {
        minValue = dataMin;
        maxValue = dataMax;
    }

    return {
        static_cast<float>(minValue),
        static_cast<float>(maxValue)
    };
}

/**
 * @brief volume display setting 동기화에서 의미 없는 부동소수점 미세 변화를 걸러낸다.
 */
bool nearlyEqual(double a, double b, double relTol = 1e-4, double absTol = 1e-12) {
    const double scale = std::max(std::abs(a), std::abs(b));
    return std::abs(a - b) <= std::max(absTol, relTol * scale);
}
}  // namespace

ChargeDensityUI::ChargeDensityUI(::AtomsSceneRuntime* atomsSceneRuntime)
    : m_atomsSceneRuntime(atomsSceneRuntime) {
    SPDLOG_DEBUG("ChargeDensityUI initialized");
}

ChargeDensityUI::~ChargeDensityUI() {
    clear();
}

bool ChargeDensityUI::loadFile(const std::string& filePath) {
    SPDLOG_INFO("Loading charge density file: {}", filePath);

    // 1. 파일 직접 로드 경로는 메인 renderer를 기준으로 시작한다.
    if (!m_renderer) {
        m_renderer = std::make_unique<data::infrastructure::ChargeDensityRenderer>(
            m_atomsSceneRuntime->vtkRenderer()
        );
    }

    // 2. 이전 grid, slice, magnetization, histogram 상태를 새 파일 기준으로 완전히 초기화한다.
    m_renderer->clear();
    for (auto& [_, renderer] : m_auxRenderers) {
        if (renderer) {
            renderer->clear();
        }
    }
    m_auxRenderers.clear();
    m_simpleGridVisibility.clear();
    m_sliceGridVisibility.clear();
    m_simpleGridIsoValues.clear();
    m_simpleGridIsoColors.clear();
    m_sliceDisplaySettings.clear();
    if (m_magnetizationArrowRenderer) {
        m_magnetizationArrowRenderer->clear();
    }
    m_magnetizationArrowData = MagnetizationArrowData{};
    m_magnetizationArrowSelected = false;
    m_magnetizationArrowVisible = false;
    m_magnetizationArrowVisibilityByAtomId.clear();
    resetMagnetizationArrowControls();
    m_histogramSourceValues.clear();
    invalidateHistogramCache();
    m_fileLoaded = false;
    m_loadedFromGrid = false;

    // 3. 파일 I/O와 CHGCAR parsing은 infrastructure parser에 위임한다.
    auto result = infrastructure::ChgcarParser::parse(filePath);
    if (!result.success) {
        SPDLOG_ERROR("Failed to parse charge density file: {}", result.errorMessage);
        m_loadedFileName.clear();
        return false;
    }

    // 4. UI 표시와 per-grid key에 사용할 파일명만 경로에서 분리한다.
    const size_t lastSlash = filePath.find_last_of("/\\");
    const std::string loadedName = (lastSlash != std::string::npos)
        ? filePath.substr(lastSlash + 1)
        : filePath;

    // 5. parser result 적재 이후의 renderer/cache 동기화는 공통 내부 경로를 사용한다.
    const bool loaded = loadFromParseResultInternal(result, loadedName, false, true);
    if (!loaded) {
        SPDLOG_ERROR("Failed to load charge density file");
        return false;
    }

    SPDLOG_INFO("Charge density loaded: {}, grid={}x{}x{}, range=[{:.4e}, {:.4e}]",
                m_loadedFileName, m_gridShape[0], m_gridShape[1], m_gridShape[2],
                m_minValue, m_maxValue);

    return true;

// 비활성화된 이전 직접 renderer 로드 경로이다. 현재는 parser result를 거치는 공통 경로가
// grid entry 로드와 같은 상태 초기화/히스토그램/슬라이스 동기화를 보장한다.
#if 0
    
    // 1. renderer가 없으면 생성한다.
    if (!m_renderer) {
        m_renderer = std::make_unique<data::infrastructure::ChargeDensityRenderer>(
            m_atomsSceneRuntime->vtkRenderer()
        );
    }
    
    // 2. 이전 renderer와 grid별 상태를 초기화한다.
    m_renderer->clear();
    for (auto& [_, renderer] : m_auxRenderers) {
        if (renderer) {
            renderer->clear();
        }
    }
    m_auxRenderers.clear();
    m_simpleGridVisibility.clear();
    m_sliceGridVisibility.clear();
    m_simpleGridIsoValues.clear();
    m_simpleGridIsoColors.clear();
    m_sliceDisplaySettings.clear();
    
    // 3. renderer가 파일을 직접 읽는 legacy 경로이다.
    if (!m_renderer->loadFromFile(filePath)) {
        SPDLOG_ERROR("Failed to load charge density file");
        m_fileLoaded = false;
        return false;
    }
    
    // 4. 파일명을 UI 표시 이름으로 저장한다.
    size_t lastSlash = filePath.find_last_of("/\\");
    m_loadedFileName = (lastSlash != std::string::npos) 
                       ? filePath.substr(lastSlash + 1) 
                       : filePath;
    
    // 5. renderer에서 grid metadata와 값 범위를 되가져온다.
    m_gridShape = m_renderer->getGridShape();
    m_minValue = m_renderer->getMinValue();
    m_maxValue = m_renderer->getMaxValue();
    m_fileLoaded = true;
    m_loadedFromGrid = false;
    
    // 6. 기본 등가면 값과 slice 표시 범위를 새 데이터 기준으로 맞춘다.
    calculateDefaultIsoValue();
    
    m_displayMin = m_minValue;
    m_displayMax = m_maxValue;
    m_sliceColorMidpoint = 0.5f;
    m_sliceColorSharpness = 0.0f;
    m_hasSyncedVolumeDisplaySettings = false;
    storeSliceDisplaySettingsForLoadedGrid();
    rebuildMultipleIsosurfaces();
    
    SPDLOG_INFO("Charge density loaded: {}, grid={}x{}x{}, range=[{:.4e}, {:.4e}]",
                m_loadedFileName, m_gridShape[0], m_gridShape[1], m_gridShape[2],
                m_minValue, m_maxValue);
    
    return true;
}

#endif

}

void ChargeDensityUI::clear() {
    // 1. VTK renderer와 OpenGL preview texture가 보유한 표시 resource를 먼저 해제한다.
    if (m_renderer) {
        m_renderer->clear();
    }
    for (auto& [_, renderer] : m_auxRenderers) {
        if (renderer) {
            renderer->clear();
        }
    }
    m_auxRenderers.clear();
    m_simpleGridVisibility.clear();
    m_sliceGridVisibility.clear();
    m_simpleGridIsoValues.clear();
    m_simpleGridIsoColors.clear();
    m_sliceDisplaySettings.clear();
    if (m_magnetizationArrowRenderer) {
        m_magnetizationArrowRenderer->clear();
    }
    m_magnetizationArrowData = MagnetizationArrowData{};
    m_magnetizationArrowSelected = false;
    m_magnetizationArrowVisible = false;
    m_magnetizationArrowVisibilityByAtomId.clear();
    resetMagnetizationArrowControls();

    // 2. UI flag와 데이터 metadata를 비어 있는 기본 상태로 되돌린다.
    m_fileLoaded = false;
    m_loadedFromGrid = false;
    m_loadedFileName.clear();
    m_gridShape = {0, 0, 0};
    m_minValue = m_maxValue = 0.0f;
    m_displayMin = 0.0f;
    m_displayMax = 1.0f;
    m_autoRange = true;
    m_sliceColorMidpoint = 0.5f;
    m_sliceColorSharpness = 0.0f;
    m_hasSyncedVolumeDisplaySettings = false;
    m_showIsosurface = false;
    m_showMultipleIsosurfaces = false;
    m_showSlice = false;

    // 3. histogram, slice preview, 다운로드 buffer처럼 데이터에 종속된 cache를 무효화한다.
    m_histogramSourceValues.clear();
    invalidateHistogramCache();
    m_histogramOverlayMode = HistogramOverlayMode::None;
    m_sliceDownloadName.clear();
    clearSlicePreview();
    
    SPDLOG_DEBUG("ChargeDensityUI cleared");
}

bool ChargeDensityUI::hasData() const {
    return m_renderer && m_renderer->hasData();
}

std::vector<ChargeDensityUI::GridMeshEntry> ChargeDensityUI::collectGridMeshes() const {
    std::vector<GridMeshEntry> entries;
    if (!m_atomsSceneRuntime) {
        return entries;
    }

    // 1. MeshManager tree에서 현재 구조 아래의 volume mesh actor를 먼저 수집한다.
    MeshManager& meshManager = MeshManager::Instance();
    auto collectFromStructure = [&](int32_t structureId) {
        if (structureId < 0) {
            return;
        }
        const TreeNode* structureNode = meshManager.GetMeshTree()->GetTreeNodeById(structureId);
        if (!structureNode) {
            return;
        }

        const TreeNode* child = structureNode->GetLeftChild();
        while (child) {
            const Mesh* mesh = meshManager.GetMeshById(child->GetId());
            if (mesh && !mesh->IsXsfStructure() && mesh->GetVolumeMeshActor()) {
                GridMeshEntry entry;
                entry.id = child->GetId();
                entry.name = mesh->GetName();
                entry.visible = mesh->GetVolumeMeshVisibility();
                entries.push_back(std::move(entry));
            }
            child = child->GetRightSibling();
        }
    };

    int32_t structureId = m_atomsSceneRuntime->GetCurrentStructureId();
    collectFromStructure(structureId);

    if (!entries.empty()) {
        return entries;
    }

    // 2. 현재 구조에 grid mesh가 없으면 다른 XSF structure 아래의 grid mesh를 fallback으로 찾는다.
    std::vector<int32_t> structureIds;
    meshManager.GetMeshTree()->TraverseTree([&](const TreeNode* node, void*) {
        if (!node) {
            return;
        }
        int32_t id = node->GetId();
        if (id <= 0) {
            return;
        }
        const Mesh* mesh = meshManager.GetMeshById(id);
        if (mesh && mesh->IsXsfStructure()) {
            structureIds.push_back(id);
        }
    });

    for (int32_t id : structureIds) {
        if (id == structureId) {
            continue;
        }
        collectFromStructure(id);
        if (!entries.empty()) {
            break;
        }
    }

    return entries;
}

void ChargeDensityUI::render() {
    // 1. 데이터 source 선택 UI를 먼저 그리고 현재 mesh tree에서 표시 가능한 grid를 수집한다.
    renderFileSection();

    const auto gridMeshes = collectGridMeshes();
    const bool hasGridMeshes = !gridMeshes.empty();

    // 2. 파일 또는 외부 grid mesh가 있을 때만 등가면 표시 제어를 노출한다.
    if (m_fileLoaded || hasGridMeshes) {
        ImGui::Separator();
        renderIsosurfaceSection(gridMeshes);
    }
}

void ChargeDensityUI::renderDataInformation() {
    // Data Information 창은 실제 데이터나 후보 grid가 없으면 공간을 차지하지 않는다.
    if (!m_fileLoaded && m_gridDataEntries.empty()) {
        return;
    }
    renderInfoSection();
}

void ChargeDensityUI::renderSliceViewer() {
    // Slice Viewer는 renderer가 scalar field를 가진 뒤에만 control과 preview를 그릴 수 있다.
    if (!m_renderer || !m_renderer->hasData()) {
        ImGui::TextDisabled("No charge density data loaded");
        return;
    }
    renderSliceControls();
    renderSlicePreview();
}

void ChargeDensityUI::renderMagnetizationArrowViewer() {
    // 자기화 화살표는 magnetization_x/y/z component가 모두 준비된 경우에만 표시한다.
    if (!hasMagnetizationArrowData()) {
        ImGui::TextDisabled("No magnetization arrow data");
        return;
    }
    renderMagnetizationArrowSection();
}

void ChargeDensityUI::renderFileSection() {
    // 1. 현재 renderer 데이터, 등록된 grid entry, mesh tree volume actor 중 어느 source를 보여줄지 판단한다.
    const auto gridMeshes = collectGridMeshes();
    const bool hasGridEntries = hasGridDataEntries();

    if (m_fileLoaded) {
        // 2. 외부 grid entry에서 로드된 경우 같은 구조 안의 grid를 combo로 전환할 수 있게 한다.
        if (m_loadedFromGrid && hasGridEntries) {
            std::vector<const char*> gridNames;
            gridNames.reserve(m_gridDataEntries.size());
            for (const auto& entry : m_gridDataEntries) {
                gridNames.push_back(entry.name.c_str());
            }

            ImGui::Text("Mesh");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(-1);
            int selectedIndex = m_selectedGridDataIndex;
            if (ImGui::Combo("##GridDataSelectLoaded", &selectedIndex,
                             gridNames.data(), static_cast<int>(gridNames.size()))) {
                m_magnetizationArrowSelected = false;
                setMagnetizationArrowVisible(false);
                m_selectedGridDataIndex = selectedIndex;
                loadFromGridEntry(m_selectedGridDataIndex);
            }
        }

    } else if (hasGridEntries) {
        // 3. 아직 renderer에 로드하지 않은 grid entry가 있으면 선택 후 수동 적재 버튼을 제공한다.
        std::vector<const char*> gridNames;
        gridNames.reserve(m_gridDataEntries.size());
        for (const auto& entry : m_gridDataEntries) {
            gridNames.push_back(entry.name.c_str());
        }

        ImGui::TextColored(ImVec4(0.4f, 0.8f, 0.4f, 1.0f), "Grid data available");
        ImGui::Text("Grid Data");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1);
        int selectedIndex = m_selectedGridDataIndex;
        if (ImGui::Combo("##GridDataSelect", &selectedIndex,
                         gridNames.data(), static_cast<int>(gridNames.size()))) {
            m_magnetizationArrowSelected = false;
            setMagnetizationArrowVisible(false);
            m_selectedGridDataIndex = selectedIndex;
        }
        if (ImGui::Button("Use Grid Data", ImVec2(-1, 0))) {
            loadFromGridEntry(m_selectedGridDataIndex);
        }
    } else if (!gridMeshes.empty()) {
        // 4. renderer data가 없어도 mesh tree의 volume actor가 있으면 이미 로드된 구조 이름을 안내한다.
        std::string structureName = "Grid Data";
        if (m_atomsSceneRuntime) {
            int32_t structureId = m_atomsSceneRuntime->GetCurrentStructureId();
            for (const auto& entry : m_atomsSceneRuntime->GetStructures()) {
                if (entry.id == structureId) {
                    structureName = entry.name;
                    break;
                }
            }
        }
        ImGui::TextColored(ImVec4(0.4f, 0.8f, 0.4f, 1.0f), "Loaded: %s (Grid)", structureName.c_str());
    } else {
        // 5. 어떤 source도 없으면 파일 메뉴에서 구조 파일을 열도록 안내한다.
        ImGui::TextDisabled("No charge density data loaded");
        ImGui::TextDisabled("Use menu: File > Open Structure File");
    }
}

void ChargeDensityUI::invalidateHistogramCache() {
    // 새 데이터 또는 새 value range가 들어오면 다음 render에서 histogram을 다시 만들도록 표시한다.
    m_histogramCache.valid = false;
    m_histogramCache.hasOutlierWarning = false;
    m_histogramCache.totalCount = 0;
    m_histogramCache.maxCount = 0;
    m_histogramOutlierPopupShownForCurrentData = false;
}

void ChargeDensityUI::rebuildHistogramCache() {
    // 1. 현재 활성 grid의 범위로 고정 bin 배열을 준비한다.
    HistogramCache cache;
    cache.minValue = m_minValue;
    cache.maxValue = m_maxValue;
    cache.bins.assign(static_cast<size_t>(kHistogramBinCount), 0);
    m_histogramOutlierPopupShownForCurrentData = false;

    if (m_histogramSourceValues.empty() ||
        !std::isfinite(cache.minValue) ||
        !std::isfinite(cache.maxValue) ||
        cache.maxValue <= cache.minValue) {
        m_histogramCache = std::move(cache);
        return;
    }

    // 2. finite scalar 값만 정규화해 bin에 누적하고 y축 scale에 필요한 최대 count를 추적한다.
    const double minValue = static_cast<double>(cache.minValue);
    const double maxValue = static_cast<double>(cache.maxValue);
    const double valueSpan = maxValue - minValue;

    for (float value : m_histogramSourceValues) {
        if (!std::isfinite(value)) {
            continue;
        }

        const double normalized =
            (static_cast<double>(value) - minValue) / valueSpan;
        int binIndex = static_cast<int>(std::floor(
            normalized * static_cast<double>(kHistogramBinCount)));
        binIndex = std::clamp(binIndex, 0, kHistogramBinCount - 1);
        uint64_t& bin = cache.bins[static_cast<size_t>(binIndex)];
        ++bin;
        ++cache.totalCount;
        cache.maxCount = std::max(cache.maxCount, bin);
    }

    if (cache.totalCount == 0 || cache.maxCount == 0) {
        m_histogramCache = std::move(cache);
        return;
    }

    // 3. 한 bin에 값이 지나치게 몰린 경우 outlier 가능성을 UI warning으로 전달한다.
    cache.valid = true;
    cache.hasOutlierWarning =
        (static_cast<double>(cache.maxCount) / static_cast<double>(cache.totalCount)) >= 0.95;
    m_histogramCache = std::move(cache);
}

float ChargeDensityUI::valueToHistogramX(float value, float plotX, float plotWidth) const {
    if (!m_histogramCache.valid ||
        m_histogramCache.maxValue <= m_histogramCache.minValue ||
        plotWidth <= 0.0f) {
        return plotX;
    }

    const float normalized =
        (value - m_histogramCache.minValue) /
        (m_histogramCache.maxValue - m_histogramCache.minValue);
    return plotX + std::clamp(normalized, 0.0f, 1.0f) * plotWidth;
}

void ChargeDensityUI::renderValueDistributionGraph() {
    // 1. histogram cache와 canvas 폭이 유효하지 않으면 그래프를 그리지 않는다.
    if (!m_histogramCache.valid || m_histogramCache.bins.empty()) {
        ImGui::TextDisabled("No distribution data");
        return;
    }

    constexpr float kGraphHeight = 130.0f;
    const float graphWidth = ImGui::GetContentRegionAvail().x;
    if (graphWidth <= 32.0f) {
        return;
    }

    // 2. 분포가 한쪽으로 과도하게 몰린 데이터는 현재 데이터당 한 번만 modal warning을 띄운다.
    if (m_histogramCache.hasOutlierWarning &&
        !m_histogramOutlierPopupShownForCurrentData) {
        ImGui::OpenPopup("Value Distribution Warning");
        m_histogramOutlierPopupShownForCurrentData = true;
    }

    if (ImGui::BeginPopupModal("Value Distribution Warning",
                               nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped(
            "Extreme values may exist in the grid data. We recommend checking the simulation conditions.");
        if (ImGui::Button("OK")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // 3. ImGui draw list를 사용할 고정 크기 canvas와 plot 영역을 준비한다.
    const ImVec2 canvasMin = ImGui::GetCursorScreenPos();
    const ImVec2 canvasSize(graphWidth, kGraphHeight);
    const ImVec2 canvasMax(canvasMin.x + canvasSize.x, canvasMin.y + canvasSize.y);
    ImGui::InvisibleButton("##ValueDistributionGraph", canvasSize);
    const bool graphHovered = ImGui::IsItemHovered();

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImU32 backgroundColor = ImGui::GetColorU32(ImGuiCol_FrameBg);
    const ImU32 borderColor = ImGui::GetColorU32(ImGuiCol_Border);
    const ImU32 axisColor = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const ImU32 textColor = ImGui::GetColorU32(ImGuiCol_Text);
    const ImU32 barColor = ImGui::GetColorU32(ImVec4(0.36f, 0.58f, 0.82f, 0.82f));

    drawList->AddRectFilled(canvasMin, canvasMax, backgroundColor, 3.0f);
    drawList->AddRect(canvasMin, canvasMax, borderColor, 3.0f);

    const float leftMargin = 42.0f;
    const float rightMargin = 6.0f;
    const float topMargin = 14.0f;
    const float bottomMargin = 22.0f;
    const ImVec2 plotMin(canvasMin.x + leftMargin, canvasMin.y + topMargin);
    const ImVec2 plotMax(canvasMax.x - rightMargin, canvasMax.y - bottomMargin);
    const float plotWidth = std::max(1.0f, plotMax.x - plotMin.x);
    const float plotHeight = std::max(1.0f, plotMax.y - plotMin.y);

    drawList->AddLine(ImVec2(plotMin.x, plotMax.y), plotMax, axisColor, 1.0f);
    drawList->AddLine(ImVec2(plotMin.x, plotMin.y), ImVec2(plotMin.x, plotMax.y), axisColor, 1.0f);

    // 4. x/y축 label과 현재 count scale 모드를 표시한다.
    char minLabel[32] = {};
    char maxLabel[32] = {};
    std::snprintf(minLabel, sizeof(minLabel), "%.2e", m_histogramCache.minValue);
    std::snprintf(maxLabel, sizeof(maxLabel), "%.2e", m_histogramCache.maxValue);
    drawList->AddText(ImVec2(plotMin.x, plotMax.y + 4.0f), textColor, minLabel);
    const ImVec2 maxLabelSize = ImGui::CalcTextSize(maxLabel);
    drawList->AddText(ImVec2(plotMax.x - maxLabelSize.x, plotMax.y + 4.0f), textColor, maxLabel);
    drawList->AddText(ImVec2(canvasMin.x + 6.0f, canvasMin.y + 4.0f),
                      textColor,
                      m_histogramLogScale ? "Log Count" : "Count");
    const char* xAxisLabel = "Value";
    const ImVec2 xAxisSize = ImGui::CalcTextSize(xAxisLabel);
    drawList->AddText(ImVec2(plotMin.x + (plotWidth - xAxisSize.x) * 0.5f,
                             plotMax.y + 4.0f),
                      textColor,
                      xAxisLabel);

    // 5. histogram bin을 선형 또는 log scale count로 막대 그래프에 투영한다.
    const double displayMax = m_histogramLogScale
        ? std::log1p(static_cast<double>(m_histogramCache.maxCount))
        : static_cast<double>(m_histogramCache.maxCount);
    if (displayMax > 0.0) {
        const float binWidth = plotWidth / static_cast<float>(m_histogramCache.bins.size());
        for (size_t i = 0; i < m_histogramCache.bins.size(); ++i) {
            const uint64_t count = m_histogramCache.bins[i];
            if (count == 0) {
                continue;
            }
            const double displayCount = m_histogramLogScale
                ? std::log1p(static_cast<double>(count))
                : static_cast<double>(count);
            const float barHeight =
                static_cast<float>(displayCount / displayMax) * plotHeight;
            const float x0 = plotMin.x + static_cast<float>(i) * binWidth;
            const float x1 = std::min(plotMax.x, x0 + std::max(1.0f, binWidth));
            const float y0 = plotMax.y - barHeight;
            drawList->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, plotMax.y), barColor);
        }
    }

    // 6. 등가면 threshold 또는 slice window/level을 같은 value 축 위에 overlay로 그린다.
    auto drawValueLine = [&](float value, const ImVec4& color, float thickness) {
        if (value < m_histogramCache.minValue || value > m_histogramCache.maxValue) {
            return;
        }
        const float x = valueToHistogramX(value, plotMin.x, plotWidth);
        drawList->AddLine(ImVec2(x, plotMin.y),
                          ImVec2(x, plotMax.y),
                          ImGui::ColorConvertFloat4ToU32(color),
                          thickness);
    };

    if (m_histogramOverlayMode == HistogramOverlayMode::Isosurface) {
        if (m_showMultipleIsosurfaces) {
            drawValueLine(m_isoValuePositive,
                          ImVec4(m_isoColorPositive[0], m_isoColorPositive[1],
                                 m_isoColorPositive[2], m_isoColorPositive[3]),
                          2.0f);
            drawValueLine(m_isoValueNegative,
                          ImVec4(m_isoColorNegative[0], m_isoColorNegative[1],
                                 m_isoColorNegative[2], m_isoColorNegative[3]),
                          2.0f);
        } else if (m_showIsosurface) {
            drawValueLine(m_isoValue,
                          ImVec4(m_isoColor[0], m_isoColor[1], m_isoColor[2], m_isoColor[3]),
                          2.0f);
        }
    } else if (m_histogramOverlayMode == HistogramOverlayMode::WindowLevel) {
        const std::string activeKey = getActiveSliceSettingsKey();
        const SliceDisplaySettings* settings = findSliceDisplaySettingsForKey(activeKey);
        const bool hasSyncedWindow = settings && settings->hasSyncedVolumeDisplaySettings;

        double level = hasSyncedWindow
            ? settings->lastSyncedVolumeLevel
            : (static_cast<double>(settings ? settings->displayMin : m_displayMin) +
               static_cast<double>(settings ? settings->displayMax : m_displayMax)) * 0.5;
        double window = hasSyncedWindow
            ? settings->lastSyncedVolumeWindow
            : static_cast<double>((settings ? settings->displayMax : m_displayMax) -
                                  (settings ? settings->displayMin : m_displayMin));
        if (!std::isfinite(level)) {
            level = (static_cast<double>(m_histogramCache.minValue) +
                     static_cast<double>(m_histogramCache.maxValue)) * 0.5;
        }
        if (!std::isfinite(window) || window <= 0.0) {
            window = static_cast<double>(m_histogramCache.maxValue - m_histogramCache.minValue);
        }

        double bandMin = hasSyncedWindow
            ? static_cast<double>(settings->displayMin)
            : level - window * 0.5;
        double bandMax = hasSyncedWindow
            ? static_cast<double>(settings->displayMax)
            : level + window * 0.5;
        if (!std::isfinite(bandMin) || !std::isfinite(bandMax) || bandMax <= bandMin) {
            bandMin = level - window * 0.5;
            bandMax = level + window * 0.5;
        }
        bandMin = std::max(bandMin, static_cast<double>(m_histogramCache.minValue));
        bandMax = std::min(bandMax, static_cast<double>(m_histogramCache.maxValue));

        double colorRangeMin = bandMin;
        double colorRangeMax = bandMax;
        if (!std::isfinite(colorRangeMin) || !std::isfinite(colorRangeMax) ||
            colorRangeMax <= colorRangeMin) {
            colorRangeMin = static_cast<double>(m_histogramCache.minValue);
            colorRangeMax = static_cast<double>(m_histogramCache.maxValue);
        }
        const double colorMidpoint = hasSyncedWindow ? settings->lastSyncedColorMidpoint
                                                     : static_cast<double>(m_sliceColorMidpoint);
        const double colorSharpness = hasSyncedWindow ? settings->lastSyncedColorSharpness
                                                      : static_cast<double>(m_sliceColorSharpness);
        const common::ColorMapPreset preset = resolveSliceColorMapPresetForKey(activeKey);

        vtkSmartPointer<vtkColorTransferFunction> colorTransfer =
            vtkSmartPointer<vtkColorTransferFunction>::New();
        common::ApplyColorMapToTransferFunction(
            colorTransfer,
            preset,
            colorRangeMin,
            (colorRangeMin + colorRangeMax) * 0.5,
            colorRangeMax,
            colorMidpoint,
            colorSharpness);

        auto drawWindowGradientBand = [&](double minValue, double maxValue) {
            if (maxValue <= minValue) {
                return;
            }

            const float x0 = valueToHistogramX(static_cast<float>(minValue), plotMin.x, plotWidth);
            const float x1 = valueToHistogramX(static_cast<float>(maxValue), plotMin.x, plotWidth);
            const float bandPixelWidth = std::abs(x1 - x0);
            int segmentCount = std::clamp(
                static_cast<int>(std::ceil(bandPixelWidth)),
                32,
                160);
            segmentCount = std::max(
                1,
                std::min(segmentCount, static_cast<int>(std::ceil(bandPixelWidth))));

            for (int i = 0; i < segmentCount; ++i) {
                const double t0 = static_cast<double>(i) / static_cast<double>(segmentCount);
                const double t1 = static_cast<double>(i + 1) / static_cast<double>(segmentCount);
                const double sampleT = (t0 + t1) * 0.5;
                const double value = minValue + sampleT * (maxValue - minValue);
                double rgb[3] = {0.0, 0.0, 0.0};
                colorTransfer->GetColor(value, rgb);

                const float sx0 = x0 + static_cast<float>(t0) * (x1 - x0);
                const float sx1 = x0 + static_cast<float>(t1) * (x1 - x0);
                drawList->AddRectFilled(
                    ImVec2(sx0, plotMin.y),
                    ImVec2(sx1, plotMax.y),
                    ImGui::ColorConvertFloat4ToU32(ImVec4(
                        static_cast<float>(std::clamp(rgb[0], 0.0, 1.0)),
                        static_cast<float>(std::clamp(rgb[1], 0.0, 1.0)),
                        static_cast<float>(std::clamp(rgb[2], 0.0, 1.0)),
                        0.20f)));
            }
        };

        // slice display range는 반투명 colormap band와 window boundary line으로 표시한다.
        auto drawWindowBoundaryLines = [&](double minValue, double maxValue) {
            if (maxValue <= minValue) {
                return;
            }
            const ImVec4 boundaryColor(1.0f, 1.0f, 1.0f, 0.35f);
            drawValueLine(static_cast<float>(minValue), boundaryColor, 1.0f);
            drawValueLine(static_cast<float>(maxValue), boundaryColor, 1.0f);
        };

        if (bandMax > bandMin) {
            drawWindowGradientBand(bandMin, bandMax);
            drawWindowBoundaryLines(bandMin, bandMax);
        }

        double lineRgb[3] = {0.0, 0.0, 0.0};
        colorTransfer->GetColor(level, lineRgb);
        drawValueLine(static_cast<float>(level),
                      ImVec4(static_cast<float>(std::clamp(lineRgb[0], 0.0, 1.0)),
                             static_cast<float>(std::clamp(lineRgb[1], 0.0, 1.0)),
                             static_cast<float>(std::clamp(lineRgb[2], 0.0, 1.0)),
                             1.0f),
                      2.0f);
    }

    // 7. hover 위치를 bin 범위와 count tooltip으로 변환한다.
    if (graphHovered) {
        const ImVec2 mousePos = ImGui::GetIO().MousePos;
        if (mousePos.x >= plotMin.x && mousePos.x <= plotMax.x &&
            mousePos.y >= plotMin.y && mousePos.y <= plotMax.y) {
            const float normalized =
                std::clamp((mousePos.x - plotMin.x) / plotWidth, 0.0f, 0.999999f);
            const int binIndex = std::clamp(
                static_cast<int>(std::floor(normalized * static_cast<float>(m_histogramCache.bins.size()))),
                0,
                static_cast<int>(m_histogramCache.bins.size()) - 1);
            const float binSpan =
                (m_histogramCache.maxValue - m_histogramCache.minValue) /
                static_cast<float>(m_histogramCache.bins.size());
            const float binMin = m_histogramCache.minValue + binSpan * static_cast<float>(binIndex);
            const float binMax = (binIndex == static_cast<int>(m_histogramCache.bins.size()) - 1)
                ? m_histogramCache.maxValue
                : binMin + binSpan;
            const uint64_t count = m_histogramCache.bins[static_cast<size_t>(binIndex)];
            const std::string countText = formatIntegerWithCommas(
                static_cast<int64_t>(std::min<uint64_t>(
                    count,
                    static_cast<uint64_t>(std::numeric_limits<int64_t>::max()))));
            ImGui::BeginTooltip();
            ImGui::Text("Value: %.4e - %.4e", binMin, binMax);
            ImGui::Text("Count: %s", countText.c_str());
            ImGui::Text("Scale: %s", m_histogramLogScale ? "Log Count" : "Count");
            ImGui::EndTooltip();
        }
    }

    // 8. outlier warning은 modal을 닫은 뒤에도 그래프 아래에 축약 안내로 남긴다.
    if (m_histogramCache.hasOutlierWarning) {
        ImGui::TextColored(ImVec4(1.0f, 0.74f, 0.22f, 1.0f),
                           "Warning: Extreme values may exist in the grid data.");
    }
}

void ChargeDensityUI::renderInfoSection() {
    if (ImGui::TreeNodeEx("Data Information")) {
        // 1. grid 개수와 해상도를 조합해 데이터 규모를 먼저 요약한다.
        const size_t gridCount = m_gridDataEntries.size();
        if (gridCount >= 2) {
            ImGui::Text("Grid Size: %d x %d x %d x %zu Grid data",
                        m_gridShape[0], m_gridShape[1], m_gridShape[2], gridCount);
        } else {
            ImGui::Text("Grid Size: %d x %d x %d", m_gridShape[0], m_gridShape[1], m_gridShape[2]);
        }
        
        const int64_t pointMultiplier = (gridCount >= 2) ? static_cast<int64_t>(gridCount) : 1LL;
        const int64_t totalPoints =
            static_cast<int64_t>(m_gridShape[0]) *
            static_cast<int64_t>(m_gridShape[1]) *
            static_cast<int64_t>(m_gridShape[2]) *
            pointMultiplier;
        if (totalPoints < 1000000LL) {
            const std::string totalPointsText = formatIntegerWithCommas(totalPoints);
            ImGui::Text("Total Points: %s", totalPointsText.c_str());
        } else if (totalPoints < 1000000000LL) {
            const int64_t totalPointsM = totalPoints / 1000000LL;
            const std::string totalPointsText = formatIntegerWithCommas(totalPointsM);
            ImGui::Text("Total Points: %sM", totalPointsText.c_str());
        } else {
            const int64_t totalPointsB = totalPoints / 1000000000LL;
            const std::string totalPointsText = formatIntegerWithCommas(totalPointsB);
            ImGui::Text("Total Points: %sB", totalPointsText.c_str());
        }
        
        ImGui::Spacing();
        ImGui::Text("Value Range:");
        ImGui::Text("  Min: %.4e", m_minValue);
        ImGui::Text("  Max: %.4e", m_maxValue);

        // 2. histogram은 log/linear count toggle과 현재 overlay mode를 함께 반영해 그린다.
        ImGui::Spacing();
        ImGui::Text("Distribution:");
        ImGui::Checkbox("Log Count", &m_histogramLogScale);
        renderValueDistributionGraph();
        
        ImGui::TreePop();
    }
}

void ChargeDensityUI::renderIsosurfaceSection(const std::vector<GridMeshEntry>& gridMeshes) {
    if (ImGui::TreeNodeEx("Isosurface", ImGuiTreeNodeFlags_DefaultOpen)) {
        // 1. slider와 과학적 표기 직접 입력을 오갈 수 있도록 field별 direct input 상태를 정의한다.
        constexpr int kIsoDirectInputNone = 0;
        constexpr int kIsoDirectInputValue = 1;
        constexpr int kIsoDirectInputLevelPercent = 2;
        constexpr int kIsoDirectInputPositiveValue = 3;
        constexpr int kIsoDirectInputNegativeValue = 4;

        auto clearIsoDirectInput = [&]() {
            m_isoDirectInputTarget = kIsoDirectInputNone;
            m_isoDirectInputFocus = false;
        };

        auto isEnterPressed = []() {
            return ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
                ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false);
        };

        auto isEscapePressed = []() {
            return ImGui::IsKeyPressed(ImGuiKey_Escape, false);
        };

        struct DirectableSliderResult {
            bool changed { false };
            bool directCommitted { false };
        };

        auto renderDirectableIsoSlider = [&](const char* sliderLabel,
                                             const char* inputLabel,
                                             float& value,
                                             float minValue,
                                             float maxValue,
                                             const char* sliderFormat,
                                             const char* inputFormat,
                                             int target,
                                             bool allowDoubleClick) {
            // slider가 직접 입력 모드로 전환되면 Enter/blur로 commit하고 Escape로 취소한다.
            const float clampMin = std::min(minValue, maxValue);
            const float clampMax = std::max(minValue, maxValue);

            if (m_isoDirectInputTarget == target) {
                if (m_isoDirectInputFocus) {
                    ImGui::SetKeyboardFocusHere();
                    m_isoDirectInputFocus = false;
                }

                float inputValue = value;
                const bool inputCommitted = ImGui::InputFloat(
                    inputLabel,
                    &inputValue,
                    0.0f,
                    0.0f,
                    inputFormat,
                    ImGuiInputTextFlags_CharsScientific | ImGuiInputTextFlags_EnterReturnsTrue);
                const bool cancelInput = isEscapePressed();
                const bool inputDeactivatedAfterEdit = ImGui::IsItemDeactivatedAfterEdit();
                const bool inputDeactivated = ImGui::IsItemDeactivated();

                if (cancelInput) {
                    clearIsoDirectInput();
                    return DirectableSliderResult {};
                }
                if (inputCommitted || inputDeactivatedAfterEdit) {
                    value = std::clamp(inputValue, clampMin, clampMax);
                    clearIsoDirectInput();
                    return DirectableSliderResult { true, true };
                }
                if (inputDeactivated) {
                    clearIsoDirectInput();
                }
                return DirectableSliderResult {};
            }

            const bool changed = ImGui::SliderFloat(sliderLabel, &value, minValue, maxValue, sliderFormat);
            if (ImGui::IsItemHovered() &&
                (isEnterPressed() ||
                 (allowDoubleClick && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)))) {
                m_isoDirectInputTarget = target;
                m_isoDirectInputFocus = true;
            }
            return DirectableSliderResult { changed, false };
        };
        
        // 2. renderer에 로드된 scalar field가 없으면 후보 grid mesh visibility만 제어한다.
        if (!m_fileLoaded) {
            clearIsoDirectInput();
            if (hasGridDataEntries()) {
                ImGui::TextDisabled("Grid data available. Select grid data above.");
            } else if (gridMeshes.empty()) {
                ImGui::TextDisabled("No grid data loaded");
            } else {
                bool structureVisible = true;
                if (m_atomsSceneRuntime) {
                    int32_t structureId = m_atomsSceneRuntime->GetCurrentStructureId();
                    structureVisible = m_atomsSceneRuntime->IsStructureVisible(structureId);
                }

                ImGui::BeginDisabled(!structureVisible);
                MeshManager& meshManager = MeshManager::Instance();

                for (const auto& entry : gridMeshes) {
                    bool visible = entry.visible;
                    std::string displayName = entry.name;
                    if (!displayName.empty()) {
                        displayName[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(displayName[0])));
                    }
                    std::string label = "Show " + displayName;
                    if (ImGui::Checkbox(label.c_str(), &visible)) {
                        if (visible) {
                            mesh::infrastructure::LegacyMeshVolumeSettingsGateway volumeGateway;
                            mesh::application::VolumeDisplaySettingsService::SetUiVolumeMeshVisibility(
                                volumeGateway,
                                true);
                            meshManager.ShowMesh(entry.id);
                        } else {
                            meshManager.HideMesh(entry.id);
                        }
                    }
                }

                ImGui::EndDisabled();
            }

            ImGui::TreePop();
            return;
        }

        // 3. 단일 등가면 표시 flag를 renderer와 histogram overlay에 즉시 반영한다.
        if (ImGui::Checkbox("Show Isosurface", &m_showIsosurface)) {
            m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
            if (!m_showIsosurface &&
                (m_isoDirectInputTarget == kIsoDirectInputValue ||
                 m_isoDirectInputTarget == kIsoDirectInputLevelPercent)) {
                clearIsoDirectInput();
            }
            updateIsosurface();
        }
        
        if (!(m_showIsosurface && m_structureVisible) &&
            (m_isoDirectInputTarget == kIsoDirectInputValue ||
             m_isoDirectInputTarget == kIsoDirectInputLevelPercent)) {
            clearIsoDirectInput();
        }

        // 4. 단일 등가면이 실제 표시되는 경우에만 threshold와 color control을 활성화한다.
        if (m_showIsosurface && m_structureVisible) {
            ImGui::Indent();
            
            // Auto Value를 켜면 현재 데이터 범위에서 기본 iso value를 다시 계산한다.
            if (ImGui::Checkbox("Auto Value", &m_autoIsoValue)) {
                m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
                if (m_autoIsoValue) {
                    clearIsoDirectInput();
                    calculateDefaultIsoValue();
                    updateIsosurface();
                }
            }
            
            // Auto Value가 꺼진 상태에서만 사용자가 threshold를 직접 조정할 수 있다.
            ImGui::BeginDisabled(m_autoIsoValue);
            
            // 데이터 범위가 유효한 경우 실제 값 slider와 0~100% level slider를 함께 제공한다.
            float absMax = std::max(std::abs(m_minValue), std::abs(m_maxValue));
            if (absMax > 0) {
                // 실제 iso value는 더블클릭 또는 Enter로 직접 입력 모드에 들어갈 수 있다.
                const DirectableSliderResult isoValueResult = renderDirectableIsoSlider(
                    "Iso Value",
                    "Iso Value##IsoValueDirectInput",
                    m_isoValue,
                    m_minValue,
                    m_maxValue,
                    "%.4e",
                    "%.4e",
                    kIsoDirectInputValue,
                    true);
                if (isoValueResult.changed) {
                    m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
                    updateIsosurface();
                }

                // Level slider는 같은 값을 전체 범위 대비 백분율로 보여주는 보조 control이다.
                const float valueSpan = (m_maxValue - m_minValue);
                if (valueSpan > 0.0f) {
                    float percentage = (m_isoValue - m_minValue) / valueSpan * 100.0f;
                    const DirectableSliderResult levelPercentResult = renderDirectableIsoSlider(
                        "Level (%)",
                        "Level (%)##IsoLevelPercentDirectInput",
                        percentage,
                        0.0f,
                        100.0f,
                        "%.1f%%",
                        "%.4e",
                        kIsoDirectInputLevelPercent,
                        false);
                    if (levelPercentResult.changed) {
                        m_isoValue = m_minValue + valueSpan * percentage / 100.0f;
                        m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
                        updateIsosurface();
                    }
                }
            }
            
            ImGui::EndDisabled();
            
            // 색상 변경은 grid별 저장 값에 반영한 뒤 renderer material을 갱신한다.
            if (ImGui::ColorEdit4("Color##iso", m_isoColor, 
                    ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreview)) {
                m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
                storeIsoColorForLoadedGrid();
                updateIsosurface();
            }
            
            ImGui::Unindent();
        }
        
        ImGui::Spacing();
        
        // 5. 양/음 등가면은 별도 actor 목록을 재생성해야 하므로 toggle마다 rebuild한다.
        if (ImGui::Checkbox("Show +/- Isosurfaces", &m_showMultipleIsosurfaces)) {
            m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
            if (!m_showMultipleIsosurfaces &&
                (m_isoDirectInputTarget == kIsoDirectInputPositiveValue ||
                 m_isoDirectInputTarget == kIsoDirectInputNegativeValue)) {
                clearIsoDirectInput();
            }
            rebuildMultipleIsosurfaces();
            if (m_showMultipleIsosurfaces) {
                SPDLOG_INFO("Multiple isosurfaces enabled");
            }
        }
        
        if (!m_showMultipleIsosurfaces &&
            (m_isoDirectInputTarget == kIsoDirectInputPositiveValue ||
             m_isoDirectInputTarget == kIsoDirectInputNegativeValue)) {
            clearIsoDirectInput();
        }

        if (m_showMultipleIsosurfaces) {
            ImGui::Indent();
            
            // 양수 threshold와 색상은 positive isosurface actor에만 적용한다.
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.3f, 0.1f, 0.1f, 1.0f));
            const DirectableSliderResult positiveValueResult = renderDirectableIsoSlider(
                "+ Value",
                "+ Value##IsoPositiveValueDirectInput",
                m_isoValuePositive,
                0.0f,
                m_maxValue,
                "%.4e",
                "%.4e",
                kIsoDirectInputPositiveValue,
                false);
            if (positiveValueResult.changed) {
                m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
                rebuildMultipleIsosurfaces();
            }
            ImGui::PopStyleColor();
            
            if (ImGui::ColorEdit4("+ Color", m_isoColorPositive, 
                    ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreview)) {
                m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
                rebuildMultipleIsosurfaces();
            }
            
            // 음수 threshold와 색상은 negative isosurface actor에만 적용한다.
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.1f, 0.1f, 0.3f, 1.0f));
            const DirectableSliderResult negativeValueResult = renderDirectableIsoSlider(
                "- Value",
                "- Value##IsoNegativeValueDirectInput",
                m_isoValueNegative,
                m_minValue,
                0.0f,
                "%.4e",
                "%.4e",
                kIsoDirectInputNegativeValue,
                false);
            if (negativeValueResult.changed) {
                m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
                rebuildMultipleIsosurfaces();
            }
            ImGui::PopStyleColor();
            
            if (ImGui::ColorEdit4("- Color", m_isoColorNegative, 
                    ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreview)) {
                m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
                rebuildMultipleIsosurfaces();
            }
            
            ImGui::Unindent();
        }
        
        ImGui::TreePop();
    }
}

void ChargeDensityUI::renderSliceControls() {
    // 1. control 변경 여부를 previewDirty에 모아 마지막에 preview cache를 한 번만 무효화한다.
    bool previewDirty = false;
    const std::string activeSliceKey = getActiveSliceSettingsKey();

    // 2. slice visibility toggle은 renderer visibility와 preview 생성 여부를 함께 결정한다.
    if (ImGui::Checkbox("Show Slice", &m_showSlice)) {
        updateSlice();
        previewDirty = true;
    }
    
    ImGui::BeginDisabled(!m_showSlice);
    ImGui::Indent();
    
    const int millerPlaneValue =
        static_cast<int>(data::infrastructure::ChargeDensityRenderer::SlicePlane::Miller);

    // 3. 기본 결정면 preset 또는 Miller index 직접 정의 모드를 선택한다.
    const char* planeNames[] = {
        "(001)",
        "(010)",
        "(100)",
        "Define plane by Miller indices"
    };
    if (ImGui::Combo("Plane", &m_slicePlane, planeNames, 4)) {
        if (m_renderer) {
            m_renderer->setSlicePlane(
                static_cast<data::infrastructure::ChargeDensityRenderer::SlicePlane>(m_slicePlane)
            );
            m_renderer->setSliceMillerIndices(m_sliceMillerH, m_sliceMillerK, m_sliceMillerL);
        }
        previewDirty = true;
    }

    const bool isMillerMode = (m_slicePlane == millerPlaneValue);
    if (isMillerMode) {
        // 4. Miller mode에서는 h/k/l을 renderer에 전달하고 0,0,0 입력만 경고한다.
        bool millerChanged = false;
        millerChanged |= ImGui::SliderInt("h", &m_sliceMillerH, 0, 6);
        millerChanged |= ImGui::SliderInt("k", &m_sliceMillerK, 0, 6);
        millerChanged |= ImGui::SliderInt("l", &m_sliceMillerL, 0, 6);
        if (millerChanged) {
            if (m_renderer) {
                m_renderer->setSliceMillerIndices(m_sliceMillerH, m_sliceMillerK, m_sliceMillerL);
            }
            previewDirty = true;
        }
        if (m_sliceMillerH == 0 && m_sliceMillerK == 0 && m_sliceMillerL == 0) {
            ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.35f, 1.0f),
                               "h, k, l cannot all be 0.");
        }
    }
    
    // 5. slice 위치는 preset plane에서는 축별 label로, Miller mode에서는 일반 위치로 표시한다.
    const char* axisLabels[] = { "Z Position", "Y Position", "X Position" };
    const char* positionLabel = isMillerMode ? "Position" : axisLabels[m_slicePlane];
    if (ImGui::SliderFloat(positionLabel, &m_slicePosition, 0.0f, 1.0f, "%.3f")) {
        if (m_renderer) {
            m_renderer->setSlicePosition(m_slicePosition);
        }
        previewDirty = true;
    }
    
    if (isMillerMode) {
        // 6. Miller plane의 grid index는 가장 큰 축 해상도를 기준으로 position을 환산한다.
        const int maxDim = std::max({m_gridShape[0], m_gridShape[1], m_gridShape[2]});
        const int maxIndex = std::max(0, maxDim - 1);
        int gridIndex = static_cast<int>(std::round(m_slicePosition * static_cast<float>(maxIndex)));
        gridIndex = std::clamp(gridIndex, 0, maxIndex);
        if (ImGui::SliderInt("Grid Index", &gridIndex, 0, maxIndex)) {
            if (maxIndex > 0) {
                m_slicePosition = static_cast<float>(gridIndex) / static_cast<float>(maxIndex);
            } else {
                m_slicePosition = 0.0f;
            }
            if (m_renderer) {
                m_renderer->setSlicePosition(m_slicePosition);
            }
            previewDirty = true;
        }
    } else {
        // 7. preset plane은 선택한 축의 실제 grid index를 position slider와 양방향 동기화한다.
        int gridIndex = 0;
        switch (m_slicePlane) {
            case 0: gridIndex = static_cast<int>(m_slicePosition * m_gridShape[2]); break;
            case 1: gridIndex = static_cast<int>(m_slicePosition * m_gridShape[1]); break;
            case 2: gridIndex = static_cast<int>(m_slicePosition * m_gridShape[0]); break;
            default: break;
        }
        const int maxIndex = (m_slicePlane == 0) ? std::max(0, m_gridShape[2] - 1)
                           : (m_slicePlane == 1) ? std::max(0, m_gridShape[1] - 1)
                                                 : std::max(0, m_gridShape[0] - 1);
        if (ImGui::SliderInt("Grid Index", &gridIndex, 0, maxIndex)) {
            m_slicePosition = static_cast<float>(gridIndex) / static_cast<float>(maxIndex + 1);
            if (m_renderer) {
                m_renderer->setSlicePosition(m_slicePosition);
            }
            previewDirty = true;
        }
    }
    
    ImGui::Spacing();
    
    // 8. Auto Range는 slice display range를 데이터 min/max로 되돌리고 volume overlay 모드로 전환한다.
    if (ImGui::Checkbox("Auto Range", &m_autoRange)) {
        m_histogramOverlayMode = HistogramOverlayMode::WindowLevel;
        if (m_autoRange) {
            m_displayMin = m_minValue;
            m_displayMax = m_maxValue;
        }
        storeSliceDisplaySettingsForLoadedGrid();
        if (m_renderer) {
            syncSliceSettingsForRenderer(m_renderer.get(), activeSliceKey);
        }
        previewDirty = true;
    }
    
    ImGui::BeginDisabled(m_autoRange);
    
    const float rangeLower = std::min(m_minValue, m_maxValue);
    const float rangeUpper = std::max(m_minValue, m_maxValue);
    const ImGuiSliderFlags rangeSliderFlags = ImGuiSliderFlags_AlwaysClamp;
    bool applyRangeNow = false;

    // 9. Display Min/Max는 text editing 중에는 즉시 적용하지 않고 편집 종료 시점에 renderer에 반영한다.
    if (ImGui::SliderFloat("Display Min", &m_displayMin,
                           rangeLower, m_displayMax, "%.3f", rangeSliderFlags)) {
        const bool isTextEditing = ImGui::IsItemActive() && !ImGui::IsMouseDown(ImGuiMouseButton_Left);
        if (!isTextEditing) {
            applyRangeNow = true;
        }
    }
    const bool minEditFinished = ImGui::IsItemDeactivatedAfterEdit();

    if (ImGui::SliderFloat("Display Max", &m_displayMax,
                           m_displayMin, rangeUpper, "%.3f", rangeSliderFlags)) {
        const bool isTextEditing = ImGui::IsItemActive() && !ImGui::IsMouseDown(ImGuiMouseButton_Left);
        if (!isTextEditing) {
            applyRangeNow = true;
        }
    }
    const bool maxEditFinished = ImGui::IsItemDeactivatedAfterEdit();

    if (minEditFinished || maxEditFinished) {
        applyRangeNow = true;
    }

    if (applyRangeNow && m_renderer) {
        if (m_displayMin > m_displayMax) {
            std::swap(m_displayMin, m_displayMax);
        }
        m_histogramOverlayMode = HistogramOverlayMode::WindowLevel;
        storeSliceDisplaySettingsForLoadedGrid();
        syncSliceSettingsForRenderer(m_renderer.get(), activeSliceKey);
        previewDirty = true;
    }
    
    ImGui::EndDisabled();
    
    ImGui::Unindent();
    ImGui::EndDisabled();

    // 10. control 변경 결과를 preview cache와 실제 preview texture에 반영한다.
    if (previewDirty) {
        markSlicePreviewCachesDirty();
    }

    if (m_showSlice && m_slicePreviewDirty) {
        updateSlicePreview();
    }
}

void ChargeDensityUI::renderSlicePreview() {
    // 1. 현재 표시 가능한 slice target을 수집하고 PNG 버튼 활성화 여부를 결정한다.
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text("Slice Preview");
    const auto targets = collectSliceRenderTargets();
    const bool hasSliceTargets = !targets.empty();
    const float buttonWidth = ImGui::CalcTextSize("PNG").x + ImGui::GetStyle().FramePadding.x * 2.0f;
    float rightX = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - buttonWidth;
    ImGui::SameLine();
    ImGui::SetCursorPosX(rightX);
    ImGui::BeginDisabled(!m_showSlice || !hasSliceTargets);
    if (ImGui::SmallButton("PNG")) {
#ifdef __EMSCRIPTEN__
        // 2. WebAssembly에서는 popup 대상, visible grid, 첫 target 순서로 다운로드 source renderer를 고른다.
        data::infrastructure::ChargeDensityRenderer* pngRenderer = nullptr;
        std::string pngKey;
        if (!m_slicePopupKey.empty()) {
            auto popupTargetIt = std::find_if(targets.begin(), targets.end(),
                [&](const SliceRenderTarget& target) {
                    return target.key == m_slicePopupKey;
                });
            if (popupTargetIt != targets.end()) {
                pngRenderer = popupTargetIt->renderer;
                pngKey = popupTargetIt->key;
            }
        }
        if (!pngRenderer && !targets.empty()) {
            if (m_loadedFromGrid) {
                auto visibleIt = std::find_if(targets.begin(), targets.end(),
                    [&](const SliceRenderTarget& target) {
                        return isSliceGridVisibleByKey(target.key);
                    });
                if (visibleIt != targets.end()) {
                    pngRenderer = visibleIt->renderer;
                    pngKey = visibleIt->key;
                }
            }
        }
        if (!pngRenderer && !targets.empty()) {
            pngRenderer = targets.front().renderer;
            pngKey = targets.front().key;
        }
        if (pngRenderer) {
            syncSliceSettingsForRenderer(pngRenderer, pngKey);
        }

        // 3. 구조 파일명, charge density 파일명, 현재 구조 이름 순서로 다운로드 파일명을 만든다.
        std::string baseName;
        if (m_atomsSceneRuntime) {
            const std::string& loadedName = m_atomsSceneRuntime->GetLoadedFileName();
            if (!loadedName.empty()) {
                baseName = loadedName;
            }
        }
        if (baseName.empty()) {
            baseName = m_loadedFileName;
        }
        if (baseName.empty() && m_atomsSceneRuntime) {
            int32_t structureId = m_atomsSceneRuntime->GetCurrentStructureId();
            for (const auto& entry : m_atomsSceneRuntime->GetStructures()) {
                if (entry.id == structureId && !entry.name.empty()) {
                    baseName = entry.name;
                    break;
                }
            }
        }
        if (baseName.empty()) {
            baseName = "slice";
        }
        m_sliceDownloadName = baseName + ".slice.png";
        bool hasDownloadImage = false;
        if (pngRenderer) {
            // 4. renderer capture가 가능하면 그대로 사용하고, 실패하면 CPU rasterize fallback을 사용한다.
            hasDownloadImage = pngRenderer->captureRenderedSliceImage(
                m_sliceDownloadPixels,
                m_sliceDownloadWidth,
                m_sliceDownloadHeight);
            if (!hasDownloadImage) {
                hasDownloadImage = buildSliceImageForRenderer(
                    pngRenderer,
                    pngKey,
                    2000,
                    2000,
                    4096,
                    m_sliceDownloadPixels,
                    m_sliceDownloadWidth,
                    m_sliceDownloadHeight);
            }
        }
        if (hasDownloadImage) {
            download_slice_png(m_sliceDownloadPixels.data(),
                               m_sliceDownloadWidth,
                               m_sliceDownloadHeight,
                               m_sliceDownloadName.c_str(),
                               static_cast<int>(m_sliceDownloadName.size()));
        }
#endif
    }
    ImGui::EndDisabled();

    // 5. slice가 숨겨져 있거나 target이 없으면 preview 영역에 상태 안내만 남긴다.
    if (!m_showSlice) {
        ImGui::TextDisabled("Slice is hidden");
        return;
    }

    if (!hasSliceTargets) {
        ImGui::TextDisabled("Preview not available");
        return;
    }

    if (m_slicePreviewDirty) {
        updateSlicePreview();
    }

    // 6. 준비된 preview image들의 aspect ratio를 기준으로 child pane 높이를 계산한다.
    const ImGuiStyle& style = ImGui::GetStyle();
    const float targetWidth = std::max(
        1.0f,
        ImGui::GetContentRegionAvail().x - style.ScrollbarSize);
    const float labelHeight = ImGui::GetTextLineHeightWithSpacing();
    float previewPaneContentHeight = 0.0f;

    for (const auto& target : targets) {
        auto it = m_slicePreviewCaches.find(target.key);
        if (it == m_slicePreviewCaches.end()) {
            continue;
        }
        SlicePreviewCache& cache = it->second;
        if (cache.dirty) {
            updateSlicePreviewForTarget(target);
        }
        if (!cache.ready || cache.texture == 0 || cache.width <= 0 || cache.height <= 0) {
            continue;
        }

        const float aspect = static_cast<float>(cache.width) / static_cast<float>(cache.height);
        const float imageHeight = targetWidth / aspect;
        previewPaneContentHeight += imageHeight + labelHeight + style.ItemSpacing.y;
    }
    const float previewPaneMinHeight = labelHeight + style.ItemSpacing.y;
    const float previewPaneHeight = std::max(previewPaneContentHeight, previewPaneMinHeight);

    if (!ImGui::BeginChild("##SlicePreviewPane",
                           ImVec2(0.0f, previewPaneHeight),
                           false,
                           ImGuiWindowFlags_AlwaysVerticalScrollbar)) {
        ImGui::EndChild();
        return;
    }

    // 7. target별 inline preview texture를 그리고 클릭 시 원본 보기 popup을 연다.
    for (const auto& target : targets) {
        auto it = m_slicePreviewCaches.find(target.key);
        if (it == m_slicePreviewCaches.end()) {
            continue;
        }
        SlicePreviewCache& cache = it->second;
        if (cache.dirty) {
            updateSlicePreviewForTarget(target);
        }
        if (!cache.ready || cache.texture == 0 || cache.width <= 0 || cache.height <= 0) {
            continue;
        }

        float aspect = static_cast<float>(cache.width) / static_cast<float>(cache.height);
        float width = targetWidth;
        float height = width / aspect;

        ImGui::Image((ImTextureID)(uintptr_t)cache.texture,
                     ImVec2(width, height),
                     cache.flipVerticallyWhenRendering ? ImVec2(0.0f, 1.0f) : ImVec2(0.0f, 0.0f),
                     cache.flipVerticallyWhenRendering ? ImVec2(1.0f, 0.0f) : ImVec2(1.0f, 1.0f));
        if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            m_slicePopupKey = target.key;
            ImGui::OpenPopup(("Slice Original##" + target.key).c_str());
        }
        ImGui::TextDisabled("%s", target.label.c_str());

        const std::string popupId = "Slice Original##" + target.key;
        const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
        const float popupMargin = 20.0f;
        const float availableWidth = std::max(0.0f, displaySize.x - popupMargin * 2.0f);
        const float popupWidth = std::max(320.0f, availableWidth * 0.8f);
        const float popupHeight = std::max(240.0f, displaySize.y - popupMargin * 2.0f);
        const float popupX = std::max(popupMargin, (displaySize.x - popupWidth) * 0.5f);
        ImGui::SetNextWindowPos(ImVec2(popupX, popupMargin), ImGuiCond_Appearing);
        ImGui::SetNextWindowSize(ImVec2(popupWidth, popupHeight), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal(popupId.c_str(), nullptr)) {
            // 8. popup은 viewport 크기와 device pixel ratio에 맞춘 고해상도 cache를 별도로 유지한다.
            ImGui::Text("%s", target.label.c_str());
            ImGui::Separator();

            const float buttonHeight = ImGui::GetFrameHeightWithSpacing();
            ImVec2 imageArea = ImGui::GetContentRegionAvail();
            imageArea.y = std::max(80.0f, imageArea.y - buttonHeight);
            const std::string childId = "##SliceOriginalFit" + target.key;
            if (ImGui::BeginChild(childId.c_str(), imageArea, true,
                                  ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
                const ImVec2 avail = ImGui::GetContentRegionAvail();
                const ImVec2 framebufferScale = ImGui::GetIO().DisplayFramebufferScale;
                const float dprX = std::max(1.0f, framebufferScale.x);
                const float dprY = std::max(1.0f, framebufferScale.y);
                const int requestedWidth = std::max(1, static_cast<int>(std::round(avail.x * dprX)));
                const int requestedHeight = std::max(1, static_cast<int>(std::round(avail.y * dprY)));

                SlicePreviewCache& popupCache = m_slicePopupCaches[target.key];
                const bool popupSizeChanged = popupCache.requestedWidth != requestedWidth ||
                                              popupCache.requestedHeight != requestedHeight;
                if (popupSizeChanged || popupCache.dirty || !popupCache.ready || popupCache.texture == 0) {
                    // 9. renderer capture를 우선 시도하고, 실패하면 동일 color map으로 CPU image를 만든다.
                    popupCache.ready = false;
                    popupCache.dirty = false;
                    popupCache.requestedWidth = requestedWidth;
                    popupCache.requestedHeight = requestedHeight;
                    if (target.renderer) {
                        syncSliceSettingsForRenderer(target.renderer, target.key);
                        bool captured = target.renderer->captureRenderedSliceImage(
                            popupCache.pixels,
                            popupCache.width,
                            popupCache.height);
                        popupCache.flipVerticallyWhenRendering = !captured;
                        if (!captured) {
                            captured = buildSliceImageForRenderer(target.renderer,
                                                                  target.key,
                                                                  requestedWidth,
                                                                  requestedHeight,
                                                                  4096,
                                                                  popupCache.pixels,
                                                                  popupCache.width,
                                                                  popupCache.height);
                            popupCache.flipVerticallyWhenRendering = true;
                        }
                        if (captured) {
                            uploadSlicePreviewTexture(popupCache);
                            popupCache.ready = (popupCache.texture != 0);
                        }
                    }
                }

                // 10. popup cache가 아직 준비되지 않았으면 inline preview cache를 fallback으로 표시한다.
                const SlicePreviewCache* displayCache = &popupCache;
                if (!popupCache.ready || popupCache.texture == 0 ||
                    popupCache.width <= 0 || popupCache.height <= 0) {
                    displayCache = &cache;
                }

                const float srcW = std::max(1.0f, static_cast<float>(displayCache->width));
                const float srcH = std::max(1.0f, static_cast<float>(displayCache->height));
                const float scaleX = avail.x / srcW;
                const float scaleY = avail.y / srcH;
                const float scale = std::max(0.01f, std::min(scaleX, scaleY));
                const float drawW = srcW * scale;
                const float drawH = srcH * scale;

                // 11. 원본 비율을 유지한 채 popup child 영역 중앙에 image를 배치한다.
                const float offsetX = std::max(0.0f, (avail.x - drawW) * 0.5f);
                const float offsetY = std::max(0.0f, (avail.y - drawH) * 0.5f);
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offsetX);
                ImGui::SetCursorPosY(ImGui::GetCursorPosY() + offsetY);

                ImGui::Image((ImTextureID)(uintptr_t)displayCache->texture,
                             ImVec2(drawW, drawH),
                             displayCache->flipVerticallyWhenRendering ? ImVec2(0.0f, 1.0f) : ImVec2(0.0f, 0.0f),
                             displayCache->flipVerticallyWhenRendering ? ImVec2(1.0f, 0.0f) : ImVec2(1.0f, 1.0f));
            }
            ImGui::EndChild();
            if (ImGui::Button("Close")) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        ImGui::Spacing();
    }
    ImGui::EndChild();
}

void ChargeDensityUI::updateIsosurface() {
    if (!m_renderer) return;

    // 1. grid 전환 전에 사용자가 조정한 단일 등가면 color/value를 grid key별 상태에 저장한다.
    storeIsoColorForLoadedGrid();

    // 2. renderer별 visibility, threshold, color를 같은 규칙으로 적용한다.
    auto applyToRenderer = [&](data::infrastructure::ChargeDensityRenderer* renderer,
                               const std::string& gridKey,
                               bool gridVisible) {
        if (!renderer) {
            return;
        }
        const bool shouldShow = m_showIsosurface && m_structureVisible && gridVisible;
        renderer->setIsosurfaceVisible(shouldShow);
        if (shouldShow) {
            const std::array<float, 4> color = gridKey.empty()
                ? std::array<float, 4>{ m_isoColor[0], m_isoColor[1], m_isoColor[2], m_isoColor[3] }
                : getIsoColorForGridKey(gridKey);
            const float isoValue = gridKey.empty()
                ? m_isoValue
                : getIsoValueForGridKey(gridKey);
            renderer->setIsosurfaceValue(isoValue);
            renderer->setIsosurfaceColor(
                color[0], color[1], color[2], color[3]);
        }
    };

    // 3. 파일 직접 로드 경로는 메인 renderer 하나만 갱신한다.
    if (!m_loadedFromGrid || m_gridDataEntries.empty()) {
        applyToRenderer(m_renderer.get(), std::string(), true);
        return;
    }

    // 4. 외부 grid 경로는 활성 grid와 보조 renderer를 각각의 visibility map에 맞춘다.
    const std::string activeKey = toLowerCopy(m_loadedFileName);
    applyToRenderer(m_renderer.get(), activeKey, isSimpleGridVisibleByKey(activeKey));

    for (auto& [key, renderer] : m_auxRenderers) {
        applyToRenderer(renderer.get(), key, isSimpleGridVisibleByKey(key));
    }
}

void ChargeDensityUI::rebuildMultipleIsosurfaces() {
    if (!m_renderer) return;

    // 1. 각 renderer의 기존 다중 등가면 actor를 지운 뒤 현재 +/- 값으로 다시 만든다.
    auto applyToRenderer = [&](data::infrastructure::ChargeDensityRenderer* renderer, bool gridVisible) {
        if (!renderer) {
            return;
        }
        renderer->clearIsosurfaces();
        if (!m_showMultipleIsosurfaces || !renderer->hasData() || !m_structureVisible || !gridVisible) {
            return;
        }

        if (m_isoValuePositive >= m_minValue && m_isoValuePositive <= m_maxValue) {
            renderer->addIsosurface(
                m_isoValuePositive,
                m_isoColorPositive[0], m_isoColorPositive[1],
                m_isoColorPositive[2], m_isoColorPositive[3]);
        }

        if (m_isoValueNegative >= m_minValue && m_isoValueNegative <= m_maxValue) {
            renderer->addIsosurface(
                m_isoValueNegative,
                m_isoColorNegative[0], m_isoColorNegative[1],
                m_isoColorNegative[2], m_isoColorNegative[3]);
        }
    };

    // 2. 파일 직접 로드는 메인 renderer, grid 로드는 활성/보조 renderer 전체에 적용한다.
    if (!m_loadedFromGrid || m_gridDataEntries.empty()) {
        applyToRenderer(m_renderer.get(), true);
        return;
    }

    const std::string activeKey = toLowerCopy(m_loadedFileName);
    applyToRenderer(m_renderer.get(), isSimpleGridVisibleByKey(activeKey));

    for (auto& [key, renderer] : m_auxRenderers) {
        applyToRenderer(renderer.get(), isSimpleGridVisibleByKey(key));
    }
}

void ChargeDensityUI::updateAllRendererVisibility() {
    // 표시 모드 간 배타/동시 상태가 바뀌었을 때 모든 renderer 계층을 같은 구조 visibility에 맞춘다.
    updateIsosurface();
    rebuildMultipleIsosurfaces();
    updateSlice();
    updateMagnetizationArrowRenderer();
}

void ChargeDensityUI::updateSlice() {
    if (!m_renderer) {
        return;
    }

    // 1. renderer별 slice plane/range/color 설정을 적용한 뒤 실제 visibility를 계산한다.
    auto applyToRenderer = [&](data::infrastructure::ChargeDensityRenderer* renderer,
                               const std::string& key,
                               bool gridVisible) {
        if (!renderer) {
            return;
        }
        syncSliceSettingsForRenderer(renderer, key);
        const bool shouldShow = m_showSlice && m_structureVisible && gridVisible;
        renderer->setSliceVisible(shouldShow);
    };

    // 2. 파일 직접 로드는 메인 renderer 하나만 갱신한다.
    if (!m_loadedFromGrid || m_gridDataEntries.empty()) {
        applyToRenderer(m_renderer.get(), getActiveSliceSettingsKey(), true);
        return;
    }

    // 3. 외부 grid 경로는 grid별 slice visibility map에 따라 활성/보조 renderer를 갱신한다.
    const std::string activeKey = toLowerCopy(m_loadedFileName);
    applyToRenderer(m_renderer.get(), activeKey, isSliceGridVisibleByKey(activeKey));

    for (auto& [key, renderer] : m_auxRenderers) {
        applyToRenderer(renderer.get(), key, isSliceGridVisibleByKey(key));
    }
}

void ChargeDensityUI::calculateDefaultIsoValue() {
    // 1. 값 범위가 양수 또는 음수로 치우친 경우 극값의 10%를 기본 단일 iso value로 사용한다.
    // 범위가 한쪽으로 명확하지 않으면 중간값을 fallback으로 둔다.
    if (m_maxValue > 0) {
        m_isoValue = m_maxValue * 0.1f;
    } else if (m_minValue < 0) {
        m_isoValue = m_minValue * 0.1f;
    } else {
        m_isoValue = (m_minValue + m_maxValue) * 0.5f;
    }
    
    // 2. +/- 다중 등가면의 기본값은 각각 양수/음수 극값의 10%로 시작한다.
    m_isoValuePositive = m_maxValue * 0.1f;
    m_isoValueNegative = m_minValue * 0.1f;
    
    SPDLOG_DEBUG("Default iso value: {:.4e}", m_isoValue);
}

bool ChargeDensityUI::loadFromParseResult(
    const infrastructure::ChgcarParser::ParseResult& result) 
{
    SPDLOG_INFO("Loading charge density from parse result");
    return loadFromParseResultInternal(result, "CHGCAR", false, true);
}

void ChargeDensityUI::setGridDataEntries(std::vector<GridDataEntry>&& entries) {
    // 1. 새 grid 목록을 소유하고 기존 renderer/cache/visibility state를 grid 기준으로 초기화한다.
    m_gridDataEntries = std::move(entries);
    m_selectedGridDataIndex = 0;
    m_showSlice = false;
    for (auto& [_, renderer] : m_auxRenderers) {
        if (renderer) {
            renderer->clear();
        }
    }
    m_auxRenderers.clear();
    m_simpleGridVisibility.clear();
    m_sliceGridVisibility.clear();
    m_simpleGridIsoValues.clear();
    m_simpleGridIsoColors.clear();
    m_sliceDisplaySettings.clear();
    if (m_magnetizationArrowRenderer) {
        m_magnetizationArrowRenderer->clear();
    }
    m_magnetizationArrowData = MagnetizationArrowData{};
    m_magnetizationArrowSelected = false;
    m_magnetizationArrowVisible = false;
    m_magnetizationArrowVisibilityByAtomId.clear();
    m_histogramSourceValues.clear();
    invalidateHistogramCache();

    // 2. grid별 visibility와 등가면 color 기본값을 준비하고 첫 grid만 기본 등가면 대상으로 켠다.
    const std::array<float, 4> defaultColor = { m_isoColor[0], m_isoColor[1], m_isoColor[2], m_isoColor[3] };
    for (const auto& entry : m_gridDataEntries) {
        const std::string key = toLowerCopy(entry.name);
        m_simpleGridVisibility[key] = false;
        m_sliceGridVisibility[key] = false;
        m_simpleGridIsoColors[key] = defaultColor;
    }
    if (!m_gridDataEntries.empty()) {
        m_simpleGridVisibility[toLowerCopy(m_gridDataEntries.front().name)] = true;
    }

    // 3. magnetization component grid가 함께 들어온 경우 arrow data를 만들고 첫 grid를 즉시 로드한다.
    rebuildMagnetizationArrowData();
    if (!m_gridDataEntries.empty() && (!m_fileLoaded || m_loadedFromGrid)) {
        loadFromGridEntry(0);
    }
}

bool ChargeDensityUI::hasGridDataEntries() const {
    return !m_gridDataEntries.empty();
}

bool ChargeDensityUI::isAnySimpleGridVisible() const {
    if (m_gridDataEntries.empty()) {
        return false;
    }
    for (const auto& entry : m_gridDataEntries) {
        const std::string key = toLowerCopy(entry.name);
        auto it = m_simpleGridVisibility.find(key);
        if (it != m_simpleGridVisibility.end() && it->second) {
            return true;
        }
    }
    return false;
}

bool ChargeDensityUI::isAnySliceGridVisible() const {
    if (m_gridDataEntries.empty()) {
        return m_showSlice;
    }
    for (const auto& entry : m_gridDataEntries) {
        const std::string key = toLowerCopy(entry.name);
        auto it = m_sliceGridVisibility.find(key);
        if (it != m_sliceGridVisibility.end() && it->second) {
            return true;
        }
    }
    return false;
}

bool ChargeDensityUI::isAnyIsosurfaceVisible() const {
    const bool hasVisibleMode = m_showIsosurface || m_showMultipleIsosurfaces;
    if (!hasVisibleMode || !m_structureVisible) {
        return false;
    }
    if (!m_loadedFromGrid || m_gridDataEntries.empty()) {
        return true;
    }
    return isAnySimpleGridVisible();
}

bool ChargeDensityUI::hasMagnetizationArrowData() const {
    return m_magnetizationArrowData.available;
}

bool ChargeDensityUI::isMagnetizationArrowVisible() const {
    return m_magnetizationArrowData.available &&
           m_magnetizationArrowVisible &&
           m_structureVisible;
}

void ChargeDensityUI::setMagnetizationArrowVisible(bool visible) {
    m_magnetizationArrowVisible = visible && hasMagnetizationArrowData();
    if (m_magnetizationArrowVisible) {
        updateMagnetizationArrowRenderer();
    } else {
        m_arrowDirectInputTarget = 0;
        m_arrowDirectInputFocus = false;
        if (m_magnetizationArrowRenderer) {
            m_magnetizationArrowRenderer->setVisible(false);
        }
    }
}

std::vector<ChargeDensityUI::MagnetizationArrowEntry>
ChargeDensityUI::getMagnetizationArrowEntries() const {
    // 1. renderer에 넘기는 sample과 같은 기준으로 현재 atom별 arrow 항목을 생성한다.
    std::vector<data::infrastructure::MagnetizationArrowSample> samples;
    buildMagnetizationArrowSamples(samples);

    // 2. UI tree가 필요한 metadata만 public entry 형태로 복사한다.
    std::vector<MagnetizationArrowEntry> entries;
    entries.reserve(samples.size());
    for (const auto& sample : samples) {
        if (sample.atomId == 0) {
            continue;
        }

        MagnetizationArrowEntry entry;
        entry.atomId = sample.atomId;
        entry.element = sample.element;
        entry.label = sample.label;
        entry.visible = sample.visible;
        entry.isSurrounding = sample.isSurrounding;
        entry.originalAtomId = sample.originalAtomId;
        entries.push_back(std::move(entry));
    }
    return entries;
}

std::vector<ChargeDensityUI::MagnetizationArrowTreeEntry>
ChargeDensityUI::getMagnetizationArrowTreeEntries() const {
    // 1. flat arrow entry를 원본 atom id 기준 tree 구조로 재구성한다.
    const auto entries = getMagnetizationArrowEntries();
    std::vector<MagnetizationArrowTreeEntry> treeEntries;
    std::unordered_map<uint32_t, size_t> groupIndexByOriginalAtomId;

    int32_t structureId = -1;
    if (m_atomsSceneRuntime) {
        structureId = m_atomsSceneRuntime->GetChargeDensityStructureId();
        if (structureId < 0) {
            structureId = m_atomsSceneRuntime->GetCurrentStructureId();
        }
    }

    // 2. 원본 atom label을 안정적으로 만들기 위해 현재 구조의 원본 atom serial을 먼저 수집한다.
    std::unordered_map<uint32_t, size_t> originalSerialByAtomId;
    std::unordered_map<uint32_t, const atoms::domain::AtomInfo*> originalAtomById;
    originalSerialByAtomId.reserve(atoms::domain::createdAtoms.size());
    originalAtomById.reserve(atoms::domain::createdAtoms.size());
    for (size_t atomIndex = 0; atomIndex < atoms::domain::createdAtoms.size(); ++atomIndex) {
        const auto& atom = atoms::domain::createdAtoms[atomIndex];
        if (atom.id == 0 || (structureId >= 0 && atom.structureId != structureId)) {
            continue;
        }
        originalSerialByAtomId[atom.id] = atomIndex + 1;
        originalAtomById[atom.id] = &atom;
    }

    // 3. original arrow가 없는 surrounding-only 항목도 tree root를 만들 수 있도록 fallback label을 제공한다.
    auto syntheticOriginalLabel = [&](uint32_t originalAtomId) {
        auto atomIt = originalAtomById.find(originalAtomId);
        if (atomIt != originalAtomById.end() && atomIt->second) {
            return makeMagnetizationArrowLabel(*atomIt->second, originalSerialByAtomId);
        }
        return std::string("Original #?");
    };

    auto syntheticOriginalElement = [&](uint32_t originalAtomId, const std::string& fallbackElement) {
        auto atomIt = originalAtomById.find(originalAtomId);
        if (atomIt != originalAtomById.end() && atomIt->second) {
            return atomIt->second->symbol;
        }
        return fallbackElement.empty() ? std::string("Unknown") : fallbackElement;
    };

    // 4. 원본 atom id별 tree group을 보장하고, original/surrounding 항목을 각각 배치한다.
    auto ensureGroup = [&](uint32_t originalAtomId,
                           uint32_t fallbackGroupKey,
                           const std::string& fallbackElement) -> MagnetizationArrowTreeEntry& {
        const uint32_t groupKey = originalAtomId == 0
            ? fallbackGroupKey
            : originalAtomId;
        auto groupIt = groupIndexByOriginalAtomId.find(groupKey);
        if (groupIt != groupIndexByOriginalAtomId.end()) {
            return treeEntries[groupIt->second];
        }

        MagnetizationArrowTreeEntry treeEntry;
        treeEntry.original.atomId = groupKey;
        treeEntry.original.originalAtomId = originalAtomId;
        treeEntry.original.isSurrounding = false;
        treeEntry.original.visible = false;
        treeEntry.original.element = syntheticOriginalElement(originalAtomId, fallbackElement);
        treeEntry.original.label = syntheticOriginalLabel(originalAtomId);
        groupIndexByOriginalAtomId[groupKey] = treeEntries.size();
        treeEntries.push_back(std::move(treeEntry));
        return treeEntries.back();
    };

    for (const auto& entry : entries) {
        if (!entry.isSurrounding) {
            auto& treeEntry = ensureGroup(entry.atomId, entry.atomId, entry.element);
            treeEntry.original = entry;
            treeEntry.hasOriginalArrow = true;
            continue;
        }

        auto& treeEntry = ensureGroup(entry.originalAtomId, entry.atomId, entry.element);
        treeEntry.surrounding.push_back(entry);
    }

    return treeEntries;
}

std::vector<ChargeDensityUI::MagnetizationArrowElementGroupEntry>
ChargeDensityUI::getMagnetizationArrowElementGroups() const {
    // 1. tree 항목을 element symbol 기준 ordered map에 모은다.
    auto treeEntries = getMagnetizationArrowTreeEntries();
    std::map<std::string, std::vector<MagnetizationArrowTreeEntry>> atomsByElement;
    for (auto& treeEntry : treeEntries) {
        const std::string element = treeEntry.original.element.empty()
            ? std::string("Unknown")
            : treeEntry.original.element;
        atomsByElement[element].push_back(std::move(treeEntry));
    }

    // 2. public UI가 그대로 순회할 수 있는 group vector로 변환한다.
    std::vector<MagnetizationArrowElementGroupEntry> groups;
    groups.reserve(atomsByElement.size());
    for (auto& [element, atoms] : atomsByElement) {
        MagnetizationArrowElementGroupEntry group;
        group.element = element;
        group.atoms = std::move(atoms);
        groups.push_back(std::move(group));
    }
    return groups;
}

bool ChargeDensityUI::setMagnetizationArrowEntryVisible(uint32_t atomId, bool visible) {
    if (atomId == 0 || !hasMagnetizationArrowData()) {
        return false;
    }

    // atom별 visibility map을 갱신한 뒤 전체 arrow renderer 표시 여부를 다시 계산한다.
    m_magnetizationArrowVisibilityByAtomId[atomId] = visible;
    m_magnetizationArrowVisible = isAnyMagnetizationArrowEntryVisible();

    if (m_magnetizationArrowVisible || m_magnetizationArrowSelected) {
        updateMagnetizationArrowRenderer();
    } else if (m_magnetizationArrowRenderer) {
        m_magnetizationArrowRenderer->setVisible(false);
    }
    return true;
}

bool ChargeDensityUI::setMagnetizationArrowEntriesVisible(const std::vector<uint32_t>& atomIds, bool visible) {
    if (atomIds.empty() || !hasMagnetizationArrowData()) {
        return false;
    }

    // 유효한 atom id만 일괄 갱신하고 하나도 없으면 호출자에게 실패를 반환한다.
    bool updated = false;
    for (uint32_t atomId : atomIds) {
        if (atomId == 0) {
            continue;
        }
        m_magnetizationArrowVisibilityByAtomId[atomId] = visible;
        updated = true;
    }
    if (!updated) {
        return false;
    }

    m_magnetizationArrowVisible = visible || isAnyMagnetizationArrowEntryVisible();

    if (m_magnetizationArrowVisible || m_magnetizationArrowSelected) {
        updateMagnetizationArrowRenderer();
    } else if (m_magnetizationArrowRenderer) {
        m_magnetizationArrowRenderer->setVisible(false);
    }
    return true;
}

void ChargeDensityUI::setAllMagnetizationArrowEntriesVisible(bool visible) {
    setMagnetizationArrowGroupVisible(visible);
}

void ChargeDensityUI::setMagnetizationArrowGroupVisible(bool visible) {
    if (!hasMagnetizationArrowData()) {
        return;
    }

    // 현재 샘플링 가능한 모든 arrow 항목을 같은 visibility로 맞춘다.
    const auto entries = getMagnetizationArrowEntries();
    for (const auto& entry : entries) {
        if (entry.atomId != 0) {
            m_magnetizationArrowVisibilityByAtomId[entry.atomId] = visible;
        }
    }

    m_magnetizationArrowVisible = visible && !entries.empty();

    if (m_magnetizationArrowVisible || m_magnetizationArrowSelected) {
        updateMagnetizationArrowRenderer();
    } else if (m_magnetizationArrowRenderer) {
        m_magnetizationArrowRenderer->setVisible(false);
    }
}

bool ChargeDensityUI::isAnyMagnetizationArrowEntryVisible() const {
    const auto entries = getMagnetizationArrowEntries();
    for (const auto& entry : entries) {
        if (entry.visible) {
            return true;
        }
    }
    return false;
}

bool ChargeDensityUI::areAllMagnetizationArrowEntriesVisible() const {
    const auto entries = getMagnetizationArrowEntries();
    if (entries.empty()) {
        return false;
    }
    for (const auto& entry : entries) {
        if (!entry.visible) {
            return false;
        }
    }
    return true;
}

bool ChargeDensityUI::selectMagnetizationArrow() {
    if (!hasMagnetizationArrowData()) {
        return false;
    }

    // 1. grid별 iso/slice 상태를 저장한 뒤 arrow mode를 선택한다.
    storeIsoColorForLoadedGrid();
    storeSliceDisplaySettingsForLoadedGrid();

    // 2. 자기화 화살표는 등가면/slice 표시와 배타적으로 선택되므로 다른 표시 flag를 끈다.
    m_magnetizationArrowSelected = true;
    m_magnetizationArrowVisible = true;
    m_showIsosurface = false;
    m_showMultipleIsosurfaces = false;
    m_showSlice = false;
    for (auto& [key, _] : m_simpleGridVisibility) {
        m_simpleGridVisibility[key] = false;
    }
    for (auto& [key, _] : m_sliceGridVisibility) {
        m_sliceGridVisibility[key] = false;
    }
    updateAllRendererVisibility();
    return true;
}

void ChargeDensityUI::refreshMagnetizationArrowSamples() {
    if (m_magnetizationArrowVisible || m_magnetizationArrowSelected) {
        updateMagnetizationArrowRenderer();
    }
}

std::vector<ChargeDensityUI::SimpleGridEntry> ChargeDensityUI::getSimpleGridEntries() const {
    std::vector<SimpleGridEntry> entries;
    entries.reserve(m_gridDataEntries.size());
    for (const auto& entry : m_gridDataEntries) {
        SimpleGridEntry item;
        item.name = entry.name;
        item.visible = isSimpleGridVisibleByKey(toLowerCopy(entry.name));
        entries.push_back(std::move(item));
    }
    return entries;
}

std::vector<ChargeDensityUI::SliceGridEntry> ChargeDensityUI::getSliceGridEntries() const {
    std::vector<SliceGridEntry> entries;
    if (m_loadedFromGrid && !m_gridDataEntries.empty()) {
        entries.reserve(m_gridDataEntries.size());
        for (const auto& entry : m_gridDataEntries) {
            SliceGridEntry item;
            item.name = entry.name;
            item.visible = isSliceGridVisibleByKey(toLowerCopy(entry.name));
            entries.push_back(std::move(item));
        }
        return entries;
    }
    if (m_renderer && m_renderer->hasData()) {
        SliceGridEntry item;
        item.name = m_loadedFileName.empty() ? "Charge Density" : m_loadedFileName;
        item.visible = m_showSlice;
        entries.push_back(std::move(item));
    }
    return entries;
}

bool ChargeDensityUI::setSimpleGridVisible(const std::string& gridName, bool visible) {
    return handleGridMeshVisibilityChange(gridName, visible);
}

bool ChargeDensityUI::setSliceGridVisible(const std::string& gridName, bool visible) {
    // 파일 직접 로드 상태에서는 grid별 map 대신 전체 slice 표시 flag를 바꾼다.
    if (!m_loadedFromGrid || m_gridDataEntries.empty()) {
        setSliceVisible(visible);
        return true;
    }
    if (gridName.empty()) {
        return false;
    }

    const int index = findGridEntryIndexByName(gridName);
    if (index < 0) {
        return false;
    }

    const std::string canonicalName = m_gridDataEntries[index].name;
    const std::string key = toLowerCopy(canonicalName);
    m_sliceGridVisibility[key] = visible;

    // visible 전환 시 활성 grid는 메인 renderer에, 다른 grid는 보조 renderer에 준비한다.
    if (visible) {
        if (!m_fileLoaded || !m_loadedFromGrid) {
            m_selectedGridDataIndex = index;
            if (!loadFromGridEntry(index)) {
                return false;
            }
        } else if (!equalsIgnoreCase(m_loadedFileName, canonicalName)) {
            if (!ensureAuxRendererForGrid(canonicalName)) {
                return false;
            }
        }
        m_showSlice = true;
    } else if (!isAnySliceGridVisible()) {
        m_showSlice = false;
    }

    // renderer visibility와 preview cache는 grid visibility 변경 직후 동기화한다.
    updateSlice();
    markSlicePreviewCachesDirty();
    return true;
}

bool ChargeDensityUI::selectSimpleGridByName(const std::string& gridName) {
    if (gridName.empty() || m_gridDataEntries.empty()) {
        return false;
    }

    // 1. 선택할 grid를 canonical name 기준으로 찾고 자기화 arrow mode를 해제한다.
    const int index = findGridEntryIndexByName(gridName);
    if (index < 0) {
        return false;
    }

    m_magnetizationArrowSelected = false;
    setMagnetizationArrowVisible(false);
    m_selectedGridDataIndex = index;
    const std::string canonicalName = m_gridDataEntries[index].name;

    // 2. 현재 메인 renderer가 다른 grid를 들고 있으면 선택한 grid를 메인 renderer로 로드한다.
    if (!m_fileLoaded || !m_loadedFromGrid || !equalsIgnoreCase(m_loadedFileName, canonicalName)) {
        if (!loadFromGridEntryInternal(index, false, false)) {
            return false;
        }
    }

    // 3. grid 전환 후 모든 표시 모드의 renderer visibility를 새 선택 상태로 맞춘다.
    updateAllRendererVisibility();
    return true;
}

bool ChargeDensityUI::selectSliceGridByName(const std::string& gridName) {
    if (gridName.empty() || m_gridDataEntries.empty()) {
        return false;
    }

    // 1. slice source grid를 찾고 자기화 arrow mode를 해제한다.
    const int index = findGridEntryIndexByName(gridName);
    if (index < 0) {
        return false;
    }

    m_magnetizationArrowSelected = false;
    setMagnetizationArrowVisible(false);
    const std::string canonicalName = m_gridDataEntries[index].name;

    // 2. 아직 renderer data가 없거나 다른 grid라면 메인/보조 renderer 중 필요한 쪽을 준비한다.
    if (!m_fileLoaded || !m_loadedFromGrid) {
        m_selectedGridDataIndex = index;
        if (!loadFromGridEntry(index)) {
            return false;
        }
    } else if (!equalsIgnoreCase(m_loadedFileName, canonicalName)) {
        if (!ensureAuxRendererForGrid(canonicalName)) {
            return false;
        }
    }

    // 3. slice 선택은 단일 선택 UX이므로 다른 slice grid visibility를 끄고 선택 grid만 켠다.
    for (const auto& entry : m_gridDataEntries) {
        m_sliceGridVisibility[toLowerCopy(entry.name)] = false;
    }
    m_sliceGridVisibility[toLowerCopy(canonicalName)] = true;
    m_showSlice = true;
    m_selectedGridDataIndex = index;

    // 4. renderer와 preview cache를 새 slice target 기준으로 갱신한다.
    updateSlice();
    markSlicePreviewCachesDirty();
    return true;
}

bool ChargeDensityUI::activateIsosurfaceGridByName(const std::string& gridName) {
    if (gridName.empty() || m_gridDataEntries.empty()) {
        return false;
    }

    // 1. 등가면을 켤 grid를 찾고 배타적인 자기화 arrow 선택을 해제한다.
    const int index = findGridEntryIndexByName(gridName);
    if (index < 0) {
        return false;
    }

    const std::string canonicalName = m_gridDataEntries[index].name;
    const std::string key = toLowerCopy(canonicalName);

    m_magnetizationArrowSelected = false;
    setMagnetizationArrowVisible(false);
    m_selectedGridDataIndex = index;

    // 2. 활성 grid가 아니면 메인 renderer로 로드해 정보/히스토그램 기준도 함께 맞춘다.
    if (!m_fileLoaded || !m_loadedFromGrid || !equalsIgnoreCase(m_loadedFileName, canonicalName)) {
        if (!loadFromGridEntryInternal(index, false, false)) {
            return false;
        }
    }

    m_simpleGridVisibility[key] = true;
    m_showIsosurface = true;
    m_histogramOverlayMode = HistogramOverlayMode::Isosurface;

    // 3. 등가면 visibility map 변경을 renderer 전체에 반영한다.
    updateAllRendererVisibility();
    return true;
}

bool ChargeDensityUI::activateSliceGridByName(const std::string& gridName) {
    if (gridName.empty() || m_gridDataEntries.empty()) {
        return false;
    }

    // 1. slice를 켤 grid를 찾고 자기화 arrow mode를 해제한다.
    const int index = findGridEntryIndexByName(gridName);
    if (index < 0) {
        return false;
    }

    const std::string canonicalName = m_gridDataEntries[index].name;
    const std::string key = toLowerCopy(canonicalName);

    m_magnetizationArrowSelected = false;
    setMagnetizationArrowVisible(false);
    m_selectedGridDataIndex = index;

    // 2. 선택 grid를 메인 또는 보조 renderer에 준비한다.
    if (!m_fileLoaded || !m_loadedFromGrid) {
        if (!loadFromGridEntryInternal(index, false, false)) {
            return false;
        }
    } else if (!equalsIgnoreCase(m_loadedFileName, canonicalName)) {
        if (!ensureAuxRendererForGrid(canonicalName)) {
            return false;
        }
    }

    // 3. slice 표시 대상은 선택 grid 하나로 제한하고 preview를 새로 만든다.
    for (const auto& entry : m_gridDataEntries) {
        m_sliceGridVisibility[toLowerCopy(entry.name)] = false;
    }
    m_sliceGridVisibility[key] = true;
    m_showSlice = true;
    updateSlice();
    markSlicePreviewCachesDirty();
    return true;
}

bool ChargeDensityUI::selectGridDataForInformationByName(const std::string& gridName) {
    if (gridName.empty() || m_gridDataEntries.empty()) {
        return false;
    }

    // 1. 정보 패널이 사용할 grid index를 찾는다.
    const int index = findGridEntryIndexByName(gridName);
    if (index < 0) {
        return false;
    }

    const std::string canonicalName = m_gridDataEntries[index].name;
    m_selectedGridDataIndex = index;

    // 2. 정보 panel 기준 grid가 현재 renderer와 다르면 renderer load 경로를 통해 histogram을 맞춘다.
    if (!m_fileLoaded || !m_loadedFromGrid ||
        !equalsIgnoreCase(m_loadedFileName, canonicalName)) {
        return loadFromGridEntryInternal(index, false, false);
    }

    // 3. 이미 같은 grid가 활성화되어 있으면 필요한 경우 histogram source만 lazy로 재구성한다.
    if (!m_histogramCache.valid) {
        infrastructure::ChgcarParser::ParseResult result;
        if (!buildParseResultFromGridEntry(index, result)) {
            return false;
        }
        m_histogramSourceValues = std::move(result.density);
        m_minValue = result.minValue;
        m_maxValue = result.maxValue;
        invalidateHistogramCache();
        rebuildHistogramCache();
    }

    return true;
}

void ChargeDensityUI::setAllSimpleGridVisible(bool visible) {
    // 파일 직접 로드 또는 grid가 없는 상태에서는 group flag만 조정한다.
    if (m_gridDataEntries.empty()) {
        if (!visible) {
            setIsosurfaceGroupVisible(false);
        }
        return;
    }

    if (visible) {
        m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
    }

    if (visible && !m_showIsosurface && !m_showMultipleIsosurfaces) {
        m_showIsosurface = true;
        m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
    }

    // visible=true이면 모든 grid의 보조 renderer를 준비해 동시 표시할 수 있게 한다.
    for (const auto& entry : m_gridDataEntries) {
        const std::string key = toLowerCopy(entry.name);
        m_simpleGridVisibility[key] = visible;
        if (visible) {
            ensureAuxRendererForGrid(entry.name);
        }
    }

    updateAllRendererVisibility();
}

void ChargeDensityUI::setAllSliceGridVisible(bool visible) {
    // 파일 직접 로드 상태는 grid별 slice visibility map을 쓰지 않는다.
    if (!m_loadedFromGrid || m_gridDataEntries.empty()) {
        setSliceVisible(visible);
        return;
    }

    // visible=true이면 모든 grid renderer를 준비하고 preview target으로 수집될 수 있게 한다.
    for (const auto& entry : m_gridDataEntries) {
        const std::string key = toLowerCopy(entry.name);
        m_sliceGridVisibility[key] = visible;
        if (visible) {
            ensureAuxRendererForGrid(entry.name);
        }
    }

    m_showSlice = visible;
    updateSlice();
    markSlicePreviewCachesDirty();
}

bool ChargeDensityUI::handleGridMeshVisibilityChange(const std::string& gridName, bool visible) {
    if (gridName.empty() || m_gridDataEntries.empty()) {
        return false;
    }

    int index = findGridEntryIndexByName(gridName);
    if (index < 0) {
        return false;
    }

    const std::string canonicalName = m_gridDataEntries[index].name;
    const std::string key = toLowerCopy(canonicalName);
    m_simpleGridVisibility[key] = visible;

    // 외부 mesh tree checkbox와 등가면 UI를 같은 visibility map으로 동기화한다.
    if (visible) {
        m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
        if (!m_showIsosurface && !m_showMultipleIsosurfaces) {
            m_showIsosurface = true;
        }

        if (!m_fileLoaded || !m_loadedFromGrid) {
            m_selectedGridDataIndex = index;
            if (!loadFromGridEntry(index)) {
                return false;
            }
        } else if (!equalsIgnoreCase(m_loadedFileName, canonicalName)) {
            if (!ensureAuxRendererForGrid(canonicalName)) {
                return false;
            }
        }
    }

    updateAllRendererVisibility();
    return true;
}

bool ChargeDensityUI::ensureSliceDataForGrid(const std::string& gridName) {
    // 파일 직접 로드 경로는 이미 메인 renderer가 slice source다.
    if (m_renderer && m_fileLoaded && !m_loadedFromGrid && m_renderer->hasData()) {
        return true;
    }

    if (gridName.empty() || m_gridDataEntries.empty()) {
        return false;
    }

    int index = findGridEntryIndexByName(gridName);
    if (index < 0) {
        return false;
    }

    if (m_loadedFromGrid && equalsIgnoreCase(m_loadedFileName, gridName) && m_fileLoaded) {
        return true;
    }

    // 필요한 grid가 메인 renderer에 없으면 내부 grid load 경로로 준비한다.
    return loadFromGridEntryInternal(index, false, false);
}

bool ChargeDensityUI::loadFromParseResultInternal(
    const infrastructure::ChgcarParser::ParseResult& result,
    const std::string& name,
    bool loadedFromGrid,
    bool resetIsosurface)
{
    // 1. parse 실패 결과는 renderer에 넘기지 않고 즉시 종료한다.
    if (!result.success) {
        SPDLOG_ERROR("Invalid parse result");
        return false;
    }

    // 2. 기존 활성 grid의 slice/iso UI 상태를 저장하고 histogram cache를 새 데이터용으로 비운다.
    storeSliceDisplaySettingsForLoadedGrid();
    m_histogramSourceValues.clear();
    invalidateHistogramCache();
    if (!loadedFromGrid) {
        m_magnetizationArrowVisibilityByAtomId.clear();
    }

    // 3. 메인 renderer를 준비하고 새 parse result를 적재한다.
    if (!m_renderer) {
        m_renderer = std::make_unique<data::infrastructure::ChargeDensityRenderer>(
            m_atomsSceneRuntime->vtkRenderer()
        );
    }

    m_renderer->clear();

    if (!m_renderer->loadFromParseResult(result)) {
        SPDLOG_ERROR("Failed to load charge density from parse result");
        m_fileLoaded = false;
        m_loadedFromGrid = false;
        return false;
    }

    // 4. renderer에서 계산된 grid metadata와 값 범위를 UI 상태와 histogram source에 복사한다.
    m_loadedFileName = name.empty() ? "CHGCAR" : name;

    m_gridShape = m_renderer->getGridShape();
    m_minValue = m_renderer->getMinValue();
    m_maxValue = m_renderer->getMaxValue();
    m_fileLoaded = true;
    m_loadedFromGrid = loadedFromGrid;
    m_histogramSourceValues = result.density;
    rebuildHistogramCache();
    std::string activeKey;

    // 5. 파일 직접 로드는 grid별 보조 renderer와 visibility/settings map을 모두 초기화한다.
    if (!loadedFromGrid) {
        for (auto& [_, renderer] : m_auxRenderers) {
            if (renderer) {
                renderer->clear();
            }
        }
        m_auxRenderers.clear();
        m_simpleGridVisibility.clear();
        m_sliceGridVisibility.clear();
        m_simpleGridIsoValues.clear();
        m_simpleGridIsoColors.clear();
        m_sliceDisplaySettings.clear();
    } else {
        // 6. grid entry 로드는 현재 grid key를 활성화하고 기존 보조 renderer 중 같은 key를 제거한다.
        activeKey = toLowerCopy(m_loadedFileName);
        auto it = m_auxRenderers.find(activeKey);
        if (it != m_auxRenderers.end()) {
            if (it->second) {
                it->second->clear();
            }
            m_auxRenderers.erase(it);
        }
        if (m_simpleGridVisibility.find(activeKey) == m_simpleGridVisibility.end()) {
            m_simpleGridVisibility[activeKey] = true;
        }
        if (m_sliceGridVisibility.empty() && !m_gridDataEntries.empty()) {
            for (const auto& gridEntry : m_gridDataEntries) {
                m_sliceGridVisibility[toLowerCopy(gridEntry.name)] = false;
            }
        }
        if (m_sliceGridVisibility.find(activeKey) == m_sliceGridVisibility.end()) {
            m_sliceGridVisibility[activeKey] = false;
        }
    }

    // 7. 기본 iso 값과 grid별 저장 color/value를 맞춘 뒤 slice 표시 범위를 복원한다.
    calculateDefaultIsoValue();
    if (loadedFromGrid) {
        if (m_simpleGridIsoValues.find(activeKey) == m_simpleGridIsoValues.end()) {
            m_simpleGridIsoValues[activeKey] = m_isoValue;
        }
        if (m_simpleGridIsoColors.find(activeKey) == m_simpleGridIsoColors.end()) {
            m_simpleGridIsoColors[activeKey] = { m_isoColor[0], m_isoColor[1], m_isoColor[2], m_isoColor[3] };
        }
        syncIsoColorFromLoadedGrid();
    }

    m_displayMin = m_minValue;
    m_displayMax = m_maxValue;
    m_sliceColorMidpoint = 0.5f;
    m_sliceColorSharpness = 0.0f;
    m_hasSyncedVolumeDisplaySettings = false;
    restoreSliceDisplaySettingsForLoadedGrid();
    rebuildMultipleIsosurfaces();

    // 8. 호출 옵션에 따라 단일 등가면을 켜고 renderer visibility/cache를 갱신한다.
    if (resetIsosurface) {
        m_showIsosurface = true;
    }
    updateIsosurface();
    if (m_showSlice) {
        updateSlice();
    }
    markSlicePreviewCachesDirty();

    if (m_atomsSceneRuntime) {
        // charge density가 참조하는 구조 id를 AtomsSceneRuntime에 기록해 atom/arrow 샘플링 기준을 고정한다.
        m_atomsSceneRuntime->SetChargeDensityStructureId(m_atomsSceneRuntime->GetCurrentStructureId());
    }

    SPDLOG_INFO("Charge density loaded from result: grid={}x{}x{}, range=[{:.4e}, {:.4e}]",
                m_gridShape[0], m_gridShape[1], m_gridShape[2],
                m_minValue, m_maxValue);

    return true;
}

bool ChargeDensityUI::loadFromGridEntry(int index) {
    return loadFromGridEntryInternal(index, true, true);
}

bool ChargeDensityUI::buildParseResultFromGridEntry(
    int index,
    infrastructure::ChgcarParser::ParseResult& result) const
{
    // 1. grid entry index, dimension, value count를 renderer 적재 전에 검증한다.
    if (index < 0 || index >= static_cast<int>(m_gridDataEntries.size())) {
        return false;
    }

    const GridDataEntry& entry = m_gridDataEntries[index];
    const int nx = entry.dims[0];
    const int ny = entry.dims[1];
    const int nz = entry.dims[2];
    if (nx <= 0 || ny <= 0 || nz <= 0) {
        SPDLOG_ERROR("Invalid grid dimensions");
        return false;
    }

    const size_t total = static_cast<size_t>(nx) * static_cast<size_t>(ny) * static_cast<size_t>(nz);
    if (entry.values.size() < total) {
        SPDLOG_ERROR("Grid values size mismatch");
        return false;
    }

    result = {};
    result.success = true;
    result.gridShape = { nx, ny, nz };

    // 2. grid origin/vector/coordinate convention을 parser result 형식으로 복사한다.
    for (int i = 0; i < 3; ++i) {
        result.gridOrigin[i] = entry.origin[i];
        for (int j = 0; j < 3; ++j) {
            result.lattice[i][j] = entry.vectors[i][j];
        }
    }
    result.coordinateConvention = entry.coordinateConvention;

    result.density.resize(total);
    float minValue = std::numeric_limits<float>::max();
    float maxValue = std::numeric_limits<float>::lowest();

    // 3. XSF 순서의 values를 ChargeDensityRenderer 내부 z-fastest 순서로 재배열하며 min/max를 계산한다.
    for (int ix = 0; ix < nx; ++ix) {
        for (int iy = 0; iy < ny; ++iy) {
            for (int iz = 0; iz < nz; ++iz) {
                const size_t xsfIdx = static_cast<size_t>(ix)
                    + static_cast<size_t>(iy) * static_cast<size_t>(nx)
                    + static_cast<size_t>(iz) * static_cast<size_t>(nx) * static_cast<size_t>(ny);
                const size_t internalIdx = static_cast<size_t>(iz)
                    + static_cast<size_t>(iy) * static_cast<size_t>(nz)
                    + static_cast<size_t>(ix) * static_cast<size_t>(ny) * static_cast<size_t>(nz);

                const float value = entry.values[xsfIdx];
                result.density[internalIdx] = value;
                if (value < minValue) minValue = value;
                if (value > maxValue) maxValue = value;
            }
        }
    }

    result.minValue = minValue;
    result.maxValue = maxValue;
    return true;
}

void ChargeDensityUI::rebuildMagnetizationArrowData() {
    // 1. 기존 vector field cache를 버리고 x/y/z component grid를 이름으로 찾는다.
    m_magnetizationArrowData = MagnetizationArrowData{};

    const GridDataEntry* xEntry = nullptr;
    const GridDataEntry* yEntry = nullptr;
    const GridDataEntry* zEntry = nullptr;
    for (const auto& entry : m_gridDataEntries) {
        if (!xEntry && isMagnetizationComponentName(entry.name, 'x')) {
            xEntry = &entry;
        } else if (!yEntry && isMagnetizationComponentName(entry.name, 'y')) {
            yEntry = &entry;
        } else if (!zEntry && isMagnetizationComponentName(entry.name, 'z')) {
            zEntry = &entry;
        }
    }

    if (!xEntry || !yEntry || !zEntry) {
        return;
    }

    // 2. 세 component의 grid 크기와 값 개수가 모두 일치해야 atom 위치에서 같은 index를 샘플링할 수 있다.
    if (xEntry->dims != yEntry->dims || xEntry->dims != zEntry->dims) {
        SPDLOG_WARN("Magnetization grid dimensions differ; arrow rendering disabled");
        return;
    }

    const int nx = xEntry->dims[0];
    const int ny = xEntry->dims[1];
    const int nz = xEntry->dims[2];
    if (nx <= 0 || ny <= 0 || nz <= 0) {
        return;
    }

    const size_t total = static_cast<size_t>(nx) *
                         static_cast<size_t>(ny) *
                         static_cast<size_t>(nz);
    if (xEntry->values.size() < total ||
        yEntry->values.size() < total ||
        zEntry->values.size() < total) {
        SPDLOG_WARN("Magnetization grid value counts are incomplete; arrow rendering disabled");
        return;
    }

    // 3. component 값과 lattice를 cache에 복사하고 좌표 변환용 inverse lattice를 계산한다.
    m_magnetizationArrowData.available = true;
    m_magnetizationArrowData.dims = xEntry->dims;
    m_magnetizationArrowData.x = xEntry->values;
    m_magnetizationArrowData.y = yEntry->values;
    m_magnetizationArrowData.z = zEntry->values;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            m_magnetizationArrowData.lattice[i][j] = xEntry->vectors[i][j];
        }
    }
    atoms::domain::calculateInverseMatrix(
        m_magnetizationArrowData.lattice,
        m_magnetizationArrowData.inverseLattice);
}

bool ChargeDensityUI::validSaxis() const {
    return m_saxis[0] != 0 || m_saxis[1] != 0 || m_saxis[2] != 0;
}

void ChargeDensityUI::resetMagnetizationArrowControls() {
    m_arrowScaleFactor = kDefaultArrowScaleFactor;
    m_arrowLengthScale = kDefaultArrowLengthScale;
    m_headScaleFactor = kDefaultHeadScaleFactor;
    m_headRadiusFactor = kDefaultHeadRadiusFactor;
    m_headHeightFactor = kDefaultHeadHeightFactor;
    m_arrowDirectInputTarget = 0;
    m_arrowDirectInputFocus = false;
    for (int i = 0; i < 3; ++i) {
        m_saxis[i] = kDefaultSaxis[i];
        m_lastValidSaxis[i] = kDefaultSaxis[i];
        m_arrowColor[i] = kDefaultArrowColor[i];
    }
}

void ChargeDensityUI::restoreLastValidSaxis() {
    m_saxis[0] = m_lastValidSaxis[0];
    m_saxis[1] = m_lastValidSaxis[1];
    m_saxis[2] = m_lastValidSaxis[2];
}

std::string ChargeDensityUI::makeMagnetizationArrowLabel(
    const atoms::domain::AtomInfo& atom,
    const std::unordered_map<uint32_t, size_t>& originalSerialByAtomId) const {
    if (atom.atomType == atoms::domain::AtomType::SURROUNDING) {
        auto originalSerialIt = originalSerialByAtomId.find(atom.originalAtomId);
        if (originalSerialIt != originalSerialByAtomId.end()) {
            return atom.symbol + "(#" + std::to_string(originalSerialIt->second) + ")";
        }
        return atom.symbol + "(#?)";
    }

    auto serialIt = originalSerialByAtomId.find(atom.id);
    if (serialIt != originalSerialByAtomId.end()) {
        return atom.symbol + "#" + std::to_string(serialIt->second);
    }
    return atom.symbol + "#?";
}

bool ChargeDensityUI::buildMagnetizationArrowSamples(
    std::vector<data::infrastructure::MagnetizationArrowSample>& samples) const {
    // 1. source data와 현재 charge density 구조 visibility가 유효한지 확인한다.
    samples.clear();
    if (!m_atomsSceneRuntime || !hasMagnetizationArrowData()) {
        return false;
    }

    int32_t structureId = m_atomsSceneRuntime->GetChargeDensityStructureId();
    if (structureId < 0) {
        structureId = m_atomsSceneRuntime->GetCurrentStructureId();
    }
    if (structureId < 0 || !m_atomsSceneRuntime->IsStructureVisible(structureId)) {
        return false;
    }

    const int nx = m_magnetizationArrowData.dims[0];
    const int ny = m_magnetizationArrowData.dims[1];
    const int nz = m_magnetizationArrowData.dims[2];
    if (nx <= 0 || ny <= 0 || nz <= 0) {
        return false;
    }

    // 2. SAXIS 방향을 기준으로 VASP spin component를 scene 좌표계로 돌릴 회전값을 계산한다.
    const double sx = static_cast<double>(m_saxis[0]);
    const double sy = static_cast<double>(m_saxis[1]);
    const double sz = static_cast<double>(m_saxis[2]);
    if (sx == 0.0 && sy == 0.0 && sz == 0.0) {
        return false;
    }

    const double alpha = std::atan2(sy, sx);
    const double beta = std::atan2(std::sqrt(sx * sx + sy * sy), sz);
    const double ca = std::cos(alpha);
    const double sa = std::sin(alpha);
    const double cb = std::cos(beta);
    const double sb = std::sin(beta);

    // 3. UI label을 위해 현재 구조의 원본 atom serial number를 먼저 만든다.
    std::unordered_map<uint32_t, size_t> originalSerialByAtomId;
    originalSerialByAtomId.reserve(atoms::domain::createdAtoms.size());
    for (size_t atomIndex = 0; atomIndex < atoms::domain::createdAtoms.size(); ++atomIndex) {
        const auto& atom = atoms::domain::createdAtoms[atomIndex];
        if (atom.id != 0 && atom.structureId == structureId) {
            originalSerialByAtomId[atom.id] = atomIndex + 1;
        }
    }

    // 4. atom 하나를 grid fractional 좌표로 변환하고 가장 가까운 vector field sample을 arrow로 만든다.
    auto appendAtomSample = [&](const atoms::domain::AtomInfo& atom) {
        if (atom.id == 0 || atom.structureId != structureId) {
            return;
        }
        if (!m_atomsSceneRuntime->IsAtomVisibleById(atom.id)) {
            return;
        }
        if (!m_atomsSceneRuntime->IsAtomGroupVisible(atom.symbol)) {
            return;
        }

        float fractional[3] = {0.0f, 0.0f, 0.0f};
        atoms::domain::cartesianToFractional(
            atom.position,
            fractional,
            m_magnetizationArrowData.inverseLattice);

        const int ix = nearestPeriodicGridIndex(static_cast<double>(fractional[0]), nx);
        const int iy = nearestPeriodicGridIndex(static_cast<double>(fractional[1]), ny);
        const int iz = nearestPeriodicGridIndex(static_cast<double>(fractional[2]), nz);
        const size_t gridIndex = static_cast<size_t>(ix) +
                                 static_cast<size_t>(iy) * static_cast<size_t>(nx) +
                                 static_cast<size_t>(iz) * static_cast<size_t>(nx) * static_cast<size_t>(ny);
        if (gridIndex >= m_magnetizationArrowData.x.size() ||
            gridIndex >= m_magnetizationArrowData.y.size() ||
            gridIndex >= m_magnetizationArrowData.z.size()) {
            return;
        }

        const double sigmaX = static_cast<double>(m_magnetizationArrowData.x[gridIndex]);
        const double sigmaY = static_cast<double>(m_magnetizationArrowData.y[gridIndex]);
        const double sigmaZ = static_cast<double>(m_magnetizationArrowData.z[gridIndex]);

        // SAXIS가 정의한 local spin frame을 현재 scene frame으로 회전한다.
        const double ryX = cb * sigmaX + sb * sigmaZ;
        const double ryY = sigmaY;
        const double ryZ = -sb * sigmaX + cb * sigmaZ;

        data::infrastructure::MagnetizationArrowSample sample;
        sample.atomId = atom.id;
        sample.element = atom.symbol;
        sample.label = makeMagnetizationArrowLabel(atom, originalSerialByAtomId);
        sample.isSurrounding = atom.atomType == atoms::domain::AtomType::SURROUNDING;
        sample.originalAtomId = sample.isSurrounding ? atom.originalAtomId : atom.id;
        auto visibilityIt = m_magnetizationArrowVisibilityByAtomId.find(atom.id);
        sample.visible = visibilityIt == m_magnetizationArrowVisibilityByAtomId.end() ||
                         visibilityIt->second;
        sample.start = {
            static_cast<double>(atom.position[0]),
            static_cast<double>(atom.position[1]),
            static_cast<double>(atom.position[2])
        };
        sample.vector = {
            ca * ryX - sa * ryY,
            sa * ryX + ca * ryY,
            ryZ
        };
        sample.magnitude = std::sqrt(
            sample.vector[0] * sample.vector[0] +
            sample.vector[1] * sample.vector[1] +
            sample.vector[2] * sample.vector[2]);
        samples.push_back(std::move(sample));
    };

    // 5. 원본 atom과 주변 atom을 같은 샘플링 규칙으로 처리한다.
    samples.reserve(atoms::domain::createdAtoms.size() + atoms::domain::surroundingAtoms.size());
    for (const auto& atom : atoms::domain::createdAtoms) {
        appendAtomSample(atom);
    }
    for (const auto& atom : atoms::domain::surroundingAtoms) {
        appendAtomSample(atom);
    }

    return !samples.empty();
}

void ChargeDensityUI::updateMagnetizationArrowRenderer() {
    // 1. 데이터가 없거나 전체 visibility가 꺼져 있으면 renderer actor만 숨긴다.
    if (!hasMagnetizationArrowData() || !m_magnetizationArrowVisible) {
        if (m_magnetizationArrowRenderer) {
            m_magnetizationArrowRenderer->setVisible(false);
        }
        return;
    }

    if (!m_magnetizationArrowRenderer) {
        m_magnetizationArrowRenderer =
            std::make_unique<data::infrastructure::MagnetizationArrowRenderer>();
    }

    // 2. 현재 atom visibility와 SAXIS 설정으로 sample을 다시 만든 뒤 style 값을 renderer에 전달한다.
    std::vector<data::infrastructure::MagnetizationArrowSample> samples;
    buildMagnetizationArrowSamples(samples);

    m_magnetizationArrowRenderer->setSamples(std::move(samples));
    m_magnetizationArrowRenderer->setArrowScaleFactor(m_arrowScaleFactor);
    m_magnetizationArrowRenderer->setArrowLengthScale(m_arrowLengthScale);
    m_magnetizationArrowRenderer->setHeadScaleFactor(m_headScaleFactor);
    m_magnetizationArrowRenderer->setHeadRadiusFactor(m_headRadiusFactor);
    m_magnetizationArrowRenderer->setHeadHeightFactor(m_headHeightFactor);
    m_magnetizationArrowRenderer->setColor(
        m_arrowColor[0],
        m_arrowColor[1],
        m_arrowColor[2]);
    m_magnetizationArrowRenderer->setVisible(m_structureVisible);

    // 3. sample/style 변경은 geometry rebuild가 필요하다.
    m_magnetizationArrowRenderer->rebuild();
}

void ChargeDensityUI::renderMagnetizationArrowSection() {
    // 1. 자기화 component grid가 없으면 control을 렌더링하지 않는다.
    if (!hasMagnetizationArrowData()) {
        ImGui::TextDisabled("No magnetization arrow data");
        return;
    }

    bool rebuildRequested = false;
    constexpr int kArrowDirectInputNone = 0;
    constexpr int kArrowLengthScaleInput = 1;
    constexpr int kArrowScaleFactorInput = 2;
    constexpr int kHeadScaleFactorInput = 3;
    constexpr int kHeadRadiusFactorInput = 4;
    constexpr int kHeadHeightFactorInput = 5;

    // 2. slider 값을 keyboard 직접 입력으로 전환하기 위한 공통 상태 helper를 정의한다.
    auto clearArrowDirectInput = [&]() {
        m_arrowDirectInputTarget = kArrowDirectInputNone;
        m_arrowDirectInputFocus = false;
    };
    auto isEnterPressed = []() {
        return ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
            ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false);
    };
    auto isEscapePressed = []() {
        return ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    };
    const std::array<const char*, 7> rowLabels = {
        "Arrow Scale",
        "Arrow Length",
        "Head Scale",
        "Head Height",
        "Head Radius",
        "SAXIS",
        "Arrow Color"
    };
    float labelColumnWidth = 0.0f;
    for (const char* label : rowLabels) {
        labelColumnWidth = std::max(labelColumnWidth, ImGui::CalcTextSize(label).x);
    }
    const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
    const float controlWidth = std::max(
        1.0f,
        ImGui::GetContentRegionAvail().x - labelColumnWidth - spacing);

    // 3. label column을 오른쪽 정렬해 compact한 속성 편집 행을 만든다.
    auto renderRightAlignedLabel = [&](const char* label) {
        ImGui::SameLine(0.0f, spacing);
        const float labelStartX = ImGui::GetCursorPosX();
        const float labelWidth = ImGui::CalcTextSize(label).x;
        ImGui::SetCursorPosX(labelStartX + labelColumnWidth - labelWidth);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
    };
    auto roundToTenth = [](float value, float minValue, float maxValue) {
        return std::clamp(std::round(value * 10.0f) / 10.0f, minValue, maxValue);
    };
    auto renderDirectableTenthSlider = [&](const char* id,
                                           const char* label,
                                           float& value,
                                           float minValue,
                                           float maxValue,
                                           int target) {
        // slider와 직접 입력 모두 0.1 단위로 반올림해 renderer rebuild 빈도를 제한한다.
        value = roundToTenth(value, minValue, maxValue);
        ImGui::SetNextItemWidth(controlWidth);
        bool changed = false;

        if (m_arrowDirectInputTarget == target) {
            if (m_arrowDirectInputFocus) {
                ImGui::SetKeyboardFocusHere();
                m_arrowDirectInputFocus = false;
            }

            float inputValue = value;
            const bool inputCommitted = ImGui::InputFloat(
                id,
                &inputValue,
                0.0f,
                0.0f,
                "%.1f",
                ImGuiInputTextFlags_CharsScientific | ImGuiInputTextFlags_EnterReturnsTrue);
            const bool cancelInput = isEscapePressed();
            const bool inputDeactivatedAfterEdit = ImGui::IsItemDeactivatedAfterEdit();
            const bool inputDeactivated = ImGui::IsItemDeactivated();

            if (cancelInput) {
                clearArrowDirectInput();
            } else if (inputCommitted || inputDeactivatedAfterEdit) {
                value = roundToTenth(inputValue, minValue, maxValue);
                clearArrowDirectInput();
                changed = true;
            } else if (inputDeactivated) {
                clearArrowDirectInput();
            }
            renderRightAlignedLabel(label);
            return changed;
        }

        float sliderValue = value;
        changed = ImGui::SliderFloat(id, &sliderValue, minValue, maxValue, "%.1f");
        if (ImGui::IsItemHovered() && isEnterPressed()) {
            m_arrowDirectInputTarget = target;
            m_arrowDirectInputFocus = true;
        }
        if (changed) {
            value = roundToTenth(sliderValue, minValue, maxValue);
        }
        renderRightAlignedLabel(label);
        return changed;
    };

    // 4. arrow shaft/head scale 값이 바뀌면 sample geometry를 다시 만든다.
    ImGui::Text("Magnetization Arrow");
    if (renderDirectableTenthSlider(
            "##ArrowScale",
            "Arrow Scale",
            m_arrowScaleFactor,
            kArrowScaleFactorMin,
            kArrowScaleFactorMax,
            kArrowScaleFactorInput)) {
        rebuildRequested = true;
    }

    if (renderDirectableTenthSlider(
            "##ArrowLength",
            "Arrow Length",
            m_arrowLengthScale,
            0.1f,
            10.0f,
            kArrowLengthScaleInput)) {
        rebuildRequested = true;
    }

    if (renderDirectableTenthSlider(
            "##HeadScale",
            "Head Scale",
            m_headScaleFactor,
            1.0f,
            5.0f,
            kHeadScaleFactorInput)) {
        rebuildRequested = true;
    }

    if (renderDirectableTenthSlider(
            "##HeadHeight",
            "Head Height",
            m_headHeightFactor,
            1.0f,
            5.0f,
            kHeadHeightFactorInput)) {
        rebuildRequested = true;
    }

    if (renderDirectableTenthSlider(
            "##HeadRadius",
            "Head Radius",
            m_headRadiusFactor,
            1.0f,
            5.0f,
            kHeadRadiusFactorInput)) {
        rebuildRequested = true;
    }

    // 5. SAXIS는 0,0,0을 허용하지 않고 마지막 유효 방향으로 되돌린다.
    ImGui::SetNextItemWidth(controlWidth);
    if (ImGui::InputInt3("##SAXIS", m_saxis)) {
        if (validSaxis()) {
            m_lastValidSaxis[0] = m_saxis[0];
            m_lastValidSaxis[1] = m_saxis[1];
            m_lastValidSaxis[2] = m_saxis[2];
            rebuildRequested = true;
        } else {
            restoreLastValidSaxis();
        }
    }
    renderRightAlignedLabel("SAXIS");

    // 6. color만 바뀌는 경우 geometry rebuild 없이 renderer material만 갱신한다.
    ImGui::SetNextItemWidth(controlWidth);
    if (ImGui::ColorEdit3("##ArrowColor", m_arrowColor)) {
        if (m_magnetizationArrowRenderer) {
            m_magnetizationArrowRenderer->setColor(
                m_arrowColor[0],
                m_arrowColor[1],
                m_arrowColor[2]);
        }
    }
    renderRightAlignedLabel("Arrow Color");

    // 7. Reset은 모든 scale/SAXIS/color를 기본값으로 되돌리고 geometry를 재생성한다.
    if (ImGui::Button("Reset", ImVec2(controlWidth, 0.0f))) {
        resetMagnetizationArrowControls();
        rebuildRequested = true;
    }

    // 8. geometry parameter가 바뀐 frame의 마지막에 renderer rebuild를 한 번만 수행한다.
    if (rebuildRequested) {
        updateMagnetizationArrowRenderer();
    }
}

bool ChargeDensityUI::loadFromGridEntryInternal(int index, bool resetIsosurface, bool syncVisibility) {
    // 1. grid index를 검증하고 배타적인 자기화 arrow mode를 해제한다.
    if (index < 0 || index >= static_cast<int>(m_gridDataEntries.size())) {
        return false;
    }
    m_magnetizationArrowSelected = false;
    setMagnetizationArrowVisible(false);
    storeIsoColorForLoadedGrid();
    storeSliceDisplaySettingsForLoadedGrid();
    infrastructure::ChgcarParser::ParseResult result;

    // 2. 외부 grid entry를 renderer가 이해하는 parser result로 변환한다.
    if (!buildParseResultFromGridEntry(index, result)) {
        return false;
    }

    // 3. 필요하면 grid별 등가면/slice visibility map에 기본 항목을 만든다.
    const GridDataEntry& entry = m_gridDataEntries[index];
    std::string gridName = entry.name.empty() ? "Grid" : entry.name;
    if (resetIsosurface || syncVisibility) {
        m_simpleGridVisibility[toLowerCopy(gridName)] = true;
        if (m_sliceGridVisibility.find(toLowerCopy(gridName)) == m_sliceGridVisibility.end()) {
            m_sliceGridVisibility[toLowerCopy(gridName)] = false;
        }
    }

    // 4. 현재 메인 renderer의 grid가 계속 visible이어야 하면 보조 renderer로 보존한다.
    if (m_atomsSceneRuntime && m_loadedFromGrid && m_fileLoaded && !equalsIgnoreCase(m_loadedFileName, gridName)) {
        const std::string previousKey = toLowerCopy(m_loadedFileName);
        if (isSimpleGridVisibleByKey(previousKey) && m_auxRenderers.find(previousKey) == m_auxRenderers.end()) {
            const int previousIndex = findGridEntryIndexByName(m_loadedFileName);
            if (previousIndex >= 0) {
                infrastructure::ChgcarParser::ParseResult previousResult;
                if (buildParseResultFromGridEntry(previousIndex, previousResult)) {
                    auto previousRenderer = std::make_unique<data::infrastructure::ChargeDensityRenderer>(
                        m_atomsSceneRuntime->vtkRenderer());
                    if (previousRenderer->loadFromParseResult(previousResult)) {
                        m_auxRenderers[previousKey] = std::move(previousRenderer);
                    }
                }
            }
        }
    }

    // 5. 선택 grid를 메인 renderer에 적재하고 전체 renderer visibility를 새 상태로 맞춘다.
    const bool loaded = loadFromParseResultInternal(result, gridName, true, resetIsosurface);
    if (loaded) {
        updateAllRendererVisibility();
    }
    return loaded;
}

int ChargeDensityUI::findGridEntryIndexByName(const std::string& name) const {
    if (name.empty()) {
        return -1;
    }
    const std::string target = toLowerCopy(name);
    for (size_t i = 0; i < m_gridDataEntries.size(); ++i) {
        if (toLowerCopy(m_gridDataEntries[i].name) == target) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool ChargeDensityUI::isSimpleGridVisibleByKey(const std::string& key) const {
    if (key.empty()) {
        return false;
    }
    auto it = m_simpleGridVisibility.find(key);
    if (it != m_simpleGridVisibility.end()) {
        return it->second;
    }
    if (m_loadedFromGrid && toLowerCopy(m_loadedFileName) == key) {
        return true;
    }
    return false;
}

bool ChargeDensityUI::isSliceGridVisibleByKey(const std::string& key) const {
    if (key.empty()) {
        return false;
    }
    auto it = m_sliceGridVisibility.find(key);
    if (it != m_sliceGridVisibility.end()) {
        return it->second;
    }
    if (m_loadedFromGrid && toLowerCopy(m_loadedFileName) == key) {
        return true;
    }
    return false;
}

std::array<float, 4> ChargeDensityUI::getIsoColorForGridKey(const std::string& key) const {
    if (!key.empty()) {
        auto it = m_simpleGridIsoColors.find(key);
        if (it != m_simpleGridIsoColors.end()) {
            return it->second;
        }
    }
    return { m_isoColor[0], m_isoColor[1], m_isoColor[2], m_isoColor[3] };
}

float ChargeDensityUI::getIsoValueForGridKey(const std::string& key) const {
    if (!key.empty()) {
        auto it = m_simpleGridIsoValues.find(key);
        if (it != m_simpleGridIsoValues.end()) {
            return it->second;
        }
    }
    return m_isoValue;
}

void ChargeDensityUI::syncIsoColorFromLoadedGrid() {
    if (!m_loadedFromGrid || m_loadedFileName.empty()) {
        return;
    }
    const std::string key = toLowerCopy(m_loadedFileName);
    const std::array<float, 4> color = getIsoColorForGridKey(key);
    m_isoColor[0] = color[0];
    m_isoColor[1] = color[1];
    m_isoColor[2] = color[2];
    m_isoColor[3] = color[3];
    m_isoValue = std::clamp(getIsoValueForGridKey(key), m_minValue, m_maxValue);
}

void ChargeDensityUI::storeIsoColorForLoadedGrid() {
    if (!m_loadedFromGrid || m_loadedFileName.empty()) {
        return;
    }
    const std::string key = toLowerCopy(m_loadedFileName);
    m_simpleGridIsoColors[key] =
        { m_isoColor[0], m_isoColor[1], m_isoColor[2], m_isoColor[3] };
    m_simpleGridIsoValues[key] = m_isoValue;
}

bool ChargeDensityUI::ensureAuxRendererForGrid(const std::string& gridName) {
    // 1. 현재 메인 renderer가 이미 해당 grid를 표시 중이면 보조 renderer가 필요 없다.
    if (!m_atomsSceneRuntime) {
        return false;
    }
    int index = findGridEntryIndexByName(gridName);
    if (index < 0) {
        return false;
    }

    const std::string canonicalName = m_gridDataEntries[index].name;
    const std::string key = toLowerCopy(canonicalName);
    if (m_loadedFromGrid && equalsIgnoreCase(m_loadedFileName, canonicalName)) {
        return true;
    }

    // 2. 기존 보조 renderer가 유효하면 재사용한다.
    auto it = m_auxRenderers.find(key);
    if (it != m_auxRenderers.end() && it->second && it->second->hasData()) {
        return true;
    }

    // 3. 보조 renderer가 없으면 grid entry를 parse result로 바꿔 새 renderer에 적재한다.
    infrastructure::ChgcarParser::ParseResult parseResult;
    if (!buildParseResultFromGridEntry(index, parseResult)) {
        return false;
    }

    auto renderer = std::make_unique<data::infrastructure::ChargeDensityRenderer>(
        m_atomsSceneRuntime->vtkRenderer());
    if (!renderer->loadFromParseResult(parseResult)) {
        return false;
    }
    m_auxRenderers[key] = std::move(renderer);
    return true;
}

void ChargeDensityUI::syncGridMeshVisibility(const std::string& selectedName) {
    // 1. mesh tree에 volume actor가 없으면 동기화할 외부 actor도 없다.
    if (!m_atomsSceneRuntime) {
        return;
    }

    const auto gridMeshes = collectGridMeshes();
    if (gridMeshes.empty()) {
        return;
    }

    MeshManager& meshManager = MeshManager::Instance();

    // 2. visibility map에 명시된 상태가 우선이고, 없으면 선택 grid 이름을 fallback으로 사용한다.
    for (const auto& entry : gridMeshes) {
        bool shouldShow = false;
        auto it = m_simpleGridVisibility.find(toLowerCopy(entry.name));
        if (it != m_simpleGridVisibility.end()) {
            shouldShow = it->second;
        } else if (!selectedName.empty()) {
            shouldShow = equalsIgnoreCase(entry.name, selectedName);
        }
        if (shouldShow && !entry.visible) {
            mesh::infrastructure::LegacyMeshVolumeSettingsGateway volumeGateway;
            mesh::application::VolumeDisplaySettingsService::SetUiVolumeMeshVisibility(
                volumeGateway,
                true);
            meshManager.ShowMesh(entry.id);
        } else if (!shouldShow && entry.visible) {
            meshManager.HideMesh(entry.id);
        }
    }
}

std::vector<ChargeDensityUI::SliceRenderTarget> ChargeDensityUI::collectSliceRenderTargets() {
    // 1. 외부 grid entry 모드에서는 visible slice grid마다 메인 또는 보조 renderer를 target으로 만든다.
    std::vector<SliceRenderTarget> targets;
    if (m_loadedFromGrid && !m_gridDataEntries.empty()) {
        targets.reserve(m_gridDataEntries.size());
        for (size_t i = 0; i < m_gridDataEntries.size(); ++i) {
            const auto& entry = m_gridDataEntries[i];
            std::string label = entry.name.empty()
                ? ("Grid " + std::to_string(i + 1))
                : entry.name;
            std::string key = toLowerCopy(label);
            if (!isSliceGridVisibleByKey(key)) {
                continue;
            }
            data::infrastructure::ChargeDensityRenderer* renderer = nullptr;
            if (m_renderer && m_renderer->hasData() && equalsIgnoreCase(m_loadedFileName, label)) {
                renderer = m_renderer.get();
            } else {
                ensureAuxRendererForGrid(label);
                auto it = m_auxRenderers.find(key);
                if (it != m_auxRenderers.end() && it->second && it->second->hasData()) {
                    renderer = it->second.get();
                }
            }
            targets.push_back({key, label, renderer});
        }
    } else if (m_renderer && m_renderer->hasData()) {
        // 2. 파일 직접 로드는 메인 renderer 하나를 slice target으로 사용한다.
        const std::string label = m_loadedFileName.empty() ? "Charge Density" : m_loadedFileName;
        targets.push_back({"__main__", label, m_renderer.get()});
    }
    return targets;
}

std::string ChargeDensityUI::getActiveSliceSettingsKey() const {
    if (m_loadedFromGrid && !m_loadedFileName.empty()) {
        return toLowerCopy(m_loadedFileName);
    }
    return kMainSliceSettingsKey;
}

common::ColorMapPreset ChargeDensityUI::resolveSliceColorMapPresetForKey(
    const std::string& key) const {
    // 1. grid key를 mesh tree의 volume mesh 이름과 맞춰 colormap preset을 찾아본다.
    const std::string resolvedKey = key.empty() ? getActiveSliceSettingsKey() : toLowerCopy(key);
    if (resolvedKey.empty()) {
        return common::ColorMapPreset::Rainbow;
    }

    const auto gridMeshes = collectGridMeshes();
    auto findPresetForKey = [&](const std::string& meshKey) -> std::optional<common::ColorMapPreset> {
        if (meshKey.empty()) {
            return std::nullopt;
        }
        for (const auto& entry : gridMeshes) {
            if (toLowerCopy(entry.name) != meshKey) {
                continue;
            }
            const Mesh* mesh = MeshManager::Instance().GetMeshById(entry.id);
            if (mesh && mesh->GetVolumeMeshActor()) {
                return mesh->GetVolumeColorPreset();
            }
        }
        return std::nullopt;
    };

    if (auto preset = findPresetForKey(resolvedKey)) {
        return *preset;
    }

    // 2. 파일 직접 로드 key는 loaded file name 또는 단일 grid mesh fallback으로 preset을 해석한다.
    if (resolvedKey == kMainSliceSettingsKey && !m_loadedFileName.empty()) {
        if (auto preset = findPresetForKey(toLowerCopy(m_loadedFileName))) {
            return *preset;
        }
    }

    if (resolvedKey == kMainSliceSettingsKey && gridMeshes.size() == 1) {
        const Mesh* mesh = MeshManager::Instance().GetMeshById(gridMeshes.front().id);
        if (mesh && mesh->GetVolumeMeshActor()) {
            return mesh->GetVolumeColorPreset();
        }
    }

    return common::ColorMapPreset::Rainbow;
}

ChargeDensityUI::SliceDisplaySettings& ChargeDensityUI::ensureSliceDisplaySettingsForKey(
    const std::string& key,
    const data::infrastructure::ChargeDensityRenderer* renderer) {
    // 1. grid별 저장 설정이 이미 있으면 그대로 재사용한다.
    const std::string resolvedKey = key.empty() ? getActiveSliceSettingsKey() : toLowerCopy(key);
    auto it = m_sliceDisplaySettings.find(resolvedKey);
    if (it != m_sliceDisplaySettings.end()) {
        return it->second;
    }

    // 2. 새 설정은 renderer의 data range를 기본 display range로 사용한다.
    SliceDisplaySettings defaults;
    float dataMin = m_minValue;
    float dataMax = m_maxValue;
    if (renderer) {
        dataMin = renderer->getMinValue();
        dataMax = renderer->getMaxValue();
    }
    if (dataMax <= dataMin) {
        dataMax = dataMin + 1.0f;
    }
    defaults.displayMin = dataMin;
    defaults.displayMax = dataMax;
    auto inserted = m_sliceDisplaySettings.emplace(resolvedKey, defaults);
    return inserted.first->second;
}

const ChargeDensityUI::SliceDisplaySettings* ChargeDensityUI::findSliceDisplaySettingsForKey(
    const std::string& key) const {
    const std::string resolvedKey = key.empty() ? getActiveSliceSettingsKey() : toLowerCopy(key);
    auto it = m_sliceDisplaySettings.find(resolvedKey);
    if (it == m_sliceDisplaySettings.end()) {
        return nullptr;
    }
    return &it->second;
}

void ChargeDensityUI::storeSliceDisplaySettingsForLoadedGrid() {
    if (!m_fileLoaded) {
        return;
    }

    // 현재 UI control 값을 활성 grid key의 persistent slice settings에 저장한다.
    SliceDisplaySettings& settings = ensureSliceDisplaySettingsForKey(
        getActiveSliceSettingsKey(),
        m_renderer.get());
    settings.autoRange = m_autoRange;
    settings.displayMin = m_displayMin;
    settings.displayMax = m_displayMax;
    settings.colorMidpoint = m_sliceColorMidpoint;
    settings.colorSharpness = m_sliceColorSharpness;
    settings.hasSyncedVolumeDisplaySettings = m_hasSyncedVolumeDisplaySettings;
    settings.lastSyncedVolumeWindow = m_lastSyncedVolumeWindow;
    settings.lastSyncedVolumeLevel = m_lastSyncedVolumeLevel;
    settings.lastSyncedColorPreset = resolveSliceColorMapPresetForKey(getActiveSliceSettingsKey());
    settings.lastSyncedColorMidpoint = m_lastSyncedColorMidpoint;
    settings.lastSyncedColorSharpness = m_lastSyncedColorSharpness;
    settings.lastSyncedDataMin = m_lastSyncedDataMin;
    settings.lastSyncedDataMax = m_lastSyncedDataMax;
}

void ChargeDensityUI::restoreSliceDisplaySettingsForLoadedGrid() {
    if (!m_fileLoaded) {
        return;
    }

    // 저장된 slice settings를 UI control 값으로 되돌리고 유효하지 않은 범위는 data range로 보정한다.
    const SliceDisplaySettings& settings = ensureSliceDisplaySettingsForKey(
        getActiveSliceSettingsKey(),
        m_renderer.get());
    m_autoRange = settings.autoRange;
    m_displayMin = settings.displayMin;
    m_displayMax = settings.displayMax;
    if (m_displayMax <= m_displayMin) {
        m_displayMin = m_minValue;
        m_displayMax = (m_maxValue > m_minValue) ? m_maxValue : (m_minValue + 1.0f);
    }
    m_sliceColorMidpoint = std::clamp(settings.colorMidpoint, 0.0f, 1.0f);
    m_sliceColorSharpness = std::clamp(settings.colorSharpness, 0.0f, 1.0f);
    m_hasSyncedVolumeDisplaySettings = settings.hasSyncedVolumeDisplaySettings;
    m_lastSyncedVolumeWindow = settings.lastSyncedVolumeWindow;
    m_lastSyncedVolumeLevel = settings.lastSyncedVolumeLevel;
    m_lastSyncedColorMidpoint = settings.lastSyncedColorMidpoint;
    m_lastSyncedColorSharpness = settings.lastSyncedColorSharpness;
    m_lastSyncedDataMin = settings.lastSyncedDataMin;
    m_lastSyncedDataMax = settings.lastSyncedDataMax;
}

void ChargeDensityUI::syncSliceSettingsForRenderer(data::infrastructure::ChargeDensityRenderer* renderer,
                                                   const std::string& key) {
    if (!renderer) {
        return;
    }

    // 1. plane/position/Miller index는 UI 전역 상태를 모든 renderer에 동일하게 적용한다.
    renderer->setSliceMillerIndices(m_sliceMillerH, m_sliceMillerK, m_sliceMillerL);
    renderer->setSlicePlane(
        static_cast<data::infrastructure::ChargeDensityRenderer::SlicePlane>(m_slicePlane)
    );
    renderer->setSlicePosition(m_slicePosition);
    const common::ColorMapPreset colorPreset = resolveSliceColorMapPresetForKey(key);
    renderer->setColorMap(common::ColorMapPresetFromIndex(
        common::ColorMapPresetToIndex(colorPreset),
        common::ColorMapPreset::Viridis));
    const SliceDisplaySettings& settings = ensureSliceDisplaySettingsForKey(key, renderer);

    // 2. display range와 color curve는 grid별 저장 설정을 사용한다.
    renderer->setValueRange(settings.displayMin, settings.displayMax);
    renderer->setColorCurve(settings.colorMidpoint, settings.colorSharpness);
}

void ChargeDensityUI::markSlicePreviewCachesDirty() {
    // source renderer 또는 표시 설정이 바뀌었으므로 inline/popup cache 모두 재생성 대상으로 표시한다.
    m_slicePreviewDirty = true;
    for (auto& [_, cache] : m_slicePreviewCaches) {
        cache.dirty = true;
    }
    for (auto& [_, cache] : m_slicePopupCaches) {
        cache.dirty = true;
    }
}

void ChargeDensityUI::updateSlicePreviewForTarget(const SliceRenderTarget& target) {
    if (!target.renderer) {
        return;
    }

    // 1. renderer slice 설정을 최신 UI 상태로 맞춘 뒤 cache를 재생성 중 상태로 전환한다.
    syncSliceSettingsForRenderer(target.renderer, target.key);
    SlicePreviewCache& cache = m_slicePreviewCaches[target.key];
    cache.dirty = false;
    cache.ready = false;
    cache.requestedWidth = 0;
    cache.requestedHeight = 0;

    if (!buildSliceImageForRenderer(target.renderer,
                                    target.key,
                                    0,
                                    0,
                                    1024,
                                    cache.pixels,
                                    cache.width,
                                    cache.height)) {
        return;
    }

    // 2. CPU RGBA buffer를 OpenGL texture로 업로드해 ImGui::Image에서 사용할 수 있게 한다.
    cache.flipVerticallyWhenRendering = true;
    uploadSlicePreviewTexture(cache);
    cache.ready = (cache.texture != 0);
}

void ChargeDensityUI::updateSlicePreview() {
    // 1. slice가 꺼져 있으면 dirty flag만 해제하고 texture는 다음 clear까지 유지한다.
    if (!m_showSlice) {
        m_slicePreviewDirty = false;
        return;
    }

    const auto targets = collectSliceRenderTargets();
    std::unordered_set<std::string> activeKeys;
    activeKeys.reserve(targets.size());
    for (const auto& target : targets) {
        activeKeys.insert(target.key);
    }

    // 2. 더 이상 active target이 아닌 inline/popup texture는 GL resource를 삭제하고 cache에서 제거한다.
    for (auto it = m_slicePreviewCaches.begin(); it != m_slicePreviewCaches.end();) {
        if (activeKeys.find(it->first) == activeKeys.end()) {
            if (it->second.texture != 0) {
                glDeleteTextures(1, &it->second.texture);
            }
            it = m_slicePreviewCaches.erase(it);
        } else {
            ++it;
        }
    }
    for (auto it = m_slicePopupCaches.begin(); it != m_slicePopupCaches.end();) {
        if (activeKeys.find(it->first) == activeKeys.end()) {
            if (it->second.texture != 0) {
                glDeleteTextures(1, &it->second.texture);
            }
            it = m_slicePopupCaches.erase(it);
        } else {
            ++it;
        }
    }

    // 3. active target은 dirty 또는 미준비 상태일 때만 image와 texture를 갱신한다.
    for (const auto& target : targets) {
        SlicePreviewCache& cache = m_slicePreviewCaches[target.key];
        if (m_slicePreviewDirty) {
            cache.dirty = true;
        }
        if (cache.dirty || !cache.ready || cache.texture == 0) {
            updateSlicePreviewForTarget(target);
        }
    }

    m_slicePreviewDirty = false;
}

bool ChargeDensityUI::buildSliceImage(int targetWidth,
                                      int targetHeight,
                                      int millerMaxResolution,
                                      std::vector<uint8_t>& pixels,
                                      int& width,
                                      int& height) const {
    return buildSliceImageForRenderer(m_renderer.get(),
                                      getActiveSliceSettingsKey(),
                                      targetWidth,
                                      targetHeight,
                                      millerMaxResolution,
                                      pixels,
                                      width,
                                      height);
}

bool ChargeDensityUI::buildSliceImageForRenderer(const data::infrastructure::ChargeDensityRenderer* renderer,
                                                 const std::string& settingsKey,
                                                 int targetWidth,
                                                 int targetHeight,
                                                 int millerMaxResolution,
                                                 std::vector<uint8_t>& pixels,
                                                 int& width,
                                                 int& height) const {
    // 1. 출력 buffer를 초기화하고 slice 표시가 가능한 renderer인지 확인한다.
    pixels.clear();
    width = 0;
    height = 0;

    if (!renderer || !m_showSlice) {
        return false;
    }

    std::vector<float> values;
    int srcWidth = 0;
    int srcHeight = 0;
    if (!renderer->getSliceValues(values, srcWidth, srcHeight, millerMaxResolution)) {
        return false;
    }

    if (values.empty() || srcWidth <= 0 || srcHeight <= 0) {
        return false;
    }

    // 2. 요청 크기가 있으면 원본 aspect ratio를 유지하는 출력 해상도를 계산한다.
    int outWidth = srcWidth;
    int outHeight = srcHeight;
    if (targetWidth > 0 && targetHeight > 0) {
        const double scaleX = static_cast<double>(targetWidth) / static_cast<double>(srcWidth);
        const double scaleY = static_cast<double>(targetHeight) / static_cast<double>(srcHeight);
        const double scale = std::max(1e-6, std::min(scaleX, scaleY));
        outWidth = std::max(1, static_cast<int>(std::round(static_cast<double>(srcWidth) * scale)));
        outHeight = std::max(1, static_cast<int>(std::round(static_cast<double>(srcHeight) * scale)));
    } else if (targetWidth > 0) {
        outWidth = std::max(1, targetWidth);
        outHeight = std::max(1, static_cast<int>(std::round(
            static_cast<double>(outWidth) * static_cast<double>(srcHeight) / static_cast<double>(srcWidth))));
    } else if (targetHeight > 0) {
        outHeight = std::max(1, targetHeight);
        outWidth = std::max(1, static_cast<int>(std::round(
            static_cast<double>(outHeight) * static_cast<double>(srcWidth) / static_cast<double>(srcHeight))));
    }

    width = outWidth;
    height = outHeight;
    pixels.assign(static_cast<size_t>(outWidth) * static_cast<size_t>(outHeight) * 4, 0);

    // 3. grid별 display range와 colormap curve로 VTK color transfer function을 구성한다.
    const SliceDisplaySettings* settings = findSliceDisplaySettingsForKey(settingsKey);
    const double rangeMin = static_cast<double>(settings ? settings->displayMin : renderer->getMinValue());
    double rangeMax = static_cast<double>(settings ? settings->displayMax : renderer->getMaxValue());
    const common::ColorMapPreset colorPreset = resolveSliceColorMapPresetForKey(settingsKey);
    const double colorMidpoint = static_cast<double>(settings ? settings->colorMidpoint : 0.5f);
    const double colorSharpness = static_cast<double>(settings ? settings->colorSharpness : 0.0f);
    if (rangeMax <= rangeMin) {
        rangeMax = rangeMin + 1.0;
    }
    const double midValue = (rangeMin + rangeMax) * 0.5;
    vtkSmartPointer<vtkColorTransferFunction> colorTransfer =
        vtkSmartPointer<vtkColorTransferFunction>::New();
    common::ApplyColorMapToTransferFunction(
        colorTransfer,
        colorPreset,
        rangeMin,
        midValue,
        rangeMax,
        colorMidpoint,
        colorSharpness);

    // 4. 출력 pixel을 원본 slice 좌표로 되돌리는 scale을 준비한다.
    const double scaleX = static_cast<double>(srcWidth) / static_cast<double>(outWidth);
    const double scaleY = static_cast<double>(srcHeight) / static_cast<double>(outHeight);

    auto sampleValueBilinear = [&](double srcX, double srcY) -> float {
        // bilinear sampling은 popup 확대/다운로드용 CPU image의 계단 현상을 줄인다.
        srcX = std::clamp(srcX, 0.0, static_cast<double>(srcWidth - 1));
        srcY = std::clamp(srcY, 0.0, static_cast<double>(srcHeight - 1));

        const int x0 = static_cast<int>(std::floor(srcX));
        const int y0 = static_cast<int>(std::floor(srcY));
        const int x1 = std::min(x0 + 1, srcWidth - 1);
        const int y1 = std::min(y0 + 1, srcHeight - 1);

        const double tx = srcX - static_cast<double>(x0);
        const double ty = srcY - static_cast<double>(y0);

        const float v00 = values[static_cast<size_t>(y0) * static_cast<size_t>(srcWidth) +
                                 static_cast<size_t>(x0)];
        const float v10 = values[static_cast<size_t>(y0) * static_cast<size_t>(srcWidth) +
                                 static_cast<size_t>(x1)];
        const float v01 = values[static_cast<size_t>(y1) * static_cast<size_t>(srcWidth) +
                                 static_cast<size_t>(x0)];
        const float v11 = values[static_cast<size_t>(y1) * static_cast<size_t>(srcWidth) +
                                 static_cast<size_t>(x1)];

        const double top = static_cast<double>(v00) * (1.0 - tx) + static_cast<double>(v10) * tx;
        const double bottom = static_cast<double>(v01) * (1.0 - tx) + static_cast<double>(v11) * tx;
        return static_cast<float>(top * (1.0 - ty) + bottom * ty);
    };

    // 5. top-left origin RGBA buffer로 rasterize한다. ImGui 표시 시 UV flip flag로 방향을 맞춘다.
    for (int y = 0; y < outHeight; ++y) {
        const double srcY = (static_cast<double>(outHeight - 1 - y) + 0.5) * scaleY - 0.5;
        for (int x = 0; x < outWidth; ++x) {
            const double srcX = (static_cast<double>(x) + 0.5) * scaleX - 0.5;
            const float value = sampleValueBilinear(srcX, srcY);
            double rgb[3] = {0.0, 0.0, 0.0};
            colorTransfer->GetColor(static_cast<double>(value), rgb);
            const uint8_t r = static_cast<uint8_t>(std::round(std::clamp(rgb[0], 0.0, 1.0) * 255.0));
            const uint8_t g = static_cast<uint8_t>(std::round(std::clamp(rgb[1], 0.0, 1.0) * 255.0));
            const uint8_t b = static_cast<uint8_t>(std::round(std::clamp(rgb[2], 0.0, 1.0) * 255.0));

            const size_t dstIndex = (static_cast<size_t>(y) * static_cast<size_t>(outWidth) +
                                     static_cast<size_t>(x)) * 4;
            pixels[dstIndex + 0] = r;
            pixels[dstIndex + 1] = g;
            pixels[dstIndex + 2] = b;
            pixels[dstIndex + 3] = 255;
        }
    }

    return true;
}

void ChargeDensityUI::uploadSlicePreviewTexture(SlicePreviewCache& cache) {
    // 1. 비어 있는 buffer는 GL texture를 만들지 않는다.
    if (cache.pixels.empty() || cache.width <= 0 || cache.height <= 0) {
        return;
    }

    // 2. cache별 texture id를 lazy 생성하고 sampling parameter를 고정한다.
    if (cache.texture == 0) {
        glGenTextures(1, &cache.texture);
    }

    glBindTexture(GL_TEXTURE_2D, cache.texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    if (cache.textureWidth != cache.width ||
        cache.textureHeight != cache.height) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, cache.width, cache.height,
                     0, GL_RGBA, GL_UNSIGNED_BYTE, cache.pixels.data());
        cache.textureWidth = cache.width;
        cache.textureHeight = cache.height;
    } else {
        // 3. 해상도가 같으면 texture storage를 재할당하지 않고 pixel data만 갱신한다.
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, cache.width, cache.height,
                        GL_RGBA, GL_UNSIGNED_BYTE, cache.pixels.data());
    }
}

void ChargeDensityUI::clearSlicePreview() {
    // inline preview와 popup preview가 가진 OpenGL texture를 모두 삭제한다.
    for (auto& [_, cache] : m_slicePreviewCaches) {
        if (cache.texture != 0) {
            glDeleteTextures(1, &cache.texture);
            cache.texture = 0;
        }
    }
    for (auto& [_, cache] : m_slicePopupCaches) {
        if (cache.texture != 0) {
            glDeleteTextures(1, &cache.texture);
            cache.texture = 0;
        }
    }
    m_slicePreviewCaches.clear();
    m_slicePopupCaches.clear();
    m_slicePreviewDirty = false;
    m_slicePopupKey.clear();
    m_sliceDownloadPixels.clear();
    m_sliceDownloadWidth = 0;
    m_sliceDownloadHeight = 0;
}

void ChargeDensityUI::setIsosurfaceVisible(bool visible) {
    // 외부 toolbar 호출도 histogram overlay를 등가면 모드로 맞춘 뒤 renderer에 반영한다.
    m_showIsosurface = visible;
    m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
    updateIsosurface();
}

void ChargeDensityUI::setMultipleIsosurfacesVisible(bool visible) {
    // 다중 등가면은 actor list를 다시 만들어야 하므로 rebuild 경로를 호출한다.
    m_showMultipleIsosurfaces = visible;
    m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
    rebuildMultipleIsosurfaces();
}

void ChargeDensityUI::setIsosurfaceGroupVisible(bool visible) {
    // 등가면 group을 켤 때는 배타적인 자기화 arrow 표시를 해제한다.
    if (visible) {
        m_magnetizationArrowSelected = false;
        setMagnetizationArrowVisible(false);
    }
    m_showIsosurface = visible;
    m_showMultipleIsosurfaces = visible;
    m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
    if (!visible) {
        for (auto& [key, _] : m_simpleGridVisibility) {
            m_simpleGridVisibility[key] = false;
        }
    } else if (!m_gridDataEntries.empty() && !isAnySimpleGridVisible()) {
        m_simpleGridVisibility[toLowerCopy(m_gridDataEntries.front().name)] = true;
    }

    // 모든 grid visibility map 변경 후 renderer 계층을 한 번에 동기화한다.
    updateAllRendererVisibility();
}

void ChargeDensityUI::setSliceVisible(bool visible) {
    // slice group을 켤 때는 자기화 arrow mode를 해제한다.
    if (visible) {
        m_magnetizationArrowSelected = false;
        setMagnetizationArrowVisible(false);
    }
    m_showSlice = visible;
    if (visible && m_loadedFromGrid && !m_gridDataEntries.empty() && !isAnySliceGridVisible()) {
        m_sliceGridVisibility[toLowerCopy(m_gridDataEntries.front().name)] = true;
    }

    // slice visibility 변경은 preview target과 texture cache에 영향을 준다.
    updateSlice();
    markSlicePreviewCachesDirty();
}

void ChargeDensityUI::setStructureVisible(bool visible) {
    // 구조 visibility는 등가면, slice, 자기화 화살표 모두의 최종 표시 조건이다.
    m_structureVisible = visible;
    updateAllRendererVisibility();
}

void ChargeDensityUI::syncSliceDisplayFromVolume(const std::string& gridName,
                                                 double window,
                                                 double level,
                                                 double colorMidpoint,
                                                 double colorSharpness,
                                                 double dataMin,
                                                 double dataMax) {
    // 1. target grid key와 실제 slice renderer를 찾는다. 다른 grid이면 보조 renderer를 준비한다.
    if (!m_renderer) {
        return;
    }

    const std::string targetKey = gridName.empty()
        ? getActiveSliceSettingsKey()
        : toLowerCopy(gridName);

    data::infrastructure::ChargeDensityRenderer* targetRenderer = nullptr;
    if (!m_loadedFromGrid || m_gridDataEntries.empty()) {
        targetRenderer = m_renderer.get();
    } else if (!gridName.empty() && equalsIgnoreCase(m_loadedFileName, gridName)) {
        targetRenderer = m_renderer.get();
    } else {
        if (!gridName.empty()) {
            ensureAuxRendererForGrid(gridName);
        }
        auto it = m_auxRenderers.find(targetKey);
        if (it != m_auxRenderers.end() && it->second && it->second->hasData()) {
            targetRenderer = it->second.get();
        }
    }

    if (!targetRenderer) {
        return;
    }

    // 2. 같은 volume display 설정이 이미 반영되어 있으면 preview 재생성을 피한다.
    const common::ColorMapPreset targetColorPreset = resolveSliceColorMapPresetForKey(targetKey);
    SliceDisplaySettings& settings = ensureSliceDisplaySettingsForKey(targetKey, targetRenderer);
    if (targetKey == getActiveSliceSettingsKey()) {
        m_histogramOverlayMode = HistogramOverlayMode::WindowLevel;
    }
    if (settings.hasSyncedVolumeDisplaySettings &&
        nearlyEqual(window, settings.lastSyncedVolumeWindow) &&
        nearlyEqual(level, settings.lastSyncedVolumeLevel) &&
        targetColorPreset == settings.lastSyncedColorPreset &&
        nearlyEqual(colorMidpoint, settings.lastSyncedColorMidpoint) &&
        nearlyEqual(colorSharpness, settings.lastSyncedColorSharpness) &&
        nearlyEqual(dataMin, settings.lastSyncedDataMin) &&
        nearlyEqual(dataMax, settings.lastSyncedDataMax)) {
        return;
    }

    // 3. window/level을 data range 안의 display min/max로 해석해 grid별 slice settings에 저장한다.
    const WindowLevelRange resolved = resolveWindowLevelRange(dataMin, dataMax, window, level);
    settings.displayMin = resolved.minValue;
    settings.displayMax = resolved.maxValue;
    settings.colorMidpoint = std::clamp(static_cast<float>(colorMidpoint), 0.0f, 1.0f);
    settings.colorSharpness = std::clamp(static_cast<float>(colorSharpness), 0.0f, 1.0f);
    settings.autoRange = false;
    settings.hasSyncedVolumeDisplaySettings = true;
    settings.lastSyncedVolumeWindow = window;
    settings.lastSyncedVolumeLevel = level;
    settings.lastSyncedColorPreset = targetColorPreset;
    settings.lastSyncedColorMidpoint = colorMidpoint;
    settings.lastSyncedColorSharpness = colorSharpness;
    settings.lastSyncedDataMin = dataMin;
    settings.lastSyncedDataMax = dataMax;

    // 4. 동기화 대상이 현재 활성 grid이면 UI control 값도 같은 settings로 맞춘다.
    if (targetKey == getActiveSliceSettingsKey()) {
        m_displayMin = settings.displayMin;
        m_displayMax = settings.displayMax;
        m_sliceColorMidpoint = settings.colorMidpoint;
        m_sliceColorSharpness = settings.colorSharpness;
        m_autoRange = settings.autoRange;
        m_hasSyncedVolumeDisplaySettings = settings.hasSyncedVolumeDisplaySettings;
        m_lastSyncedVolumeWindow = settings.lastSyncedVolumeWindow;
        m_lastSyncedVolumeLevel = settings.lastSyncedVolumeLevel;
        // Colormap is dataset-owned by mesh settings and not exposed in Slice Viewer UI.
        m_lastSyncedColorMidpoint = settings.lastSyncedColorMidpoint;
        m_lastSyncedColorSharpness = settings.lastSyncedColorSharpness;
        m_lastSyncedDataMin = settings.lastSyncedDataMin;
        m_lastSyncedDataMax = settings.lastSyncedDataMax;
    }

    // 5. renderer와 preview cache를 갱신해 volume mesh와 slice preview 색상 범위를 맞춘다.
    syncSliceSettingsForRenderer(targetRenderer, targetKey);
    markSlicePreviewCachesDirty();
    if (m_showSlice) {
        updateSlicePreview();
    }
}


// ============================================================================
// Animation control helpers
// ============================================================================

float ChargeDensityUI::getLevelPercent() const {
    // iso value를 현재 data range 기준 비율로 환산한다.
    if (m_maxValue <= m_minValue) return 0.0f;
    return (m_isoValue - m_minValue) / (m_maxValue - m_minValue);
}

void ChargeDensityUI::setLevelPercent(float percent, bool stopAnim) {
    // 수동 level 조작은 진행 중인 animation을 멈춰 UI slider와 animation state 충돌을 막는다.
    if (stopAnim && m_isPlaying) {
        stopAnimation();
    }
    
    percent = std::clamp(percent, 0.0f, 1.0f);
    applyIsoValueFromPercent(percent);
}

void ChargeDensityUI::applyIsoValueFromPercent(float percent) {
    // 1. 0~1 비율을 실제 scalar threshold로 변환한다.
    m_isoValue = m_minValue + (m_maxValue - m_minValue) * percent;
    m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
    
    // 2. 수동/animation control이 값을 정했으므로 자동 기본값 계산은 비활성화한다.
    m_autoIsoValue = false;
    
    // 3. 새 threshold를 renderer에 즉시 반영한다.
    updateIsosurface();
}

void ChargeDensityUI::startAnimation(float durationSeconds) {
    if (!hasData()) return;

    // 1. 현재 level부터 시작하도록 시작 시각과 시작 비율을 저장한다.
    m_isPlaying = true;
    m_animationDuration = durationSeconds;
    m_animationStartTime = std::chrono::steady_clock::now();
    m_animationStartLevel = getLevelPercent();
    m_histogramOverlayMode = HistogramOverlayMode::Isosurface;

    // 2. animation 대상인 단일 등가면이 꺼져 있으면 자동으로 켠다.
    if (!m_showIsosurface) {
        m_showIsosurface = true;
    }

    m_autoIsoValue = false;

    SPDLOG_INFO("Charge density animation started: duration={:.1f}s, startLevel={:.1f}%",
                durationSeconds, m_animationStartLevel * 100.0f);
}

#if 0
// 비활성화된 이전 animation 구현이다. 현재 startAnimation()은 같은 동작을 위의 간결한 경로로 수행한다.
void ChargeDensityUI::startAnimation(float durationSeconds) {
    if (!hasData()) return;
    
    m_isPlaying = true;
    m_animationDuration = durationSeconds;
    m_animationStartTime = std::chrono::steady_clock::now();
    m_animationStartLevel = getLevelPercent();
    m_histogramOverlayMode = HistogramOverlayMode::Isosurface;
    if (!m_showIsosurface) {
    
    // 단일 등가면이 꺼져 있으면 animation 시작 시 표시한다.
    if (!m_showIsosurface) {
        m_showIsosurface = true;
    }
    
    // animation이 level을 직접 제어하므로 Auto Value를 끈다.
    m_autoIsoValue = false;
    
    SPDLOG_INFO("Charge density animation started: duration={:.1f}s, startLevel={:.1f}%", 
                durationSeconds, m_animationStartLevel * 100.0f);
}

#endif

void ChargeDensityUI::stopAnimation() {
    // animation이 실행 중인 경우에만 상태를 바꾸고 현재 level을 log로 남긴다.
    if (m_isPlaying) {
        m_isPlaying = false;
        SPDLOG_INFO("Charge density animation stopped at level={:.1f}%", 
                    getLevelPercent() * 100.0f);
    }
}

void ChargeDensityUI::updateAnimation() {
    if (!m_isPlaying || !hasData()) return;
    
    // 1. 시작 시각 이후 경과 시간을 duration 대비 progress로 환산한다.
    auto now = std::chrono::steady_clock::now();
    float elapsed = std::chrono::duration<float>(now - m_animationStartTime).count();
    
    float progress = elapsed / m_animationDuration;
    
    if (progress >= 1.0f) {
        // 2. duration이 끝나면 마지막 frame을 100%로 고정하고 재생 상태를 종료한다.
        progress = 1.0f;
        m_isPlaying = false;
        SPDLOG_INFO("Charge density animation completed");
    }
    
    // 3. animation은 시작 level에서 100%까지 선형 보간한다.
    float targetLevel = m_animationStartLevel + (1.0f - m_animationStartLevel) * progress;
    
    // 항상 0%부터 100%까지 재생하려면 아래 fallback 계산을 사용할 수 있다.
    // float targetLevel = progress;
    
    // 4. 계산된 level을 실제 iso value로 변환해 renderer를 갱신한다.
    applyIsoValueFromPercent(targetLevel);
}


} // namespace ui
} // namespace atoms
