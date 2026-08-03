/**
 * @file atoms_template.cpp
 * @brief AtomsTemplate singleton의 UI orchestration, domain 적용, renderer 동기화를 구현한다.
 *
 * @details App frame loop와 FileLoader, VtkViewer picking 경로에서 들어온 요청을 받아
 * atoms::domain 전역 atom/bond/cell 상태, VTKRenderer/BondRenderer actor, MeshManager grid Mesh,
 * ChargeDensityUI, measurement overlay actor를 함께 맞춘다. 헤더에는 API 계약을 두고,
 * 이 파일에는 CHGCAR dataset 변환, measurement geometry, structure 삭제/정리처럼 구현 순서가
 * 중요한 흐름을 블록 단위 주석으로 보강한다.
 */
#include "atoms_template.h"
#include "../app.h"
#include "../vtk_viewer.h"
#include "../model_tree.h"
#include "../mesh_detail.h"
#include "../mesh_manager.h"
#include "../config/log_config.h"

#include "infrastructure/bond_renderer.h"
#include "ui/atom_editor_ui.h"
#include "ui/bond_ui.h"
#include "ui/cell_info_ui.h"
#include "ui/bravais_lattice_ui.h"
#include "ui/periodic_table_ui.h"
#include "ui/bz_plot_ui.h"

// Standard library
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <unordered_set>

#include <vtkCoordinate.h>
#include <vtkCellPicker.h>
#include <vtkCellArray.h>
#include <vtkArcSource.h>
#include <vtkLine.h>
#include <vtkPoints.h>
#include <vtkPolyLine.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkSphereSource.h>
#include <vtkTextActor.h>
#include <vtkTextProperty.h>

#include <vtkRegularPolygonSource.h>
#include <vtkPolyDataMapper2D.h>
#include <vtkProperty2D.h>
#include <vtkImageData.h>
#include <vtkStructuredGrid.h>
#include <vtkPoints.h>
#include <vtkFloatArray.h>
#include <vtkPointData.h>
#include <vtkResampleToImage.h>

#include "ui/charge_density_ui.h"
#include "infrastructure/chgcar_parser.h"


// ============================================================================
// File-scope legacy state
// ============================================================================

static int resolution = 20; ///< Legacy sphere resolution setting candidate. Currently kept for compatibility.
static bool surroundingsVisible = false; ///< Boundary/surrounding atom visibility flag shared with legacy UI paths.

// ============================================================================
// Rendering performance statistics
// ============================================================================

/**
 * @brief BatchUpdateSystem이 UI에 전달할 renderer update 성능 통계.
 */
struct RenderingPerformanceStats {
    int totalAtoms = 0;
    int totalGroups = 0;
    int totalBonds = 0;
    float lastUpdateTime = 0.0f;
    float averageUpdateTime = 0.0f;
    int updateCount = 0;
};

static RenderingPerformanceStats g_performanceStats;
static std::chrono::high_resolution_clock::time_point g_lastMeasureTime;


namespace {
/// @name Measurement style bounds
/// @{
constexpr float kMinMeasurementLineWidth = 2.0f;
constexpr float kMaxMeasurementLineWidth = 18.0f;
constexpr float kMinMeasurementLabelScale = 1.0f;
constexpr float kMaxMeasurementLabelScale = 3.0f;
constexpr float kMinAngleArcRadiusScale = 0.6f;
constexpr float kMaxAngleArcRadiusScale = 2.0f;
constexpr float kMinDihedralPlaneOpacity = 0.05f;
constexpr float kMaxDihedralPlaneOpacity = 0.60f;
constexpr int kMeasurementValueBaseFontSize = static_cast<int>(14 * 1.5f);
/// @}

float clampFloatRange(float value, float minValue, float maxValue) {
    return std::clamp(value, minValue, maxValue);
}

float snapToOneDecimal(float value) {
    return std::round(value * 10.0f) / 10.0f;
}

std::array<double, 3> toDoubleColor(const std::array<float, 3>& color) {
    return {
        static_cast<double>(color[0]),
        static_cast<double>(color[1]),
        static_cast<double>(color[2])
    };
}

int scaledFontSize(int baseFontSize, float scale) {
    const int scaled = static_cast<int>(std::lround(static_cast<double>(baseFontSize) * static_cast<double>(scale)));
    return std::clamp(scaled, 8, 144);
}

vtkTextProperty* textPropertyFromActor2D(vtkActor2D* actor) {
    vtkTextActor* textActor = vtkTextActor::SafeDownCast(actor);
    if (!textActor) {
        return nullptr;
    }
    return textActor->GetTextProperty();
}

void applyTextScaleToActor(vtkActor2D* actor, float scale, int baseFontSize) {
    vtkTextProperty* property = textPropertyFromActor2D(actor);
    if (!property) {
        return;
    }
    property->SetFontSize(scaledFontSize(baseFontSize, scale));
}

void applyLineStyleToActor(
    vtkActor* actor,
    const std::array<float, 3>& color,
    float lineWidth) {
    if (!actor) {
        return;
    }
    vtkProperty* property = actor->GetProperty();
    if (!property) {
        return;
    }
    property->SetColor(
        static_cast<double>(color[0]),
        static_cast<double>(color[1]),
        static_cast<double>(color[2]));
    property->SetLineWidth(static_cast<double>(lineWidth));
}

bool isAxisAlignedLattice(const float lattice[3][3]) {
    const float eps = 1e-6f;
    return std::fabs(lattice[0][1]) < eps &&
           std::fabs(lattice[0][2]) < eps &&
           std::fabs(lattice[1][0]) < eps &&
           std::fabs(lattice[1][2]) < eps &&
           std::fabs(lattice[2][0]) < eps &&
           std::fabs(lattice[2][1]) < eps;
}

int calcDownsampleDim(int dim, int factor) {
    if (dim <= 1) {
        return 1;
    }
    return (dim - 1) / factor + 1;
}

bool isSameGridShape(const atoms::infrastructure::ChgcarParser::ParseResult& lhs,
                     const atoms::infrastructure::ChgcarParser::ParseResult& rhs) {
    return lhs.gridShape[0] == rhs.gridShape[0] &&
           lhs.gridShape[1] == rhs.gridShape[1] &&
           lhs.gridShape[2] == rhs.gridShape[2];
}

/**
 * @brief CHGCAR density grid를 일정 stride로 downsample한 ParseResult를 만든다.
 *
 * @details source의 lattice와 atom 정보는 유지하고 density/spinDensity grid만 줄인다.
 * Mesh high/medium/low quality dataset을 같은 parser result 구조로 만들기 위한 helper이다.
 */
atoms::infrastructure::ChgcarParser::ParseResult createDownsampledChgcarResult(
    const atoms::infrastructure::ChgcarParser::ParseResult& source,
    int factor) {
    atoms::infrastructure::ChgcarParser::ParseResult downsampled = source;

    // 1) Downsample이 불필요하거나 grid shape이 유효하지 않으면 원본 result를 그대로 쓴다.
    if (factor <= 1 || source.density.empty()) {
        return downsampled;
    }

    const int srcNx = source.gridShape[0];
    const int srcNy = source.gridShape[1];
    const int srcNz = source.gridShape[2];
    if (srcNx <= 0 || srcNy <= 0 || srcNz <= 0) {
        return downsampled;
    }

    const size_t srcTotal = static_cast<size_t>(srcNx) * static_cast<size_t>(srcNy) * static_cast<size_t>(srcNz);
    if (source.density.size() < srcTotal) {
        return downsampled;
    }

    const int dstNx = calcDownsampleDim(srcNx, factor);
    const int dstNy = calcDownsampleDim(srcNy, factor);
    const int dstNz = calcDownsampleDim(srcNz, factor);
    if (dstNx == srcNx && dstNy == srcNy && dstNz == srcNz) {
        return downsampled;
    }

    // 2) density grid를 VASP/CHGCAR 내부 index 순서에 맞춰 stride sampling한다.
    downsampled.gridShape = { dstNx, dstNy, dstNz };
    downsampled.density.clear();
    downsampled.density.reserve(static_cast<size_t>(dstNx) * static_cast<size_t>(dstNy) * static_cast<size_t>(dstNz));

    bool hasFirstValue = false;
    float minValue = 0.0f;
    float maxValue = 0.0f;

    for (int ix = 0; ix < dstNx; ++ix) {
        const int srcIx = std::min(ix * factor, srcNx - 1);
        for (int iy = 0; iy < dstNy; ++iy) {
            const int srcIy = std::min(iy * factor, srcNy - 1);
            for (int iz = 0; iz < dstNz; ++iz) {
                const int srcIz = std::min(iz * factor, srcNz - 1);
                const int srcIndex = srcIz + srcIy * srcNz + srcIx * srcNy * srcNz;
                const float value = source.density[static_cast<size_t>(srcIndex)];
                downsampled.density.push_back(value);
                if (!hasFirstValue) {
                    minValue = value;
                    maxValue = value;
                    hasFirstValue = true;
                } else {
                    minValue = std::min(minValue, value);
                    maxValue = std::max(maxValue, value);
                }
            }
        }
    }

    downsampled.minValue = minValue;
    downsampled.maxValue = maxValue;

    // 3) spin density도 같은 grid 위치만 선택한다. 불완전한 spin buffer는 버린다.
    downsampled.hasSpinPolarization = false;
    downsampled.spinDensity.clear();
    if (source.hasSpinPolarization && source.spinDensity.size() >= srcTotal) {
        downsampled.spinDensity.reserve(downsampled.density.size());
        for (int ix = 0; ix < dstNx; ++ix) {
            const int srcIx = std::min(ix * factor, srcNx - 1);
            for (int iy = 0; iy < dstNy; ++iy) {
                const int srcIy = std::min(iy * factor, srcNy - 1);
                for (int iz = 0; iz < dstNz; ++iz) {
                    const int srcIz = std::min(iz * factor, srcNz - 1);
                    const int srcIndex = srcIz + srcIy * srcNz + srcIx * srcNy * srcNz;
                    downsampled.spinDensity.push_back(source.spinDensity[static_cast<size_t>(srcIndex)]);
                }
            }
        }
        downsampled.hasSpinPolarization = true;
    }

    return downsampled;
}

/**
 * @brief 축 정렬 lattice CHGCAR density를 vtkImageData로 변환한다.
 *
 * @details 내부 density index는 z-fastest 순서이고 vtkImageData scalar는 x-fastest 순서로
 * 채워야 하므로 index 변환을 명시적으로 수행한다.
 */
vtkSmartPointer<vtkImageData> createChgcarImageData(
    const atoms::infrastructure::ChgcarParser::ParseResult& result) {
    const int nx = result.gridShape[0];
    const int ny = result.gridShape[1];
    const int nz = result.gridShape[2];

    vtkSmartPointer<vtkImageData> image = vtkSmartPointer<vtkImageData>::New();
    image->SetDimensions(nx, ny, nz);
    image->SetOrigin(0.0, 0.0, 0.0);

    double spacing[3] = { 1.0, 1.0, 1.0 };
    if (nx > 0) {
        spacing[0] = std::fabs(result.lattice[0][0]) / static_cast<double>(nx);
    }
    if (ny > 0) {
        spacing[1] = std::fabs(result.lattice[1][1]) / static_cast<double>(ny);
    }
    if (nz > 0) {
        spacing[2] = std::fabs(result.lattice[2][2]) / static_cast<double>(nz);
    }
    image->SetSpacing(spacing);

    image->AllocateScalars(VTK_FLOAT, 1);
    float* ptr = static_cast<float*>(image->GetScalarPointer());

    for (int ix = 0; ix < nx; ++ix) {
        for (int iy = 0; iy < ny; ++iy) {
            for (int iz = 0; iz < nz; ++iz) {
                int internalIdx = iz + iy * nz + ix * ny * nz;
                int vtkIdx = ix + iy * nx + iz * nx * ny;
                ptr[vtkIdx] = result.density[internalIdx];
            }
        }
    }

    image->Modified();
    return image;
}

/**
 * @brief 비직교 lattice CHGCAR density를 실제 lattice 좌표를 가진 vtkStructuredGrid로 변환한다.
 */
vtkSmartPointer<vtkStructuredGrid> createChgcarStructuredGrid(
    const atoms::infrastructure::ChgcarParser::ParseResult& result) {
    const int nx = result.gridShape[0];
    const int ny = result.gridShape[1];
    const int nz = result.gridShape[2];

    vtkSmartPointer<vtkStructuredGrid> grid = vtkSmartPointer<vtkStructuredGrid>::New();
    grid->SetDimensions(nx, ny, nz);

    const size_t total = static_cast<size_t>(nx) * static_cast<size_t>(ny) * static_cast<size_t>(nz);
    vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
    points->SetNumberOfPoints(static_cast<vtkIdType>(total));

    const float denomX = (nx > 0) ? static_cast<float>(nx) : 1.0f;
    const float denomY = (ny > 0) ? static_cast<float>(ny) : 1.0f;
    const float denomZ = (nz > 0) ? static_cast<float>(nz) : 1.0f;

    size_t idx = 0;
    for (int iz = 0; iz < nz; ++iz) {
        const float tz = static_cast<float>(iz) / denomZ;
        for (int iy = 0; iy < ny; ++iy) {
            const float ty = static_cast<float>(iy) / denomY;
            for (int ix = 0; ix < nx; ++ix) {
                const float tx = static_cast<float>(ix) / denomX;
                const float x = tx * result.lattice[0][0] + ty * result.lattice[1][0] + tz * result.lattice[2][0];
                const float y = tx * result.lattice[0][1] + ty * result.lattice[1][1] + tz * result.lattice[2][1];
                const float z = tx * result.lattice[0][2] + ty * result.lattice[1][2] + tz * result.lattice[2][2];
                points->SetPoint(static_cast<vtkIdType>(idx), x, y, z);
                ++idx;
            }
        }
    }

    vtkSmartPointer<vtkFloatArray> scalars = vtkSmartPointer<vtkFloatArray>::New();
    scalars->SetName("Isosurface");
    scalars->SetNumberOfComponents(1);
    scalars->SetNumberOfTuples(static_cast<vtkIdType>(total));

    for (int ix = 0; ix < nx; ++ix) {
        for (int iy = 0; iy < ny; ++iy) {
            for (int iz = 0; iz < nz; ++iz) {
                int internalIdx = iz + iy * nz + ix * ny * nz;
                int vtkIdx = ix + iy * nx + iz * nx * ny;
                scalars->SetValue(static_cast<vtkIdType>(vtkIdx), result.density[internalIdx]);
            }
        }
    }

    grid->SetPoints(points);
    grid->GetPointData()->SetScalars(scalars);
    return grid;
}

/**
 * @brief volume renderer가 사용할 수 있도록 structured grid를 image data로 resampling한다.
 */
vtkSmartPointer<vtkImageData> resampleStructuredGridToImage(
    vtkSmartPointer<vtkStructuredGrid> grid, const int dims[3]) {
    if (!grid) {
        return nullptr;
    }
    vtkNew<vtkResampleToImage> resample;
    resample->SetInputDataObject(grid);
    resample->SetSamplingDimensions(dims[0], dims[1], dims[2]);
    double bounds[6];
    grid->GetBounds(bounds);
    resample->SetSamplingBounds(bounds);
    resample->Update();
    return resample->GetOutput();
}

/**
 * @brief CHGCAR grid에서 surface dataset과 volume dataset을 함께 만든다.
 *
 * @details 축 정렬 lattice는 하나의 vtkImageData를 surface/volume에 같이 쓰고,
 * 비직교 lattice는 surface용 vtkStructuredGrid와 volume용 resampled image를 분리한다.
 */
bool createChgcarDataSets(const atoms::infrastructure::ChgcarParser::ParseResult& result,
                          vtkSmartPointer<vtkDataSet>& surfaceDataSet,
                          vtkSmartPointer<vtkDataSet>& volumeDataSet) {
    surfaceDataSet = nullptr;
    volumeDataSet = nullptr;
    if (result.density.empty()) {
        return false;
    }

    if (isAxisAlignedLattice(result.lattice)) {
        vtkSmartPointer<vtkImageData> image = createChgcarImageData(result);
        surfaceDataSet = image;
        volumeDataSet = image;
    } else {
        vtkSmartPointer<vtkStructuredGrid> structured = createChgcarStructuredGrid(result);
        surfaceDataSet = structured;
        volumeDataSet = resampleStructuredGridToImage(structured, result.gridShape.data());
        if (!volumeDataSet) {
            volumeDataSet = structured;
        }
    }
    return surfaceDataSet != nullptr;
}

/**
 * @brief ChargeDensityUI가 직접 읽는 GridDataEntry로 CHGCAR density를 복사한다.
 */
atoms::ui::ChargeDensityUI::GridDataEntry createChgcarGridDataEntry(
    const atoms::infrastructure::ChgcarParser::ParseResult& result,
    const std::string& name) {
    atoms::ui::ChargeDensityUI::GridDataEntry entry;
    entry.name = name;
    entry.dims = result.gridShape;
    for (int i = 0; i < 3; ++i) {
        entry.origin[i] = 0.0f;
        for (int j = 0; j < 3; ++j) {
            entry.vectors[i][j] = result.lattice[i][j];
        }
    }
    entry.coordinateConvention =
        atoms::infrastructure::GridCoordinateConvention::PeriodicPoint;

    const int nx = result.gridShape[0];
    const int ny = result.gridShape[1];
    const int nz = result.gridShape[2];
    if (nx <= 0 || ny <= 0 || nz <= 0) {
        return entry;
    }

    const size_t total = static_cast<size_t>(nx) * static_cast<size_t>(ny) * static_cast<size_t>(nz);
    if (result.density.size() < total) {
        return entry;
    }

    entry.values.resize(total);
    for (int iz = 0; iz < nz; ++iz) {
        for (int iy = 0; iy < ny; ++iy) {
            for (int ix = 0; ix < nx; ++ix) {
                const size_t internalIndex = static_cast<size_t>(iz)
                    + static_cast<size_t>(iy) * static_cast<size_t>(nz)
                    + static_cast<size_t>(ix) * static_cast<size_t>(ny) * static_cast<size_t>(nz);
                const size_t gridIndex = static_cast<size_t>(ix)
                    + static_cast<size_t>(iy) * static_cast<size_t>(nx)
                    + static_cast<size_t>(iz) * static_cast<size_t>(nx) * static_cast<size_t>(ny);
                entry.values[gridIndex] = result.density[internalIndex];
            }
        }
    }

    return entry;
}

/**
 * @brief 여러 volumetric block 중 하나를 독립 ParseResult처럼 다룰 수 있게 복사한다.
 */
atoms::infrastructure::ChgcarParser::ParseResult createChgcarBlockResult(
    const atoms::infrastructure::ChgcarParser::ParseResult& source,
    const atoms::infrastructure::ChgcarParser::VolumetricBlock& block) {
    atoms::infrastructure::ChgcarParser::ParseResult result = source;
    result.gridShape = block.gridShape;
    result.density = block.density;
    result.minValue = block.minValue;
    result.maxValue = block.maxValue;
    result.hasSpinPolarization = false;
    result.spinDensity.clear();
    return result;
}

/**
 * @brief BondInfo의 endpoint index/id에서 현재 domain AtomInfo pointer를 찾는다.
 *
 * @details 과거 index 기반 bond와 현재 id 기반 bond가 섞일 수 있어 id를 우선하고,
 * 없으면 original/surrounding index 규칙으로 fallback한다.
 */
const atoms::domain::AtomInfo* resolveBondAtom(
    const atoms::domain::BondInfo& bond, bool firstEndpoint) {
    const auto& created = atoms::domain::createdAtoms;
    const auto& surrounding = atoms::domain::surroundingAtoms;
    const int atomIndex = firstEndpoint ? bond.atom1Index : bond.atom2Index;
    const uint32_t atomId = firstEndpoint ? bond.atom1Id : bond.atom2Id;

    if (atomId != 0) {
        for (const auto& atom : created) {
            if (atom.id == atomId) {
                return &atom;
            }
        }
        for (const auto& atom : surrounding) {
            if (atom.id == atomId) {
                return &atom;
            }
        }
    }

    if (atomIndex >= 0) {
        if (bond.bondType == atoms::domain::BondType::SURROUNDING) {
            if (atomIndex < static_cast<int>(surrounding.size())) {
                return &surrounding[atomIndex];
            }
            if (atomIndex < static_cast<int>(created.size())) {
                return &created[atomIndex];
            }
        } else {
            if (atomIndex < static_cast<int>(created.size())) {
                return &created[atomIndex];
            }
            if (atomIndex < static_cast<int>(surrounding.size())) {
                return &surrounding[atomIndex];
            }
        }
    } else {
        const int surroundingIndex = -atomIndex - 1;
        if (surroundingIndex >= 0 && surroundingIndex < static_cast<int>(surrounding.size())) {
            return &surrounding[surroundingIndex];
        }
    }

    return nullptr;
}

/**
 * @brief 두 Cartesian 위치 사이의 Euclidean distance를 계산한다.
 */
double calcDistance(const float lhs[3], const float rhs[3]) {
    const double dx = static_cast<double>(lhs[0]) - static_cast<double>(rhs[0]);
    const double dy = static_cast<double>(lhs[1]) - static_cast<double>(rhs[1]);
    const double dz = static_cast<double>(lhs[2]) - static_cast<double>(rhs[2]);
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

/**
 * @brief measurement overlay에 사용할 pick 불가 VTK line actor를 만든다.
 */
vtkSmartPointer<vtkActor> createMeasurementLineActor(
    const float lhs[3], const float rhs[3]) {
    vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
    const vtkIdType id0 = points->InsertNextPoint(lhs[0], lhs[1], lhs[2]);
    const vtkIdType id1 = points->InsertNextPoint(rhs[0], rhs[1], rhs[2]);

    vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
    line->GetPointIds()->SetId(0, id0);
    line->GetPointIds()->SetId(1, id1);

    vtkSmartPointer<vtkCellArray> lines = vtkSmartPointer<vtkCellArray>::New();
    lines->InsertNextCell(line);

    vtkSmartPointer<vtkPolyData> polyData = vtkSmartPointer<vtkPolyData>::New();
    polyData->SetPoints(points);
    polyData->SetLines(lines);

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputData(polyData);

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    actor->GetProperty()->SetColor(0.1, 0.1, 0.1);
    actor->GetProperty()->SetLineWidth(2.0);
    return actor;
}

double vectorNorm(const std::array<double, 3>& vec) {
    return std::sqrt(vec[0] * vec[0] + vec[1] * vec[1] + vec[2] * vec[2]);
}

std::array<double, 3> normalizeVector(const std::array<double, 3>& vec) {
    const double norm = vectorNorm(vec);
    if (norm <= 1e-12) {
        return { 0.0, 0.0, 0.0 };
    }
    return { vec[0] / norm, vec[1] / norm, vec[2] / norm };
}

std::array<double, 3> crossVector(const std::array<double, 3>& lhs, const std::array<double, 3>& rhs) {
    return {
        lhs[1] * rhs[2] - lhs[2] * rhs[1],
        lhs[2] * rhs[0] - lhs[0] * rhs[2],
        lhs[0] * rhs[1] - lhs[1] * rhs[0]
    };
}

double dotVector(const std::array<double, 3>& lhs, const std::array<double, 3>& rhs) {
    return lhs[0] * rhs[0] + lhs[1] * rhs[1] + lhs[2] * rhs[2];
}

std::array<double, 3> pickPerpendicularAxis(const std::array<double, 3>& vec) {
    if (std::fabs(vec[2]) < 0.8) {
        return { 0.0, 0.0, 1.0 };
    }
    return { 0.0, 1.0, 0.0 };
}

/**
 * @brief 세 atom 위치에서 angle 값, arc geometry, label 위치를 계산한다.
 *
 * @details point2를 꼭짓점으로 하는 두 vector를 정규화하고, 짧은 변 길이를 기준으로
 * arc radius를 잡는다. 두 vector가 반대 방향에 가까워 bisector가 불안정하면 법선과
 * 수직축을 이용해 label 방향을 보정한다.
 */
bool computeAngleMeasurementGeometry(
    const float point1[3],
    const float point2[3],
    const float point3[3],
    double arcRadiusScale,
    double& angleDeg,
    std::array<double, 3>& arcStart,
    std::array<double, 3>& arcEnd,
    std::array<double, 3>& arcCenter,
    std::array<double, 3>& textPos) {
    constexpr double kEps = 1e-8;
    constexpr double kRadToDeg = 180.0 / 3.14159265358979323846;

    const std::array<double, 3> center = {
        static_cast<double>(point2[0]),
        static_cast<double>(point2[1]),
        static_cast<double>(point2[2])
    };

    // 1) 꼭짓점 기준 두 방향 벡터를 만들고 degenerate 입력을 먼저 거른다.
    const std::array<double, 3> vec1 = {
        static_cast<double>(point1[0]) - center[0],
        static_cast<double>(point1[1]) - center[1],
        static_cast<double>(point1[2]) - center[2]
    };
    const std::array<double, 3> vec2 = {
        static_cast<double>(point3[0]) - center[0],
        static_cast<double>(point3[1]) - center[1],
        static_cast<double>(point3[2]) - center[2]
    };

    const double len1 = vectorNorm(vec1);
    const double len2 = vectorNorm(vec2);
    if (len1 <= kEps || len2 <= kEps) {
        return false;
    }

    const std::array<double, 3> dir1 = normalizeVector(vec1);
    const std::array<double, 3> dir2 = normalizeVector(vec2);

    const double cosine = std::clamp(dotVector(dir1, dir2), -1.0, 1.0);
    angleDeg = std::acos(cosine) * kRadToDeg;

    // 2) 짧은 edge 길이에 비례하는 arc와 arc endpoint를 만든다.
    const double radius = std::max(
        0.05,
        std::min(len1, len2) * 0.35 * std::max(0.05, arcRadiusScale));
    arcCenter = center;
    arcStart = {
        center[0] + dir1[0] * radius,
        center[1] + dir1[1] * radius,
        center[2] + dir1[2] * radius
    };
    arcEnd = {
        center[0] + dir2[0] * radius,
        center[1] + dir2[1] * radius,
        center[2] + dir2[2] * radius
    };

    // 3) label은 angle bisector 방향에 둔다. 180도 부근은 수직축 fallback을 사용한다.
    std::array<double, 3> bisector = {
        dir1[0] + dir2[0],
        dir1[1] + dir2[1],
        dir1[2] + dir2[2]
    };
    if (vectorNorm(bisector) <= kEps) {
        std::array<double, 3> normal = crossVector(dir1, dir2);
        if (vectorNorm(normal) <= kEps) {
            normal = crossVector(dir1, pickPerpendicularAxis(dir1));
        }
        normal = normalizeVector(normal);
        bisector = crossVector(normal, dir1);
    }
    bisector = normalizeVector(bisector);
    if (vectorNorm(bisector) <= kEps) {
        return false;
    }

    const double textRadius = radius * 1.18;
    textPos = {
        center[0] + bisector[0] * textRadius,
        center[1] + bisector[1] * textRadius,
        center[2] + bisector[2] * textRadius
    };
    return true;
}

/**
 * @brief distance measurement를 끊어진 선분 스타일의 VTK actor로 만든다.
 */
vtkSmartPointer<vtkActor> createSegmentedDistanceLineActor(
    const float lhs[3], const float rhs[3]) {
    constexpr int kSegmentCount = 20;
    constexpr double kVisibleRatio = 0.55;

    vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
    vtkSmartPointer<vtkCellArray> lines = vtkSmartPointer<vtkCellArray>::New();

    const double vx = static_cast<double>(rhs[0]) - static_cast<double>(lhs[0]);
    const double vy = static_cast<double>(rhs[1]) - static_cast<double>(lhs[1]);
    const double vz = static_cast<double>(rhs[2]) - static_cast<double>(lhs[2]);

    for (int i = 0; i < kSegmentCount; ++i) {
        const double t0 = static_cast<double>(i) / static_cast<double>(kSegmentCount);
        const double t1 = std::min(1.0, (static_cast<double>(i) + kVisibleRatio) /
                                            static_cast<double>(kSegmentCount));
        if (t1 <= t0) {
            continue;
        }

        const double p0[3] = {
            static_cast<double>(lhs[0]) + vx * t0,
            static_cast<double>(lhs[1]) + vy * t0,
            static_cast<double>(lhs[2]) + vz * t0
        };
        const double p1[3] = {
            static_cast<double>(lhs[0]) + vx * t1,
            static_cast<double>(lhs[1]) + vy * t1,
            static_cast<double>(lhs[2]) + vz * t1
        };

        const vtkIdType id0 = points->InsertNextPoint(p0);
        const vtkIdType id1 = points->InsertNextPoint(p1);

        vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
        line->GetPointIds()->SetId(0, id0);
        line->GetPointIds()->SetId(1, id1);
        lines->InsertNextCell(line);
    }

    vtkSmartPointer<vtkPolyData> polyData = vtkSmartPointer<vtkPolyData>::New();
    polyData->SetPoints(points);
    polyData->SetLines(lines);

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputData(polyData);

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    actor->GetProperty()->SetColor(0.1, 0.1, 0.1);
    actor->GetProperty()->SetLineWidth(2.0);

    return actor;
}

/**
 * @brief angle measurement arc actor를 만든다.
 */
vtkSmartPointer<vtkActor> createAngleArcActor(
    const std::array<double, 3>& start,
    const std::array<double, 3>& end,
    const std::array<double, 3>& center) {
    vtkSmartPointer<vtkArcSource> source = vtkSmartPointer<vtkArcSource>::New();
    source->SetPoint1(start[0], start[1], start[2]);
    source->SetPoint2(end[0], end[1], end[2]);
    source->SetCenter(center[0], center[1], center[2]);
    source->SetResolution(64);
    source->Update();

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(source->GetOutputPort());

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    actor->GetProperty()->SetColor(0.1, 0.1, 0.1);
    actor->GetProperty()->SetLineWidth(2.0);
    return actor;
}

/**
 * @brief measurement 값 label을 world 좌표 기준 vtkTextActor로 만든다.
 */
vtkSmartPointer<vtkActor2D> createMeasurementValueTextActor(
    const std::string& text,
    const std::array<double, 3>& worldPosition) {
    vtkSmartPointer<vtkTextActor> actor = vtkSmartPointer<vtkTextActor>::New();
    actor->SetInput(text.c_str());

    vtkTextProperty* property = actor->GetTextProperty();
    if (property) {
        property->SetFontSize(kMeasurementValueBaseFontSize);
        property->SetColor(0.0, 0.0, 0.0);
        property->SetBackgroundColor(1.0, 1.0, 1.0);
        property->SetBackgroundOpacity(0.7);
        property->SetFrame(true);
        property->SetFrameColor(0.0, 0.0, 0.0);
        property->SetJustificationToCentered();
        property->SetVerticalJustificationToCentered();
    }

    vtkCoordinate* coord = actor->GetPositionCoordinate();
    coord->SetCoordinateSystemToWorld();
    coord->SetValue(worldPosition[0], worldPosition[1], worldPosition[2]);
    actor->SetPickable(false);

    return actor;
}

/**
 * @brief distance measurement label을 두 atom의 midpoint에 배치한다.
 */
vtkSmartPointer<vtkActor2D> createDistanceTextActor(const std::string& text, const float lhs[3], const float rhs[3]) {
    const std::array<double, 3> midpoint = {
        (static_cast<double>(lhs[0]) + static_cast<double>(rhs[0])) * 0.5,
        (static_cast<double>(lhs[1]) + static_cast<double>(rhs[1])) * 0.5,
        (static_cast<double>(lhs[2]) + static_cast<double>(rhs[2])) * 0.5
    };
    return createMeasurementValueTextActor(text, midpoint);
}

/**
 * @brief Angstrom 단위 distance 표시 문자열을 만든다.
 */
std::string formatDistanceText(double distance) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(4) << distance;
    return oss.str();
}

/**
 * @brief degree 단위 angle 표시 문자열을 만든다.
 */
std::string formatAngleText(double angleDeg) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(4) << angleDeg << "°";
    return oss.str();
}

/**
 * @brief degree 단위 dihedral angle 표시 문자열을 만든다.
 */
std::string formatDihedralText(double angleDeg) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(4) << angleDeg << "°";
    return oss.str();
}

/**
 * @brief center 계열 measurement의 좌표 표시 문자열을 만든다.
 */
std::string formatCenterCoordinateText(
    AtomsTemplate::MeasurementType type,
    const std::array<double, 3>& centerPos) {
    const char* prefix = "Center(geom.)";
    if (type == AtomsTemplate::MeasurementType::CenterOfMass) {
        prefix = "Center(mass)";
    }

    std::ostringstream oss;
    oss << prefix << " " << std::fixed << std::setprecision(4)
        << "(" << centerPos[0] << ", " << centerPos[1] << ", " << centerPos[2] << ")";
    return oss.str();
}

/**
 * @brief float[3] 위치를 geometry helper용 double vector로 변환한다.
 */
std::array<double, 3> toVec3(const float pos[3]) {
    return {
        static_cast<double>(pos[0]),
        static_cast<double>(pos[1]),
        static_cast<double>(pos[2])
    };
}

/// 3D vector subtraction helper.
std::array<double, 3> subtractVector(
    const std::array<double, 3>& lhs,
    const std::array<double, 3>& rhs) {
    return { lhs[0] - rhs[0], lhs[1] - rhs[1], lhs[2] - rhs[2] };
}

/// 3D vector addition helper.
std::array<double, 3> addVector(
    const std::array<double, 3>& lhs,
    const std::array<double, 3>& rhs) {
    return { lhs[0] + rhs[0], lhs[1] + rhs[1], lhs[2] + rhs[2] };
}

/// 3D vector scalar multiplication helper.
std::array<double, 3> scaleVector(const std::array<double, 3>& vec, double scale) {
    return { vec[0] * scale, vec[1] * scale, vec[2] * scale };
}

/**
 * @brief vector에서 plane normal 방향 성분을 제거한다.
 */
std::array<double, 3> projectVectorToPlane(
    const std::array<double, 3>& vec,
    const std::array<double, 3>& planeNormalUnit) {
    return subtractVector(vec, scaleVector(planeNormalUnit, dotVector(vec, planeNormalUnit)));
}

/**
 * @brief Rodrigues formula로 vector를 axis 기준 회전한다.
 */
std::array<double, 3> rotateVectorAroundAxis(
    const std::array<double, 3>& vec,
    const std::array<double, 3>& axisUnit,
    double angleRad) {
    const double cosTheta = std::cos(angleRad);
    const double sinTheta = std::sin(angleRad);
    const auto term1 = scaleVector(vec, cosTheta);
    const auto term2 = scaleVector(crossVector(axisUnit, vec), sinTheta);
    const auto term3 = scaleVector(axisUnit, dotVector(axisUnit, vec) * (1.0 - cosTheta));
    return addVector(addVector(term1, term2), term3);
}

/**
 * @brief dihedral measurement actor 생성에 필요한 계산 결과 묶음.
 */
struct DihedralGeometry {
    double dihedralDeg = 0.0; ///< Oriented dihedral angle in degrees.
    std::array<double, 3> textPos {}; ///< Value label world position.
    std::array<std::array<double, 3>, 4> helperPlaneQuadA {}; ///< First helper plane quad.
    std::array<std::array<double, 3>, 4> helperPlaneQuadB {}; ///< Second helper plane quad.
    std::vector<std::array<double, 3>> helperArcPoints; ///< Polyline points for the helper arc.
};

/**
 * @brief 네 atom 위치에서 oriented dihedral angle과 보조 plane/arc geometry를 계산한다.
 *
 * @details p2-p3 bond를 회전축으로 사용한다. bond vector나 plane normal이 degenerate이면
 * actor를 만들 수 없으므로 false를 반환한다.
 */
bool computeDihedralMeasurementGeometry(
    const float point1[3],
    const float point2[3],
    const float point3[3],
    const float point4[3],
    DihedralGeometry& geometry) {
    constexpr double kEps = 1e-8;
    constexpr double kPi = 3.14159265358979323846;
    constexpr double kRadToDeg = 180.0 / kPi;

    // 1) 입력 point를 vector helper 형식으로 변환하고 세 bond vector를 만든다.
    const auto p1 = toVec3(point1);
    const auto p2 = toVec3(point2);
    const auto p3 = toVec3(point3);
    const auto p4 = toVec3(point4);

    const auto b1 = subtractVector(p2, p1);
    const auto b2 = subtractVector(p3, p2);
    const auto b3 = subtractVector(p4, p3);

    // 2) 중앙 bond와 양쪽 plane normal이 유효한지 먼저 검증한다.
    const double b2Len = vectorNorm(b2);
    if (b2Len <= kEps) {
        return false;
    }

    const auto n12 = crossVector(b1, b2);
    const auto n23 = crossVector(b2, b3);
    const double n12Len = vectorNorm(n12);
    const double n23Len = vectorNorm(n23);
    if (n12Len <= kEps || n23Len <= kEps) {
        return false;
    }

    // 3) oriented dihedral angle을 계산한다. 부호는 p2-p3 축 회전 방향을 따른다.
    const auto axis23 = normalizeVector(b2);
    // Wikipedia (polymer physics) oriented dihedral definition:
    // phi = atan2(|b2| * dot(b1, cross(b2,b3)), dot(cross(b1,b2), cross(b2,b3)))
    const double x = dotVector(n12, n23);
    const double y = b2Len * dotVector(b1, crossVector(b2, b3));
    const double angleRad = std::atan2(y, x);
    geometry.dihedralDeg = angleRad * kRadToDeg;

    // 4) p2-p3 축에 수직인 투영 vector로 arc 시작/끝 방향을 만든다.
    const auto proj1 = projectVectorToPlane(b1, axis23);
    const auto proj3 = projectVectorToPlane(b3, axis23);
    const double proj1Len = vectorNorm(proj1);
    const double proj3Len = vectorNorm(proj3);
    if (proj1Len <= kEps || proj3Len <= kEps) {
        return false;
    }

    const auto startDir = normalizeVector(proj1);
    const auto endDir = normalizeVector(proj3);
    const auto orthoDir = normalizeVector(crossVector(axis23, startDir));
    if (vectorNorm(orthoDir) <= kEps) {
        return false;
    }
    const auto mid23 = scaleVector(addVector(p2, p3), 0.5);

    // 5) 두 helper plane은 중앙 bond 주변의 얇은 quad로 표시한다.
    const double arcRadius = std::max(0.05, std::min(proj1Len, proj3Len) * 0.6);
    const double planeRadius = std::max(0.05, arcRadius * 1.0);
    const double halfLen = std::max(0.08, b2Len * 0.55);

    const auto axisOffset = scaleVector(axis23, halfLen);
    const auto planeOffset1 = scaleVector(startDir, planeRadius);
    const auto planeOffset3 = scaleVector(endDir, planeRadius);

    geometry.helperPlaneQuadA = {
        addVector(subtractVector(mid23, axisOffset), planeOffset1),
        addVector(addVector(mid23, axisOffset), planeOffset1),
        subtractVector(addVector(mid23, axisOffset), planeOffset1),
        subtractVector(subtractVector(mid23, axisOffset), planeOffset1)
    };
    geometry.helperPlaneQuadB = {
        addVector(subtractVector(mid23, axisOffset), planeOffset3),
        addVector(addVector(mid23, axisOffset), planeOffset3),
        subtractVector(addVector(mid23, axisOffset), planeOffset3),
        subtractVector(subtractVector(mid23, axisOffset), planeOffset3)
    };

    // 6) angle 크기에 맞춰 helper arc polyline을 sampling한다.
    int arcResolution = 48;
    if (std::fabs(angleRad) < (kPi / 12.0)) {
        arcResolution = 24;
    }
    geometry.helperArcPoints.clear();
    geometry.helperArcPoints.reserve(static_cast<size_t>(arcResolution) + 1);
    for (int i = 0; i <= arcResolution; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(arcResolution);
        const double theta = angleRad * t;
        const auto dir = addVector(
            scaleVector(startDir, std::cos(theta)),
            scaleVector(orthoDir, std::sin(theta)));
        geometry.helperArcPoints.push_back(addVector(mid23, scaleVector(dir, arcRadius)));
    }

    // 7) label은 arc 중간 방향에서 중앙 bond 축으로 조금 띄워 배치한다.
    const auto textDir = normalizeVector(rotateVectorAroundAxis(startDir, axis23, angleRad * 0.5));
    const double textRadius = arcRadius * 1.18;
    const double textAxisOffset = std::max(0.02, arcRadius * 0.12);
    geometry.textPos = addVector(
        addVector(mid23, scaleVector(textDir, textRadius)),
        scaleVector(axis23, textAxisOffset));

    return true;
}

/**
 * @brief dihedral helper plane quad를 반투명 surface actor로 만든다.
 */
vtkSmartPointer<vtkActor> createDihedralHelperPlaneActor(
    const std::array<std::array<double, 3>, 4>& quad) {
    vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
    points->SetNumberOfPoints(4);
    for (vtkIdType i = 0; i < 4; ++i) {
        points->SetPoint(i, quad[static_cast<size_t>(i)].data());
    }

    vtkSmartPointer<vtkCellArray> polys = vtkSmartPointer<vtkCellArray>::New();
    vtkIdType quadCell[4] = { 0, 1, 2, 3 };
    polys->InsertNextCell(4, quadCell);

    vtkSmartPointer<vtkPolyData> polyData = vtkSmartPointer<vtkPolyData>::New();
    polyData->SetPoints(points);
    polyData->SetPolys(polys);

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputData(polyData);

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    vtkProperty* property = actor->GetProperty();
    if (property) {
        property->SetColor(0.2, 0.2, 0.2);
        property->SetOpacity(0.2);
        property->SetRepresentationToSurface();
        property->SetEdgeVisibility(false);
    }
    return actor;
}

/**
 * @brief dihedral helper arc polyline actor를 만든다.
 */
vtkSmartPointer<vtkActor> createDihedralHelperArcActor(
    const std::vector<std::array<double, 3>>& arcPoints) {
    if (arcPoints.size() < 2) {
        return nullptr;
    }

    vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
    points->SetNumberOfPoints(static_cast<vtkIdType>(arcPoints.size()));
    for (vtkIdType i = 0; i < static_cast<vtkIdType>(arcPoints.size()); ++i) {
        points->SetPoint(i, arcPoints[static_cast<size_t>(i)].data());
    }

    vtkSmartPointer<vtkPolyLine> polyLine = vtkSmartPointer<vtkPolyLine>::New();
    polyLine->GetPointIds()->SetNumberOfIds(static_cast<vtkIdType>(arcPoints.size()));
    for (vtkIdType i = 0; i < static_cast<vtkIdType>(arcPoints.size()); ++i) {
        polyLine->GetPointIds()->SetId(i, i);
    }

    vtkSmartPointer<vtkCellArray> lines = vtkSmartPointer<vtkCellArray>::New();
    lines->InsertNextCell(polyLine);

    vtkSmartPointer<vtkPolyData> polyData = vtkSmartPointer<vtkPolyData>::New();
    polyData->SetPoints(points);
    polyData->SetLines(lines);

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputData(polyData);

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    vtkProperty* property = actor->GetProperty();
    if (property) {
        property->SetColor(0.1, 0.1, 0.1);
        property->SetLineWidth(2.0);
    }
    return actor;
}

/**
 * @brief measurement pick 순서에 사용할 overlay 색상을 반환한다.
 */
std::array<double, 3> measurementOrderColor(size_t order) {
    switch (order) {
    case 1:
        return { 1.0, 0.92, 0.16 }; // yellow
    case 2:
        return { 0.2, 0.95, 1.0 }; // cyan
    case 3:
        return { 1.0, 0.35, 0.85 }; // magenta
    default:
        return { 0.65, 1.0, 0.4 }; // lime
    }
}

/**
 * @brief style index를 반복 palette 색상으로 변환한다.
 */
std::array<double, 3> measurementStyleColor(size_t styleIndex) {
    constexpr size_t kPaletteSize = 4;
    return measurementOrderColor((styleIndex % kPaletteSize) + 1);
}

/**
 * @brief 화면 selection shell이 atom sphere보다 살짝 크게 보이도록 radius를 계산한다.
 */
double renderedSelectionSphereRadius(const atoms::domain::AtomInfo& atom) {
    return std::max(0.01, static_cast<double>(atom.radius) * 0.5 + 0.01);
}

/**
 * @brief world radius를 selection marker text size 범위로 변환한다.
 */
int plusTextFontSizeFromRadius(double radiusWorld) {
    const int raw = static_cast<int>(std::lround(radiusWorld * 36.0));
    return std::clamp(raw, 18, 72);
}

/**
 * @brief center measurement 위치에 표시할 '+' text actor를 만든다.
 */
vtkSmartPointer<vtkActor2D> createPlusTextActor(
    const std::array<double, 3>& worldPosition,
    double radiusWorld,
    const std::array<double, 3>& color) {
    vtkSmartPointer<vtkTextActor> actor = vtkSmartPointer<vtkTextActor>::New();
    actor->SetInput("+");

    vtkTextProperty* property = actor->GetTextProperty();
    if (property) {
        property->SetFontSize(plusTextFontSizeFromRadius(std::max(0.01, radiusWorld)));
        property->SetBold(true);
        property->SetColor(color[0], color[1], color[2]);
        property->SetJustificationToCentered();
        property->SetVerticalJustificationToCentered();
        property->SetBackgroundOpacity(0.0);
        property->SetFrame(false);
        property->SetShadow(false);
    }

    vtkCoordinate* coord = actor->GetPositionCoordinate();
    coord->SetCoordinateSystemToWorld();
    coord->SetValue(worldPosition[0], worldPosition[1], worldPosition[2]);
    actor->SetPickable(false);
    return actor;
}

/**
 * @brief center measurement 위치에 표시할 원형 text actor를 만든다.
 */
vtkSmartPointer<vtkActor2D> createCircleTextActor(
    const std::array<double, 3>& worldPosition,
    double radiusWorld,
    const std::array<double, 3>& color,
    double opacity) {
    vtkSmartPointer<vtkTextActor> actor = vtkSmartPointer<vtkTextActor>::New();
    actor->SetInput("●");

    vtkTextProperty* property = actor->GetTextProperty();
    if (property) {
        const int plusFontSize = plusTextFontSizeFromRadius(std::max(0.01, radiusWorld));
        property->SetFontSize(static_cast<int>(std::lround(static_cast<double>(plusFontSize) * 1.45)));
        property->SetBold(true);
        property->SetColor(color[0], color[1], color[2]);
        property->SetOpacity(opacity);
        property->SetJustificationToCentered();
        property->SetVerticalJustificationToCentered();
        property->SetBackgroundOpacity(0.0);
        property->SetFrame(false);
        property->SetShadow(false);
    }

    vtkCoordinate* coord = actor->GetPositionCoordinate();
    coord->SetCoordinateSystemToWorld();
    coord->SetValue(worldPosition[0], worldPosition[1], worldPosition[2]);
    actor->SetPickable(false);
    return actor;
}

/**
 * @brief measurement pick 후보 atom을 감싸는 wireframe shell actor를 만든다.
 */
vtkSmartPointer<vtkActor> createMeasurementPickShellActor(
    const atoms::domain::AtomInfo& atom,
    size_t order) {
    vtkSmartPointer<vtkSphereSource> source = vtkSmartPointer<vtkSphereSource>::New();
    const double renderedRadius = renderedSelectionSphereRadius(atom);
    const double radius = renderedRadius;
    source->SetRadius(radius);
    source->SetThetaResolution(24);
    source->SetPhiResolution(24);
    source->SetCenter(atom.position[0], atom.position[1], atom.position[2]);
    source->Update();

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(source->GetOutputPort());

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    vtkProperty* property = actor->GetProperty();
    if (property) {
        const auto color = measurementStyleColor(order > 0 ? (order - 1) : 0);
        property->SetColor(color[0], color[1], color[2]);
        property->SetRepresentationToWireframe();
        property->SetLineWidth(2.0);
        property->SetAmbient(1.0);
        property->SetDiffuse(0.0);
        property->SetSpecular(0.0);
    }
    return actor;
}

/**
 * @brief 일반 created atom selection 표시용 wireframe shell actor를 만든다.
 */
vtkSmartPointer<vtkActor> createCreatedAtomSelectionShellActor(const atoms::domain::AtomInfo& atom) {
    vtkSmartPointer<vtkSphereSource> source = vtkSmartPointer<vtkSphereSource>::New();
    const double renderedRadius = renderedSelectionSphereRadius(atom);
    source->SetRadius(renderedRadius);
    source->SetThetaResolution(24);
    source->SetPhiResolution(24);
    source->SetCenter(atom.position[0], atom.position[1], atom.position[2]);
    source->Update();

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(source->GetOutputPort());

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    vtkProperty* property = actor->GetProperty();
    if (property) {
        property->SetColor(1.0, 1.0, 0.0);
        property->SetRepresentationToWireframe();
        property->SetLineWidth(2.0);
        property->SetAmbient(1.0);
        property->SetDiffuse(0.0);
        property->SetSpecular(0.0);
    }
    return actor;
}

/**
 * @brief measurement pick 순서를 표시하는 world-anchored text actor를 만든다.
 */
vtkSmartPointer<vtkActor2D> createMeasurementOrderTextActor(
    const atoms::domain::AtomInfo& atom,
    size_t order) {
    vtkSmartPointer<vtkTextActor> actor = vtkSmartPointer<vtkTextActor>::New();
    std::string text = "#" + std::to_string(order);
    actor->SetInput(text.c_str());

    vtkTextProperty* property = actor->GetTextProperty();
    if (property) {
        const auto color = measurementStyleColor(order > 0 ? (order - 1) : 0);
        property->SetFontSize(32);
        property->SetColor(color[0], color[1], color[2]);
        property->SetBackgroundColor(0.0, 0.0, 0.0);
        property->SetBackgroundOpacity(0.45);
        property->SetFrame(true);
        property->SetFrameColor(color[0], color[1], color[2]);
        property->SetJustificationToCentered();
        property->SetVerticalJustificationToCentered();
    }

    vtkCoordinate* coord = actor->GetPositionCoordinate();
    coord->SetCoordinateSystemToWorld();
    const double renderedRadius = renderedSelectionSphereRadius(atom);
    coord->SetValue(
        atom.position[0],
        atom.position[1],
        atom.position[2] + std::max(0.02, renderedRadius * 1.25));
    actor->SetPickable(false);
    return actor;
}
} // namespace

// ============================================================================
// Atom rendering bridge
// ============================================================================

// AtomInfo storage is owned by atoms::domain::atom_manager.
using atoms::domain::createdAtoms;
using atoms::domain::surroundingAtoms;

// AtomGroupInfo storage is owned by atoms::domain::atom_manager.
using atoms::domain::atomGroups;

/**
 * @brief domain atom group을 보장하고 AtomsTemplate renderer pipeline을 초기화한다.
 *
 * @details domain 생성 로직은 atom_manager에 두고, singleton facade가 보유한
 * VTKRenderer 접근만 이 wrapper에서 연결한다.
 */
void initializeAtomGroup(const std::string& symbol, float radius) {
    // 1) CPU/domain group 데이터를 생성하거나 갱신한다.
    atoms::domain::initializeAtomGroup(symbol, radius);

    // 2) renderer pipeline 초기화는 facade가 소유한 VTKRenderer로 위임한다.
    AtomsTemplate::Instance().initializeUnifiedAtomGroupVTK(symbol, radius);
}

/**
 * @brief BatchUpdateSystem이 symbol별 atom group renderer 갱신을 요청하는 wrapper.
 */
void updateUnifiedAtomGroupVTK(const std::string& symbol) {
    AtomsTemplate::Instance().updateUnifiedAtomGroupVTK(symbol);
}

/**
 * @brief domain atom group에서 atom을 제거하고 필요한 renderer update를 batch queue에 등록한다.
 */
void removeAtomFromGroup(const std::string& symbol, uint32_t atomId) {
    // 1) 실제 제거는 domain layer에서 처리한다.
    bool removed = atoms::domain::removeAtomFromGroup(symbol, atomId);

    // 2) 제거가 발생한 group만 renderer 갱신 대상으로 예약한다.
    if (removed) {
        if (auto* batch = AtomsTemplate::Instance().batchSystem()) {
            batch->scheduleAtomGroupUpdate(symbol);
        }
    }
}

// ============================================================================
// Bonds
// ============================================================================

// BondInfo storage is owned by atoms::domain::bond_manager.
using atoms::domain::createdBonds;
using atoms::domain::surroundingBonds;

static float bondScalingFactor = 1.0f; ///< Bond length/radius scaling factor used by domain bond creation.
static float bondToleranceFactor = 0.10f; ///< Bond detection tolerance factor.
static float bondThickness = 1.0f; ///< Default bond line/cylinder thickness.
static float bondOpacity = 1.0f; ///< Default bond actor opacity.

static uint32_t nextBondId = 1; ///< Monotonic id source for created bonds.

// BondGroupInfo storage is owned by atoms::domain::bond_manager.
using atoms::domain::bondGroups;

// ============================================================================
// Bond rendering bridge
// ============================================================================

/**
 * @brief domain bond group과 renderer pipeline을 함께 초기화한다.
 */
void initializeBondGroup(const std::string& key, float radius) {
    // 1) CPU/domain bond group 데이터를 생성하거나 갱신한다.
    atoms::domain::initializeBondGroup(key, radius);

    // 2) renderer pipeline 초기화는 facade가 소유한 renderer로 위임한다.
    AtomsTemplate::Instance().initializeBondGroupVTK(key, radius);
}

/**
 * @brief 모든 bond group의 renderer actor와 domain group 데이터를 정리한다.
 */
void clearAllBondGroups() {
    SPDLOG_INFO("Clearing all 2-color bond groups...");
    
    try {
        // 1) renderer pipeline을 먼저 비워 화면 actor 참조를 제거한다.
        AtomsTemplate::Instance().clearAllBondGroupsVTK();
        
        // 2) CPU/domain group container를 비운다.
        atoms::domain::clearAllBondGroups();
        
        SPDLOG_INFO("All 2-color bond groups cleared successfully");
        
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Critical error clearing 2-color bond groups: {}", e.what());
    }
}

// ============================================================================
// Construction and teardown
// ============================================================================

AtomsTemplate::AtomsTemplate() {
    surroundingsVisible = false;

    // 1) Domain singleton/cache와 기본 cell matrix를 초기화한다.
    m_elementDB = &atoms::domain::ElementDatabase::getInstance();
    
    float identity[3][3] = {
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f}
    };
    atoms::domain::setCellMatrix(identity);
    atoms::domain::setCellModified(false);
    
    // 2) Rendering infrastructure는 AtomsTemplate이 소유하고 하위 UI/도메인에 전달한다.
    m_batchSystem = std::make_unique<atoms::infrastructure::BatchUpdateSystem>(this);
    m_vtkRenderer = std::make_unique<atoms::infrastructure::VTKRenderer>();
    m_bondRenderer = std::make_unique<atoms::infrastructure::BondRenderer>(m_vtkRenderer.get());
    m_fileIOManager = std::make_unique<atoms::infrastructure::FileIOManager>(this);

    // 3) ImGui window/controller objects를 생성한다.
    m_atomEditorUI = std::make_unique<atoms::ui::AtomEditorUI>(this);
    m_bondUI = std::make_unique<atoms::ui::BondUI>(this);
    m_cellInfoUI = std::make_unique<atoms::ui::CellInfoUI>(this);
    m_bzPlotUI = std::make_unique<atoms::ui::BZPlotUI>(this);
    m_bzPlotController = std::make_unique<atoms::domain::BZPlotController>();
    m_surroundingAtomManager = std::make_unique<atoms::domain::SurroundingAtomManager>(this);
    m_periodicTableUI = std::make_unique<atoms::ui::PeriodicTableUI>(this);
    m_bravaisLatticeUI = std::make_unique<atoms::ui::BravaisLatticeUI>(this);

    SPDLOG_DEBUG("AtomsTemplate initialized with clean state");

    // 4) Charge density UI는 structure/grid state를 참조하므로 마지막에 준비한다.
    m_chargeDensityUI = std::make_unique<atoms::ui::ChargeDensityUI>(this);
    SPDLOG_DEBUG("AtomsTemplate initialized with ChargeDensityUI");    
}

AtomsTemplate::~AtomsTemplate() {
    SPDLOG_INFO("AtomsTemplate destructor called - starting cleanup");
    
    try {
        // 1) Viewer에 등록된 selection/measurement overlay actor를 먼저 제거한다.
        clearCreatedAtomSelectionVisuals();
        clearAllCenterMeasurements();
        clearAllDihedralMeasurements();
        clearAllAngleMeasurements();
        clearAllDistanceMeasurements();

        // 2) renderer가 소유한 atom/bond/cell pipeline을 정리한다.
        if (m_vtkRenderer) {
            m_vtkRenderer->clearAllAtomGroupsVTK();
            m_vtkRenderer->clearAllBondGroups();
            m_vtkRenderer->clearUnitCell();
        }
        
        // 3) domain 전역 container와 legacy visibility flag를 초기화한다.
        createdAtoms.clear();
        createdBonds.clear();
        surroundingAtoms.clear();
        surroundingBonds.clear();
        atomGroups.clear();
        bondGroups.clear();
        surroundingsVisible = false;
        atoms::domain::setCellVisible(false);
        
        SPDLOG_INFO("AtomsTemplate destructor completed successfully");
    
        // Existing teardown path keeps this reset for compatibility with previous lifecycle behavior.
        m_chargeDensityUI = std::make_unique<atoms::ui::ChargeDensityUI>(this);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Critical exception in AtomsTemplate destructor: {}", e.what());
    }
}

void AtomsTemplate::setCellVisible(bool visible) {
    for (auto& [id, entry] : m_UnitCells) {
        (void)id;
        entry.visible = visible;
    }
    if (m_vtkRenderer) {
        m_vtkRenderer->setUnitCellVisible(visible);
    }
    atoms::domain::setCellVisible(visible);
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::SetStructureVisible(bool visible) {
    m_StructureVisible = visible;

    for (auto& [id, entry] : m_Structures) {
        entry.visible = visible;
    }
    for (auto& [id, cellEntry] : m_UnitCells) {
        (void)id;
        cellEntry.visible = visible;
    }
    for (const auto& [id, entry] : m_Structures) {
        (void)entry;
        m_StructureBondsVisible[id] = visible;
    }

    if (m_vtkRenderer) {
        m_vtkRenderer->setUnitCellVisible(visible);
    }
    atoms::domain::setCellVisible(visible);

    for (auto& [symbol, vis] : m_AtomGroupVisibility) {
        vis = visible;
    }
    m_BondsVisible = visible;
    if (m_chargeDensityUI && m_chargeDensityUI->hasData()) {
        m_chargeDensityUI->setIsosurfaceVisible(visible);
    }
    if (m_chargeDensityUI && m_ChargeDensityStructureId >= 0) {
        m_chargeDensityUI->setStructureVisible(visible);
    }

    refreshRenderedGroups();
}


void AtomsTemplate::SetAtomGroupVisible(const std::string& symbol, bool visible) {
    m_AtomGroupVisibility[symbol] = visible;
    
    if (m_vtkRenderer) {
        m_vtkRenderer->setAtomGroupVisible(symbol, visible);
    }
    if (m_chargeDensityUI) {
        m_chargeDensityUI->refreshMagnetizationArrowSamples();
    }
    VtkViewer::Instance().RequestRender();
}


bool AtomsTemplate::IsAtomGroupVisible(const std::string& symbol) const {
    auto it = m_AtomGroupVisibility.find(symbol);
    if (it != m_AtomGroupVisibility.end()) {
        return it->second;
    }
    // 명시 override가 없으면 전체 structure visibility를 따른다.
    return m_StructureVisible;
}

bool AtomsTemplate::IsAtomVisibleById(uint32_t atomId) const {
    auto it = m_AtomVisibilityById.find(atomId);
    if (it != m_AtomVisibilityById.end()) {
        return it->second;
    }
    return true;
}

void AtomsTemplate::SetAtomVisibleById(uint32_t atomId, bool visible) {
    if (atomId == 0) {
        return;
    }
    m_AtomVisibilityById[atomId] = visible;
    refreshRenderedGroups();
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::SetAtomVisibilityForIds(const std::vector<uint32_t>& atomIds, bool visible) {
    bool changed = false;
    for (uint32_t atomId : atomIds) {
        if (atomId == 0) {
            continue;
        }
        auto it = m_AtomVisibilityById.find(atomId);
        if (it == m_AtomVisibilityById.end() || it->second != visible) {
            m_AtomVisibilityById[atomId] = visible;
            changed = true;
        }
    }
    if (!changed) {
        return;
    }
    refreshRenderedGroups();
    VtkViewer::Instance().RequestRender();
}

bool AtomsTemplate::IsAtomLabelVisibleById(uint32_t atomId) const {
    auto it = m_AtomLabelVisibilityById.find(atomId);
    if (it != m_AtomLabelVisibilityById.end()) {
        return it->second;
    }
    return false;
}

void AtomsTemplate::SetAtomLabelVisibleById(uint32_t atomId, bool visible) {
    if (atomId == 0) {
        return;
    }
    auto it = m_AtomLabelVisibilityById.find(atomId);
    if (it != m_AtomLabelVisibilityById.end() && it->second == visible) {
        return;
    }
    m_AtomLabelVisibilityById[atomId] = visible;
    refreshLabelActors();
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::SetAtomLabelVisibilityForIds(const std::vector<uint32_t>& atomIds, bool visible) {
    bool changed = false;
    for (uint32_t atomId : atomIds) {
        if (atomId == 0) {
            continue;
        }
        auto it = m_AtomLabelVisibilityById.find(atomId);
        if (it == m_AtomLabelVisibilityById.end() || it->second != visible) {
            m_AtomLabelVisibilityById[atomId] = visible;
            changed = true;
        }
    }
    if (!changed) {
        return;
    }
    refreshLabelActors();
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::SetBondsVisible(bool visible) {
    m_BondsVisible = visible;
    for (const auto& [id, entry] : m_Structures) {
        (void)entry;
        m_StructureBondsVisible[id] = visible;
    }
    refreshRenderedGroups();
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::SetBondsVisible(int32_t id, bool visible) {
    if (id < 0) {
        SetBondsVisible(visible);
        return;
    }
    m_StructureBondsVisible[id] = visible;
    refreshRenderedGroups();
    VtkViewer::Instance().RequestRender();
}

bool AtomsTemplate::IsBondsVisible(int32_t id) const {
    if (id < 0) {
        return m_BondsVisible;
    }
    auto it = m_StructureBondsVisible.find(id);
    if (it != m_StructureBondsVisible.end()) {
        return it->second;
    }
    return m_BondsVisible;
}

bool AtomsTemplate::IsBondVisibleById(uint32_t bondId) const {
    auto it = m_BondVisibilityById.find(bondId);
    if (it != m_BondVisibilityById.end()) {
        return it->second;
    }
    return true;
}

void AtomsTemplate::SetBondVisibleById(uint32_t bondId, bool visible) {
    if (bondId == 0) {
        return;
    }
    m_BondVisibilityById[bondId] = visible;
    refreshRenderedGroups();
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::SetBondVisibilityForIds(const std::vector<uint32_t>& bondIds, bool visible) {
    bool changed = false;
    for (uint32_t bondId : bondIds) {
        if (bondId == 0) {
            continue;
        }
        auto it = m_BondVisibilityById.find(bondId);
        if (it == m_BondVisibilityById.end() || it->second != visible) {
            m_BondVisibilityById[bondId] = visible;
            changed = true;
        }
    }
    if (!changed) {
        return;
    }
    refreshRenderedGroups();
    VtkViewer::Instance().RequestRender();
}

bool AtomsTemplate::IsBondLabelVisibleById(uint32_t bondId) const {
    auto it = m_BondLabelVisibilityById.find(bondId);
    if (it != m_BondLabelVisibilityById.end()) {
        return it->second;
    }
    return false;
}

void AtomsTemplate::SetBondLabelVisibleById(uint32_t bondId, bool visible) {
    if (bondId == 0) {
        return;
    }
    auto it = m_BondLabelVisibilityById.find(bondId);
    if (it != m_BondLabelVisibilityById.end() && it->second == visible) {
        return;
    }
    m_BondLabelVisibilityById[bondId] = visible;
    refreshLabelActors();
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::SetBondLabelVisibilityForIds(const std::vector<uint32_t>& bondIds, bool visible) {
    bool changed = false;
    for (uint32_t bondId : bondIds) {
        if (bondId == 0) {
            continue;
        }
        auto it = m_BondLabelVisibilityById.find(bondId);
        if (it == m_BondLabelVisibilityById.end() || it->second != visible) {
            m_BondLabelVisibilityById[bondId] = visible;
            changed = true;
        }
    }
    if (!changed) {
        return;
    }
    refreshLabelActors();
    VtkViewer::Instance().RequestRender();
}

std::vector<std::pair<std::string, size_t>> AtomsTemplate::GetAtomGroupSummary() const {
    std::vector<std::pair<std::string, size_t>> summary;
    for (const auto& [symbol, group] : atomGroups) {
        // createdAtoms에서 해당 symbol의 개수 카운트
        size_t count = 0;
        for (const auto& atom : createdAtoms) {
            if (atom.symbol == symbol) {
                count++;
            }
        }
        if (count > 0) {
            summary.emplace_back(symbol, count);
        }
    }
    return summary;
}

void AtomsTemplate::RequestBuilderSection(BuilderSectionRequest section) {
    switch (section) {
    case BuilderSectionRequest::BravaisLatticeTemplates:
        m_PendingBuilderSection = PendingBuilderSection::BravaisLatticeTemplates;
        break;
    case BuilderSectionRequest::AddAtoms:
        m_PendingBuilderSection = PendingBuilderSection::AddAtoms;
        break;
    case BuilderSectionRequest::BrillouinZone:
        m_PendingBuilderSection = PendingBuilderSection::BrillouinZone;
        break;
    }
}

void AtomsTemplate::RequestEditorSection(EditorSectionRequest section) {
    switch (section) {
    case EditorSectionRequest::Atoms:
        m_PendingEditorSection = PendingEditorSection::Atoms;
        break;
    case EditorSectionRequest::Bonds:
        m_PendingEditorSection = PendingEditorSection::Bonds;
        break;
    case EditorSectionRequest::Cell:
        m_PendingEditorSection = PendingEditorSection::Cell;
        break;
    }
}

AtomsTemplate::ChargeDensityAdvancedGridVisibilityState&
AtomsTemplate::ensureChargeDensityAdvancedGridVisibilityState(int32_t meshId) {
    auto it = m_ChargeDensityAdvancedGridVisibility.find(meshId);
    if (it != m_ChargeDensityAdvancedGridVisibility.end()) {
        return it->second;
    }

    ChargeDensityAdvancedGridVisibilityState state {};
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh && mesh->GetVolumeMeshActor()) {
        state.surfaceVisible = mesh->GetVolumeSurfaceVisibility();
        state.volumeVisible = mesh->GetVolumeRenderVisibility();
    }

    auto inserted = m_ChargeDensityAdvancedGridVisibility.emplace(meshId, state);
    return inserted.first->second;
}

bool AtomsTemplate::getChargeDensityAdvancedGridVisibilityValue(
    const ChargeDensityAdvancedGridVisibilityState& state, bool volumeMode) {
    return volumeMode ? state.volumeVisible : state.surfaceVisible;
}

void AtomsTemplate::setChargeDensityAdvancedGridVisibilityValue(
    ChargeDensityAdvancedGridVisibilityState& state, bool volumeMode, bool visible) {
    if (volumeMode) {
        state.volumeVisible = visible;
    } else {
        state.surfaceVisible = visible;
    }
}

void AtomsTemplate::captureChargeDensityAdvancedGridVisibilityFromMesh(int32_t meshId, Mesh* mesh) {
    if (!mesh || !mesh->GetVolumeMeshActor()) {
        return;
    }
    const TreeNode* node = MeshManager::Instance().GetMeshTree()->GetTreeNodeById(meshId);
    if (node && node->GetParent() && node->GetParent()->GetId() > 0) {
        if (!IsStructureVisible(node->GetParent()->GetId())) {
            return;
        }
    }
    ChargeDensityAdvancedGridVisibilityState& state =
        ensureChargeDensityAdvancedGridVisibilityState(meshId);
    state.surfaceVisible = mesh->GetVolumeSurfaceVisibility();
    state.volumeVisible = mesh->GetVolumeRenderVisibility();
}

void AtomsTemplate::setChargeDensityGridMeshVisibilityImmediate(
    int32_t meshId, bool surfaceVisible, bool volumeVisible) {
    MeshManager& meshManager = MeshManager::Instance();
    Mesh* mesh = meshManager.GetMeshByIdMutable(meshId);
    if (!mesh || !mesh->GetVolumeMeshActor()) {
        return;
    }

    const bool anyVisible = surfaceVisible || volumeVisible;
    if (anyVisible) {
        MeshDetail::Instance().SetUiVolumeMeshVisibility(true);
    }
    mesh->SetVolumeSurfaceVisibility(surfaceVisible);
    mesh->SetVolumeRenderVisibility(volumeVisible);
    mesh->SetVolumeMeshVisibility(anyVisible);

    TreeNode* node = meshManager.GetMeshTree()->GetTreeNodeByIdMutable(meshId);
    if (!node) {
        return;
    }
    if (surfaceVisible && volumeVisible) {
        node->SetIconState(IconState::VISIBLE);
    } else if (!surfaceVisible && !volumeVisible) {
        node->SetIconState(IconState::HIDDEN);
    } else {
        node->SetIconState(IconState::PARTIAL);
    }
    MeshManager::SetParentIconState(node);
}

void AtomsTemplate::applyChargeDensityAdvancedGridVisibilityToMesh(int32_t meshId, Mesh* mesh) {
    if (!mesh || !mesh->GetVolumeMeshActor()) {
        return;
    }
    ChargeDensityAdvancedGridVisibilityState& state =
        ensureChargeDensityAdvancedGridVisibilityState(meshId);
    bool surfaceVisible = state.surfaceVisible;
    bool volumeVisible = state.volumeVisible;

    const TreeNode* node = MeshManager::Instance().GetMeshTree()->GetTreeNodeById(meshId);
    if (node && node->GetParent() && node->GetParent()->GetId() > 0) {
        if (!IsStructureVisible(node->GetParent()->GetId())) {
            surfaceVisible = false;
            volumeVisible = false;
        }
    }

    setChargeDensityGridMeshVisibilityImmediate(meshId, surfaceVisible, volumeVisible);
}

bool AtomsTemplate::IsChargeDensityAdvancedGridVisible(int32_t meshId, bool volumeMode) {
    if (meshId < 0) {
        return false;
    }
    const ChargeDensityAdvancedGridVisibilityState& state =
        ensureChargeDensityAdvancedGridVisibilityState(meshId);
    return getChargeDensityAdvancedGridVisibilityValue(state, volumeMode);
}

void AtomsTemplate::SetChargeDensityAdvancedGridVisible(
    int32_t meshId, bool volumeMode, bool visible) {
    if (meshId < 0) {
        return;
    }

    ChargeDensityAdvancedGridVisibilityState& state =
        ensureChargeDensityAdvancedGridVisibilityState(meshId);
    setChargeDensityAdvancedGridVisibilityValue(state, volumeMode, visible);

    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (!mesh || !mesh->GetVolumeMeshActor()) {
        return;
    }
    applyChargeDensityAdvancedGridVisibilityToMesh(meshId, mesh);
}

void AtomsTemplate::SetAllChargeDensityAdvancedGridVisible(
    int32_t structureId, bool volumeMode, bool visible) {
    if (structureId < 0) {
        return;
    }

    MeshManager& meshManager = MeshManager::Instance();
    const TreeNode* structureNode = meshManager.GetMeshTree()->GetTreeNodeById(structureId);
    if (!structureNode) {
        return;
    }

    const TreeNode* child = structureNode->GetLeftChild();
    while (child) {
        Mesh* mesh = meshManager.GetMeshByIdMutable(child->GetId());
        if (mesh && !mesh->IsXsfStructure() && mesh->GetVolumeMeshActor()) {
            SetChargeDensityAdvancedGridVisible(child->GetId(), volumeMode, visible);
        }
        child = child->GetRightSibling();
    }
}

void AtomsTemplate::HideChargeDensityGridDataForStructure(int32_t structureId) {
    if (structureId < 0) {
        return;
    }

    if (m_chargeDensityUI && m_ChargeDensityStructureId == structureId) {
        m_chargeDensityUI->setAllSimpleGridVisible(false);
        m_chargeDensityUI->setAllSliceGridVisible(false);
        m_chargeDensityUI->setMagnetizationArrowVisible(false);
    }
    SetAllChargeDensityAdvancedGridVisible(structureId, false, false);
    SetAllChargeDensityAdvancedGridVisible(structureId, true, false);
}

void AtomsTemplate::ApplyChargeDensityAdvancedGridVisibilityForStructure(int32_t structureId) {
    if (structureId < 0) {
        return;
    }

    MeshManager& meshManager = MeshManager::Instance();
    const TreeNode* structureNode = meshManager.GetMeshTree()->GetTreeNodeById(structureId);
    if (!structureNode) {
        return;
    }

    const TreeNode* child = structureNode->GetLeftChild();
    while (child) {
        Mesh* mesh = meshManager.GetMeshByIdMutable(child->GetId());
        if (mesh && !mesh->IsXsfStructure() && mesh->GetVolumeMeshActor()) {
            applyChargeDensityAdvancedGridVisibilityToMesh(child->GetId(), mesh);
        }
        child = child->GetRightSibling();
    }
}

void AtomsTemplate::setCurrentStructureGridRenderMode(bool volumeMode) {
    int32_t targetStructureId = m_CurrentStructureId;
    if (targetStructureId < 0) {
        targetStructureId = m_ChargeDensityStructureId;
    }
    if (targetStructureId < 0) {
        return;
    }

    const Mesh::VolumeRenderMode mode = volumeMode
        ? Mesh::VolumeRenderMode::Volume
        : Mesh::VolumeRenderMode::Surface;

    MeshManager& meshManager = MeshManager::Instance();
    meshManager.GetMeshTree()->TraverseTree([&](const TreeNode* node, void*) {
        if (!node) {
            return;
        }
        const int32_t id = node->GetId();
        if (id <= 0) {
            return;
        }
        const TreeNode* parent = node->GetParent();
        if (!parent || parent->GetId() != targetStructureId) {
            return;
        }
        Mesh* mesh = meshManager.GetMeshByIdMutable(id);
        if (!mesh || !mesh->GetVolumeMeshActor()) {
            return;
        }
        captureChargeDensityAdvancedGridVisibilityFromMesh(id, mesh);
        mesh->SetVolumeRenderMode(mode);
        applyChargeDensityAdvancedGridVisibilityToMesh(id, mesh);
    });
}

void AtomsTemplate::syncChargeDensityUiToAdvancedMesh(int32_t meshId) {
    if (!m_chargeDensityUI || meshId < 0) {
        return;
    }

    const Mesh* mesh = MeshManager::Instance().GetMeshById(meshId);
    if (!mesh || !mesh->GetVolumeMeshActor()) {
        return;
    }

    const std::string meshName = mesh->GetName();
    m_chargeDensityUI->selectGridDataForInformationByName(meshName);

    const double* range = mesh->GetVolumeDataRange();
    const double dataMin = (range != nullptr) ? range[0] : 0.0;
    const double dataMax = (range != nullptr) ? range[1] : 1.0;
    m_chargeDensityUI->syncSliceDisplayFromVolume(
        meshName,
        mesh->GetVolumeWindow(),
        mesh->GetVolumeLevel(),
        mesh->GetVolumeColorMidpoint(),
        mesh->GetVolumeColorSharpness(),
        dataMin,
        dataMax);
}

void AtomsTemplate::RequestDataMenu(DataMenuRequest request) {
    switch (request) {
    case DataMenuRequest::Isosurface:
        m_ChargeDensityViewType = ChargeDensityViewType::Simple;
        applyChargeDensityViewType();
        m_PendingAdvancedSection = PendingAdvancedSection::ChargeDensity;
        break;
    case DataMenuRequest::Surface:
        m_ChargeDensityViewType = ChargeDensityViewType::Advanced;
        applyChargeDensityViewType();
        setCurrentStructureGridRenderMode(false);
        m_PendingAdvancedSection = PendingAdvancedSection::ChargeDensity;
        break;
    case DataMenuRequest::Volumetric:
        m_ChargeDensityViewType = ChargeDensityViewType::Advanced;
        applyChargeDensityViewType();
        setCurrentStructureGridRenderMode(true);
        m_PendingAdvancedSection = PendingAdvancedSection::ChargeDensity;
        break;
    case DataMenuRequest::Plane:
        m_ChargeDensityViewType = ChargeDensityViewType::Advanced;
        applyChargeDensityViewType();
        if (m_chargeDensityUI) {
            m_chargeDensityUI->setSliceVisible(true);
        }
        m_PendingAdvancedSection = PendingAdvancedSection::SliceViewer;
        break;
    case DataMenuRequest::MagnetizationArrow:
        m_ChargeDensityViewType = ChargeDensityViewType::Simple;
        applyChargeDensityViewType();
        if (m_chargeDensityUI) {
            m_chargeDensityUI->selectMagnetizationArrow();
        }
        m_PendingAdvancedSection = PendingAdvancedSection::None;
        break;
    }
}

void AtomsTemplate::RequestForcedBuilderWindowLayout(const ImVec2& pos, const ImVec2& size, int frames) {
    m_BuilderWindowLayoutRequest.enabled = true;
    m_BuilderWindowLayoutRequest.pos = pos;
    m_BuilderWindowLayoutRequest.size = size;
    m_BuilderWindowLayoutRequest.framesRemaining = std::max(frames, 1);
}

void AtomsTemplate::RequestForcedEditorWindowLayout(const ImVec2& pos, const ImVec2& size, int frames) {
    m_EditorWindowLayoutRequest.enabled = true;
    m_EditorWindowLayoutRequest.pos = pos;
    m_EditorWindowLayoutRequest.size = size;
    m_EditorWindowLayoutRequest.framesRemaining = std::max(frames, 1);
}

void AtomsTemplate::RequestForcedAdvancedWindowLayout(const ImVec2& pos, const ImVec2& size, int frames) {
    m_AdvancedWindowLayoutRequest.enabled = true;
    m_AdvancedWindowLayoutRequest.pos = pos;
    m_AdvancedWindowLayoutRequest.size = size;
    m_AdvancedWindowLayoutRequest.framesRemaining = std::max(frames, 1);
}

void AtomsTemplate::applyForcedWindowLayout(WindowLayoutRequest& request) {
    if (!request.enabled || request.framesRemaining <= 0) {
        return;
    }

    ImGui::SetNextWindowDockID(0, ImGuiCond_Always);
    ImGui::SetNextWindowPos(request.pos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(request.size, ImGuiCond_Always);

    --request.framesRemaining;
    if (request.framesRemaining <= 0) {
        request.enabled = false;
    }
}

void AtomsTemplate::RenderCrystalTemplatesWindow(bool* openWindow) {
    if (openWindow != nullptr && !*openWindow) {
        return;
    }

    if (m_PendingBuilderSection == PendingBuilderSection::BravaisLatticeTemplates) {
        m_PendingBuilderSection = PendingBuilderSection::None;
    }

    ImGui::SetNextWindowSize(ImVec2(500, 600), ImGuiCond_FirstUseEver);
    applyForcedWindowLayout(m_BuilderWindowLayoutRequest);
    if (ImGui::Begin("Crystal Templates", openWindow)) {
        if (m_bravaisLatticeUI) {
            m_bravaisLatticeUI->render();
        }
    }
    ImGui::End();
}

void AtomsTemplate::RenderPeriodicTableWindow(bool* openWindow) {
    if (openWindow != nullptr && !*openWindow) {
        return;
    }

    if (m_PendingBuilderSection == PendingBuilderSection::AddAtoms) {
        m_PendingBuilderSection = PendingBuilderSection::None;
    }

    ImGui::SetNextWindowSize(ImVec2(500, 600), ImGuiCond_FirstUseEver);
    applyForcedWindowLayout(m_BuilderWindowLayoutRequest);
    if (ImGui::Begin("Periodic Table", openWindow)) {
        if (m_periodicTableUI) {
            m_periodicTableUI->render();
        }
    }
    ImGui::End();
}

void AtomsTemplate::RenderBrillouinZonePlotWindow(bool* openWindow) {
    if (openWindow != nullptr && !*openWindow) {
        return;
    }

    if (m_PendingBuilderSection == PendingBuilderSection::BrillouinZone) {
        m_PendingBuilderSection = PendingBuilderSection::None;
    }

    ImGui::SetNextWindowSize(ImVec2(500, 600), ImGuiCond_FirstUseEver);
    applyForcedWindowLayout(m_BuilderWindowLayoutRequest);
    if (ImGui::Begin("Brillouin Zone Plot", openWindow)) {
        if (m_bzPlotUI) {
            m_bzPlotUI->render();
        }
    }
    ImGui::End();
}

void AtomsTemplate::RenderCreatedAtomsWindow(bool* openWindow) {
    if (openWindow != nullptr && !*openWindow) {
        return;
    }

    if (m_PendingEditorSection == PendingEditorSection::Atoms) {
        m_PendingEditorSection = PendingEditorSection::None;
    }

    ImGui::SetNextWindowSize(ImVec2(450, 500), ImGuiCond_FirstUseEver);
    applyForcedWindowLayout(m_EditorWindowLayoutRequest);
    if (ImGui::Begin("Created Atoms", openWindow)) {
        if (m_atomEditorUI) {
            m_atomEditorUI->render();
        }
    }
    ImGui::End();
}

void AtomsTemplate::RenderBondsManagementWindow(bool* openWindow) {
    if (openWindow != nullptr && !*openWindow) {
        return;
    }

    if (m_PendingEditorSection == PendingEditorSection::Bonds) {
        m_PendingEditorSection = PendingEditorSection::None;
    }

    ImGui::SetNextWindowSize(ImVec2(450, 500), ImGuiCond_FirstUseEver);
    applyForcedWindowLayout(m_EditorWindowLayoutRequest);
    if (ImGui::Begin("Bonds Management", openWindow)) {
        if (m_bondUI) {
            m_bondUI->render();
        }
    }
    ImGui::End();
}

void AtomsTemplate::RenderCellInformationWindow(bool* openWindow) {
    if (openWindow != nullptr && !*openWindow) {
        return;
    }

    if (m_PendingEditorSection == PendingEditorSection::Cell) {
        m_PendingEditorSection = PendingEditorSection::None;
    }

    ImGui::SetNextWindowSize(ImVec2(450, 500), ImGuiCond_FirstUseEver);
    applyForcedWindowLayout(m_EditorWindowLayoutRequest);
    if (ImGui::Begin("Cell Information", openWindow)) {
        if (m_cellInfoUI) {
            m_cellInfoUI->render();
        }
    }
    ImGui::End();
}

void AtomsTemplate::renderChargeDensityViewerContent() {
    // 1) menu/request 경로에서 열린 section 요청을 소비한다.
    if (m_PendingAdvancedSection == PendingAdvancedSection::ChargeDensity) {
        m_PendingAdvancedSection = PendingAdvancedSection::None;
    }

    // 2) Simple view는 ChargeDensityUI가 자체 grid/isosurface control을 모두 렌더링한다.
    applyChargeDensityViewType();
    ImGui::Spacing();

    if (m_ChargeDensityViewType == ChargeDensityViewType::Simple) {
        m_ActiveChargeDensityGridMeshId = -1;
        if (m_chargeDensityUI) {
            m_chargeDensityUI->renderDataInformation();
            ImGui::Spacing();
            m_chargeDensityUI->render();
        }
        return;
    }

    MeshManager& meshManager = MeshManager::Instance();
    std::vector<int32_t> volumeMeshIds;
    std::vector<std::string> volumeMeshNames;

    // 3) Advanced view는 XSF structure 아래의 volume mesh child만 선택 대상으로 수집한다.
    meshManager.GetMeshTree()->TraverseTree([&](const TreeNode* node, void*) {
        if (!node) {
            return;
        }
        int32_t id = node->GetId();
        if (id <= 0) {
            return;
        }
        const TreeNode* parent = node->GetParent();
        if (!parent || parent->GetId() == 0) {
            return;
        }
        const Mesh* parentMesh = meshManager.GetMeshById(parent->GetId());
        if (!parentMesh || !parentMesh->IsXsfStructure()) {
            return;
        }
        Mesh* mesh = meshManager.GetMeshByIdMutable(id);
        if (!mesh || !mesh->GetVolumeMeshActor()) {
            return;
        }
        volumeMeshIds.push_back(id);
        volumeMeshNames.emplace_back(mesh->GetName());
    });

    if (volumeMeshIds.empty()) {
        m_ActiveChargeDensityGridMeshId = -1;
        if (m_chargeDensityUI) {
            m_chargeDensityUI->renderDataInformation();
            ImGui::Spacing();
        }
        ImGui::TextDisabled("No grid volume data loaded");
        return;
    }

    // 4) ModelTree selection과 panel combo selection을 동기화한다.
    static int selectedIndex = 0;
    static int32_t lastTreeSelection = -1;

    int32_t treeSelected = ModelTree::Instance().GetSelectedMeshId();
    if (treeSelected != -1 && treeSelected != lastTreeSelection) {
        auto it = std::find(volumeMeshIds.begin(), volumeMeshIds.end(), treeSelected);
        if (it != volumeMeshIds.end()) {
            selectedIndex = static_cast<int>(std::distance(volumeMeshIds.begin(), it));
        }
        lastTreeSelection = treeSelected;
    }

    if (selectedIndex < 0 || selectedIndex >= static_cast<int>(volumeMeshIds.size())) {
        selectedIndex = 0;
    }

    std::vector<const char*> nameCstrs;
    nameCstrs.reserve(volumeMeshNames.size());
    for (const auto& name : volumeMeshNames) {
        nameCstrs.push_back(name.c_str());
    }

    ImGui::Text("Mesh");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1);
    ImGui::Combo("##ChargeDensityMeshSelect", &selectedIndex, nameCstrs.data(),
                 static_cast<int>(nameCstrs.size()));
    if (selectedIndex < 0 || selectedIndex >= static_cast<int>(volumeMeshIds.size())) {
        selectedIndex = 0;
    }

    int32_t activeMeshId = volumeMeshIds[selectedIndex];
    m_ActiveChargeDensityGridMeshId = activeMeshId;

    // 5) active mesh의 volume 설정을 ChargeDensityUI data panel과 MeshDetail control에 반영한다.
    syncChargeDensityUiToAdvancedMesh(activeMeshId);
    if (m_chargeDensityUI) {
        m_chargeDensityUI->renderDataInformation();
        ImGui::Spacing();
    }

    MeshDetail::Instance().RenderVolumeControls(
        activeMeshId, "ChargeDensityVolumeControls", false);
    syncChargeDensityUiToAdvancedMesh(activeMeshId);
}

void AtomsTemplate::renderSliceViewerContent() {
    if (m_PendingAdvancedSection == PendingAdvancedSection::SliceViewer) {
        m_PendingAdvancedSection = PendingAdvancedSection::None;
    }

    if (m_chargeDensityUI) {
        if (m_ActiveChargeDensityGridMeshId > 0) {
            const Mesh* activeMesh =
                MeshManager::Instance().GetMeshById(m_ActiveChargeDensityGridMeshId);
            if (activeMesh && activeMesh->GetVolumeMeshActor()) {
                const double* range = activeMesh->GetVolumeDataRange();
                const double dataMin = (range != nullptr) ? range[0] : 0.0;
                const double dataMax = (range != nullptr) ? range[1] : 1.0;
                m_chargeDensityUI->syncSliceDisplayFromVolume(
                    activeMesh->GetName(),
                    activeMesh->GetVolumeWindow(),
                    activeMesh->GetVolumeLevel(),
                    activeMesh->GetVolumeColorMidpoint(),
                    activeMesh->GetVolumeColorSharpness(),
                    dataMin,
                    dataMax);
            } else {
                m_ActiveChargeDensityGridMeshId = -1;
            }
        }
        m_chargeDensityUI->renderSliceViewer();
    } else {
        ImGui::TextDisabled("No charge density data loaded");
    }
}

void AtomsTemplate::renderMagnetizationArrowViewerContent() {
    if (m_chargeDensityUI) {
        m_chargeDensityUI->renderMagnetizationArrowViewer();
    } else {
        ImGui::TextDisabled("No magnetization arrow data");
    }
}

void AtomsTemplate::RenderChargeDensityViewerWindow(bool* openWindow) {
    if (openWindow != nullptr && !*openWindow) {
        return;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    if (viewport != nullptr) {
        const ImVec2 size(viewport->WorkSize.x * 0.3f, viewport->WorkSize.y * 0.7f);
        const ImVec2 pos(viewport->WorkPos.x + viewport->WorkSize.x - size.x, viewport->WorkPos.y);
        ImGui::SetNextWindowDockID(0, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(pos, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(size, ImGuiCond_FirstUseEver);
    } else {
        ImGui::SetNextWindowSize(ImVec2(480, 500), ImGuiCond_FirstUseEver);
    }
    applyForcedWindowLayout(m_AdvancedWindowLayoutRequest);
    if (ImGui::Begin("Charge Density Viewer", openWindow)) {
        renderChargeDensityViewerContent();
    }
    ImGui::End();
}

void AtomsTemplate::RenderSliceViewerWindow(bool* openWindow) {
    if (openWindow != nullptr && !*openWindow) {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(450, 500), ImGuiCond_FirstUseEver);
    applyForcedWindowLayout(m_AdvancedWindowLayoutRequest);
    if (ImGui::Begin("2D Slice Viewer", openWindow)) {
        renderSliceViewerContent();
    }
    ImGui::End();
}

void AtomsTemplate::RenderMagnetizationArrowViewerWindow(bool* openWindow) {
    if (openWindow != nullptr && !*openWindow) {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(460, 420), ImGuiCond_FirstUseEver);
    applyForcedWindowLayout(m_AdvancedWindowLayoutRequest);
    if (ImGui::Begin("Magnetization Arrow Viewer", openWindow)) {
        renderMagnetizationArrowViewerContent();
    }
    ImGui::End();
}





void AtomsTemplate::Render(bool* openBuilder, bool* openEditor) {
    // 1) App에서 전달한 강제 layout 요청은 제한된 frame 동안만 ImGui next-window state로 적용한다.
    auto applyForcedWindowLayout = [](WindowLayoutRequest& request) {
        if (!request.enabled || request.framesRemaining <= 0) {
            return;
        }

        ImGui::SetNextWindowDockID(0, ImGuiCond_Always);
        ImGui::SetNextWindowPos(request.pos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(request.size, ImGuiCond_Always);

        --request.framesRemaining;
        if (request.framesRemaining <= 0) {
            request.enabled = false;
        }
    };

    // 2) menu 요청이 있으면 해당 collapsing header를 이번 frame에 강제로 연다.
    auto requestBuilderSectionOpen = [&](PendingBuilderSection section) {
        if (m_PendingBuilderSection == section) {
            ImGui::SetNextItemOpen(true, ImGuiCond_Always);
            m_PendingBuilderSection = PendingBuilderSection::None;
        }
    };
    auto requestEditorSectionOpen = [&](PendingEditorSection section) {
        if (m_PendingEditorSection == section) {
            ImGui::SetNextItemOpen(true, ImGuiCond_Always);
            m_PendingEditorSection = PendingEditorSection::None;
        }
    };

    // 3) Builder window는 template/periodic table/BZ plot controller를 한 창에 묶는다.
    auto renderBuilderContents = [&]() {
        requestBuilderSectionOpen(PendingBuilderSection::BravaisLatticeTemplates);
        if (ImGui::CollapsingHeader("Crystal Templates")) {
            if (m_bravaisLatticeUI) {
                m_bravaisLatticeUI->render();
            }
        }

        requestBuilderSectionOpen(PendingBuilderSection::AddAtoms);
        if (ImGui::CollapsingHeader("Periodic Table")) {
            if (m_periodicTableUI) {
                m_periodicTableUI->render();
            }
        }

        requestBuilderSectionOpen(PendingBuilderSection::BrillouinZone);
        if (ImGui::CollapsingHeader("Brillouin Zone Plot")) {
            if (m_bzPlotUI) {
                m_bzPlotUI->render();
            }
        }
    };

    // 4) Editor window는 atom/bond/cell 편집 UI를 한 창에 묶는다.
    auto renderEditorContents = [&]() {
        requestEditorSectionOpen(PendingEditorSection::Atoms);
        if (ImGui::CollapsingHeader("Created Atoms")) {
            if (m_atomEditorUI) {
                m_atomEditorUI->render();
            }
        }

        requestEditorSectionOpen(PendingEditorSection::Bonds);
        if (ImGui::CollapsingHeader("Bonds Management")) {
            if (m_bondUI) {
                m_bondUI->render();
            }
        }

        requestEditorSectionOpen(PendingEditorSection::Cell);
        if (ImGui::CollapsingHeader("Cell Information")) {
            if (m_cellInfoUI) {
                m_cellInfoUI->render();
            }
        }

    };

    // Crystal Builder 창
    if (openBuilder != nullptr) {
        if (*openBuilder) {
            // 5) 외부 open flag가 있으면 창 닫힘 상태를 호출자와 공유한다.
            ImGui::SetNextWindowSize(ImVec2(500, 600), ImGuiCond_FirstUseEver);
            applyForcedWindowLayout(m_BuilderWindowLayoutRequest);
            
            if (ImGui::Begin("Crystal Builder", openBuilder)) {
                renderBuilderContents();
            }
            ImGui::End();
        }
    }
    else {
        ImGui::SetNextWindowSize(ImVec2(500, 600), ImGuiCond_FirstUseEver);
        applyForcedWindowLayout(m_BuilderWindowLayoutRequest);
        
        if (ImGui::Begin("Crystal Builder")) {
            renderBuilderContents();
        }
        ImGui::End();
    }

    // Crystal Editor 창
    if (openEditor != nullptr) {
        if (*openEditor) {
            // 6) editor도 동일하게 open flag와 forced layout을 적용한다.
            ImGui::SetNextWindowSize(ImVec2(450, 500), ImGuiCond_FirstUseEver);
            applyForcedWindowLayout(m_EditorWindowLayoutRequest);
            
            if (ImGui::Begin("Crystal Editor", openEditor)) {
                renderEditorContents();
            }
            ImGui::End();
        }
    }
    else {
        ImGui::SetNextWindowSize(ImVec2(450, 500), ImGuiCond_FirstUseEver);
        applyForcedWindowLayout(m_EditorWindowLayoutRequest);
        
        if (ImGui::Begin("Crystal Editor")) {
            renderEditorContents();
        }
        ImGui::End();
    }
}

void AtomsTemplate::RenderAdvancedView(bool* openAdvanced) {
    // 1) Advanced window layout 요청은 별도 state로 관리한다.
    auto applyForcedWindowLayout = [&](WindowLayoutRequest& request) {
        if (!request.enabled || request.framesRemaining <= 0) {
            return;
        }

        ImGui::SetNextWindowDockID(0, ImGuiCond_Always);
        ImGui::SetNextWindowPos(request.pos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(request.size, ImGuiCond_Always);

        --request.framesRemaining;
        if (request.framesRemaining <= 0) {
            request.enabled = false;
        }
    };

    // 2) Charge density와 slice viewer section을 하나의 Advanced panel에 렌더링한다.
    auto renderChargeDensityViewer = [&]() {
        if (m_PendingAdvancedSection == PendingAdvancedSection::ChargeDensity) {
            ImGui::SetNextItemOpen(true, ImGuiCond_Always);
            m_PendingAdvancedSection = PendingAdvancedSection::None;
        }
        if (ImGui::CollapsingHeader("Charge Density Viewer", ImGuiTreeNodeFlags_DefaultOpen)) {
            applyChargeDensityViewType();
            ImGui::Spacing();
            if (m_chargeDensityUI) {
                m_chargeDensityUI->renderDataInformation();
                ImGui::Spacing();
            }

            if (m_ChargeDensityViewType == ChargeDensityViewType::Simple) {
                if (m_chargeDensityUI) {
                    m_chargeDensityUI->render();
                }
            } else {
                MeshManager& meshManager = MeshManager::Instance();
                std::vector<int32_t> volumeMeshIds;
                std::vector<std::string> volumeMeshNames;

                // 3) Advanced mode에서는 structure child volume mesh를 직접 선택해 MeshDetail control을 연다.
                meshManager.GetMeshTree()->TraverseTree([&](const TreeNode* node, void*) {
                    if (!node) {
                        return;
                    }
                    int32_t id = node->GetId();
                    if (id <= 0) {
                        return;
                    }
                    const TreeNode* parent = node->GetParent();
                    if (!parent || parent->GetId() == 0) {
                        return;
                    }
                    const Mesh* parentMesh = meshManager.GetMeshById(parent->GetId());
                    if (!parentMesh || !parentMesh->IsXsfStructure()) {
                        return;
                    }
                    Mesh* mesh = meshManager.GetMeshByIdMutable(id);
                    if (!mesh || !mesh->GetVolumeMeshActor()) {
                        return;
                    }
                    volumeMeshIds.push_back(id);
                    volumeMeshNames.emplace_back(mesh->GetName());
                });

                if (volumeMeshIds.empty()) {
                    ImGui::TextDisabled("No grid volume data loaded");
                } else {
                    static int selectedIndex = 0;
                    static int32_t lastTreeSelection = -1;

                    int32_t treeSelected = ModelTree::Instance().GetSelectedMeshId();
                    if (treeSelected != -1 && treeSelected != lastTreeSelection) {
                        auto it = std::find(volumeMeshIds.begin(), volumeMeshIds.end(), treeSelected);
                        if (it != volumeMeshIds.end()) {
                            selectedIndex = static_cast<int>(std::distance(volumeMeshIds.begin(), it));
                        }
                        lastTreeSelection = treeSelected;
                    }

                    if (selectedIndex < 0 || selectedIndex >= static_cast<int>(volumeMeshIds.size())) {
                        selectedIndex = 0;
                    }

                    std::vector<const char*> nameCstrs;
                    nameCstrs.reserve(volumeMeshNames.size());
                    for (const auto& name : volumeMeshNames) {
                        nameCstrs.push_back(name.c_str());
                    }

                    ImGui::Text("Mesh");
                    ImGui::SameLine();
                    ImGui::SetNextItemWidth(-1);
                    ImGui::Combo("##ChargeDensityMeshSelect", &selectedIndex, nameCstrs.data(),
                                 static_cast<int>(nameCstrs.size()));

                    int32_t activeMeshId = volumeMeshIds[selectedIndex];
                    MeshDetail::Instance().RenderVolumeControls(
                        activeMeshId, "ChargeDensityVolumeControls", false);
                }
            }
        }

        ImGui::Spacing();
        if (m_PendingAdvancedSection == PendingAdvancedSection::SliceViewer) {
            ImGui::SetNextItemOpen(true, ImGuiCond_Always);
            m_PendingAdvancedSection = PendingAdvancedSection::None;
        }
        if (ImGui::CollapsingHeader("2D Slice Viewer", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (m_chargeDensityUI) {
                m_chargeDensityUI->renderSliceViewer();
            } else {
                ImGui::TextDisabled("No charge density data loaded");
            }
        }
    };

    // 4) openAdvanced pointer가 있으면 caller가 창 close state를 소유한다.
    if (openAdvanced != nullptr) {
        if (*openAdvanced) {
            ImGui::SetNextWindowSize(ImVec2(450, 500), ImGuiCond_FirstUseEver);
            applyForcedWindowLayout(m_AdvancedWindowLayoutRequest);
            if (ImGui::Begin("Advanced View", openAdvanced)) {
                renderChargeDensityViewer();
            }
            ImGui::End();
        }
    } else {
        ImGui::SetNextWindowSize(ImVec2(450, 500), ImGuiCond_FirstUseEver);
        applyForcedWindowLayout(m_AdvancedWindowLayoutRequest);
        if (ImGui::Begin("Advanced View")) {
            renderChargeDensityViewer();
        }
        ImGui::End();
    }
}

void AtomsTemplate::applyChargeDensityViewType() {
    if (!m_ChargeDensityViewTypeInitialized) {
        m_ChargeDensityViewTypeInitialized = true;
    }
    // View type controls the panel layout only; actor visibility is managed independently.
    if (!m_ChargeDensityGridDataSuppressedByBZ) {
        setChargeDensityVolumeSuppressed(false);
        setGridChargeDensitySuppressed(false);
    }
    m_LastChargeDensityViewType = m_ChargeDensityViewType;
}

void AtomsTemplate::setChargeDensityVolumeSuppressed(bool suppressed) {
    if (m_ChargeDensityVolumeMeshId < 0) {
        return;
    }
    MeshManager& meshManager = MeshManager::Instance();
    Mesh* mesh = meshManager.GetMeshByIdMutable(m_ChargeDensityVolumeMeshId);
    if (!mesh || !mesh->GetVolumeMeshActor()) {
        return;
    }
    mesh->SetVolumeMeshSuppressed(suppressed);
}

void AtomsTemplate::setGridChargeDensitySuppressed(bool suppressed) {
    MeshManager& meshManager = MeshManager::Instance();
    meshManager.GetMeshTree()->TraverseTree([&](const TreeNode* node, void*) {
        if (!node) {
            return;
        }
        int32_t id = node->GetId();
        if (id <= 0) {
            return;
        }
        if (m_ChargeDensityVolumeMeshId >= 0 && id == m_ChargeDensityVolumeMeshId) {
            return;
        }
        const TreeNode* parent = node->GetParent();
        if (!parent || parent->GetId() == 0) {
            return;
        }
        const Mesh* parentMesh = meshManager.GetMeshById(parent->GetId());
        if (!parentMesh || !parentMesh->IsXsfStructure()) {
            return;
        }
        Mesh* mesh = meshManager.GetMeshByIdMutable(id);
        if (!mesh || !mesh->GetVolumeMeshActor()) {
            return;
        }
        mesh->SetVolumeMeshSuppressed(suppressed);
    });
}

bool AtomsTemplate::isChargeDensityGridDataVisibleForStructure(int32_t structureId) {
    // 1) Simple/Slice view는 ChargeDensityUI 내부 grid visibility를 먼저 확인한다.
    if (m_chargeDensityUI &&
        (structureId < 0 || m_ChargeDensityStructureId == structureId)) {
        if (m_chargeDensityUI->isAnySimpleGridVisible() ||
            m_chargeDensityUI->isAnySliceGridVisible()) {
            return true;
        }
    }

    MeshManager& meshManager = MeshManager::Instance();
    // 2) Advanced view는 MeshManager tree의 volume mesh 표시 상태를 검사한다.
    auto hasVisibleAdvancedGrid = [&](const TreeNode* node) {
        if (!node) {
            return false;
        }
        Mesh* mesh = meshManager.GetMeshByIdMutable(node->GetId());
        if (!mesh || mesh->IsXsfStructure() || !mesh->GetVolumeMeshActor()) {
            return false;
        }
        return IsChargeDensityAdvancedGridVisible(node->GetId(), false) ||
               IsChargeDensityAdvancedGridVisible(node->GetId(), true);
    };

    // 3) 특정 structure가 주어지면 해당 structure node의 child grid만 검사한다.
    if (structureId >= 0) {
        const TreeNode* structureNode = meshManager.GetMeshTree()->GetTreeNodeById(structureId);
        if (!structureNode) {
            return false;
        }
        const TreeNode* child = structureNode->GetLeftChild();
        while (child) {
            if (hasVisibleAdvancedGrid(child)) {
                return true;
            }
            child = child->GetRightSibling();
        }
        return false;
    }

    // 4) structure id가 없으면 전체 tree에서 visible advanced grid가 하나라도 있는지 찾는다.
    bool anyVisible = false;
    meshManager.GetMeshTree()->TraverseTree([&](const TreeNode* node, void*) {
        if (anyVisible || !node || node->GetId() <= 0) {
            return;
        }
        const TreeNode* parent = node->GetParent();
        if (!parent || parent->GetId() <= 0) {
            return;
        }
        if (hasVisibleAdvancedGrid(node)) {
            anyVisible = true;
        }
    });
    return anyVisible;
}

void AtomsTemplate::setChargeDensityGridDataSuppressedForBZ(
    int32_t structureId, bool suppressed) {
    m_ChargeDensityGridDataSuppressedByBZ = suppressed;

    setChargeDensityVolumeSuppressed(suppressed);
    setGridChargeDensitySuppressed(suppressed);

    if (m_chargeDensityUI &&
        (structureId < 0 || m_ChargeDensityStructureId == structureId)) {
        const bool structureVisible = structureId < 0
            ? m_StructureVisible
            : IsStructureVisible(structureId);
        m_chargeDensityUI->setStructureVisible(suppressed ? false : structureVisible);
    }
}

void AtomsTemplate::LoadXSFFile(const std::string& filePath) {
    SPDLOG_INFO("Loading XSF file with FileIOManager: {}", filePath);

    if (m_bzPlotUI && m_bzPlotUI->IsShowingBZ()) {
        exitBZPlotMode();
        m_bzPlotUI->SetShowingBZ(false);
    }

    // 기존 구조 초기화
    BatchGuard guard = createBatchGuard();

    if (!m_fileIOManager) {
        SPDLOG_ERROR("FileIOManager not initialized");
        throw std::runtime_error("FileIOManager not initialized");
    }

    std::string errorMessage;
    std::vector<uint32_t> newAtomIds;
    bool ok = m_fileIOManager->initializeStructureFromXSF(filePath, this, errorMessage, &newAtomIds);
    if (!ok) {
        SPDLOG_ERROR("Error during XSF file loading: {}", errorMessage);
        throw std::runtime_error(errorMessage.empty() ? "XSF loading failed" : errorMessage);
    }

    if (!newAtomIds.empty()) {
        createBondsForAtoms(newAtomIds, true, false, false);
    }

    SPDLOG_DEBUG("XSF loading completed");
}

void AtomsTemplate::ParseXSFFileWithManager(const std::string& filePath) {
    if (!m_fileIOManager) {
        SPDLOG_ERROR("FileIOManager not initialized");
        throw std::runtime_error("FileIOManager not initialized");
    }
    
    auto result = m_fileIOManager->loadXSFFile(filePath);
    if (!result.success) {
        SPDLOG_ERROR("Failed to parse XSF file: {}", result.errorMessage);
        throw std::runtime_error("XSF parsing failed: " + result.errorMessage);
    }

    std::string errorMessage;
    std::vector<uint32_t> newAtomIds;
    if (!m_fileIOManager->initializeStructure(result.cellVectors, result.atoms, this, errorMessage, &newAtomIds)) {
        SPDLOG_ERROR("Failed to initialize structure from parsed data: {}", errorMessage);
        throw std::runtime_error(errorMessage.empty() ? "Structure initialization failed" : errorMessage);
    }

    if (!newAtomIds.empty()) {
        createBondsForAtoms(newAtomIds, true, false, false);
    }
    
    SPDLOG_INFO("XSF file parsed and initialized successfully: {} atoms", result.atoms.size());
}

bool AtomsTemplate::LoadXSFParsedData(const atoms::infrastructure::FileIOManager::ParseResult& result, bool renderCell) {
    // 1) BZ plot mode는 cell/renderer state를 점유하므로 import 적용 전에 종료한다.
    if (m_bzPlotUI && m_bzPlotUI->IsShowingBZ()) {
        exitBZPlotMode();
        m_bzPlotUI->SetShowingBZ(false);
    }

    BatchGuard guard = createBatchGuard();

    std::vector<uint32_t> newAtomIds;
    try {
        // 2) parser가 제공한 lattice vector를 domain cell과 unit cell actor에 반영한다.
        if (renderCell) {
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    cellInfo.matrix[i][j] = result.cellVectors[i][j];
                }
            }
            cellInfo.modified = true;
            atoms::domain::calculateInverseMatrix(cellInfo.matrix, cellInfo.invmatrix);
            createUnitCell(cellInfo.matrix);
            atoms::domain::setCellVisible(true);
        } else {
            atoms::domain::setCellVisible(false);
        }

        // 3) atom은 element database의 기본 색상/반지름으로 생성하고 id를 수집한다.
        const auto& elementDB = atoms::domain::ElementDatabase::getInstance();
        for (const auto& atom : result.atoms) {
            const std::string& symbol = atom.symbol;
            const float* position = atom.position;
            atoms::domain::Color4f color = elementDB.getDefaultColor(symbol);
            float radius = elementDB.getDefaultRadius(symbol);
            createAtomSphere(symbol.c_str(), color, radius, position);
            if (!atoms::domain::createdAtoms.empty()) {
                newAtomIds.push_back(atoms::domain::createdAtoms.back().id);
            }
        }

        // 4) 새로 들어온 atom subset만 대상으로 bond를 생성해 기존 structure와 섞이지 않게 한다.
        if (!newAtomIds.empty()) {
            createBondsForAtoms(newAtomIds, true, false, false);
        }
        atoms::domain::setSurroundingsVisible(false);
        return true;
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error applying XSF parsed data: {}", e.what());
        return false;
    }
}

bool AtomsTemplate::LoadPOSCARParsedData(const atoms::infrastructure::FileIOManager::ParseResult& result, bool renderCell) {
    return LoadXSFParsedData(result, renderCell);
}

bool AtomsTemplate::LoadCIFParsedData(
    const atoms::infrastructure::FileIOManager::ParseResult& result) {

    return LoadPOSCARParsedData(result);
}

bool AtomsTemplate::LoadMOLParsedData(
    const atoms::infrastructure::FileIOManager::ParseResult& result) {

    return LoadPOSCARParsedData(result);
}

void AtomsTemplate::clearAllUnifiedAtomGroups() {
    SPDLOG_INFO("Clearing all unified atom groups...");
    try {
        // 1) renderer pipeline과 label actor를 먼저 제거한다.
        if (m_vtkRenderer) {
            m_vtkRenderer->clearAllAtomGroupsVTK();
            m_vtkRenderer->clearAllAtomLabelActors();
        }

        // 2) domain atom group container를 비운다.
        atoms::domain::clearAllAtomGroups();

        SPDLOG_INFO("Successfully cleared all unified atom groups");
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error clearing unified atom groups: {}", e.what());
    }
}

void AtomsTemplate::resetStructure() {
    // 1) measurement/selection actor는 atom container를 비우기 전에 먼저 제거한다.
    clearAllCenterMeasurements();
    clearAllDihedralMeasurements();
    clearAllAngleMeasurements();
    clearAllDistanceMeasurements();

    // 2) atom domain state와 id 기반 visibility override를 초기화한다.
    createdAtoms.clear();
    surroundingAtoms.clear();
    m_AtomVisibilityById.clear();
    m_AtomLabelVisibilityById.clear();

    // 3) atom/bond renderer group과 unit cell actor를 정리한다.
    clearAllUnifiedAtomGroups();
    clearAllBonds();
    m_BondVisibilityById.clear();
    m_BondLabelVisibilityById.clear();
    if (m_vtkRenderer) {
        m_vtkRenderer->clearUnitCell();
        m_vtkRenderer->clearAllStructureLabelActors();
    }
    m_UnitCells.clear();
    atoms::domain::setCellVisible(false);
    cellInfo.hasCell = false;

    // 4) charge density mesh/actor state도 현재 structure reset 범위에 포함한다.
    ClearChargeDensity();

}

// CellInfo storage is owned by atoms::domain::cell_manager.

bool AtomsTemplate::isCellVisible() const {
    return atoms::domain::isCellVisible();
}

bool AtomsTemplate::hasUnitCell() const {
    return atoms::domain::hasUnitCell();
}

bool AtomsTemplate::isSurroundingsVisible() const {
    return surroundingsVisible;
}

void AtomsTemplate::setSurroundingsVisible(bool visible) {
    surroundingsVisible = visible;
}

void AtomsTemplate::SetBoundaryAtomsEnabled(bool enabled) {
    if (enabled == isSurroundingsVisible()) {
        return;
    }

    if (enabled) {
        createSurroundingAtoms();
    } else {
        hideSurroundingAtoms();
    }
    setSurroundingsVisible(enabled);
    VtkViewer::Instance().RequestRender();
}

bool AtomsTemplate::IsBZPlotMode() const {
    return m_bzPlotUI && m_bzPlotUI->IsShowingBZ();
}

void AtomsTemplate::setBravaisLattice(
    atoms::domain::BravaisLatticeType type,
    const atoms::domain::BravaisParameters& params,
    bool preserveExistingAtoms
) {
    SPDLOG_INFO("Setting Bravais lattice: type={}, a={:.3f}, b={:.3f}, c={:.3f}, "
                "alpha={:.1f}째, beta={:.1f}째, gamma={:.1f}째",
                static_cast<int>(type), params.a, params.b, params.c,
                params.alpha, params.beta, params.gamma);

    if (m_bzPlotUI && m_bzPlotUI->IsShowingBZ()) {
        exitBZPlotMode();
        m_bzPlotUI->SetShowingBZ(false);
    }
    
    bool wasSurroundingsVisible = isSurroundingsVisible();
    if (wasSurroundingsVisible) {
        hideSurroundingAtoms();
    }

    try {
        BatchGuard guard = createBatchGuard();

        // 1) Bravais parameter를 domain generator에 넘겨 cell matrix를 계산한다.
        float cellMatrix[3][3];
        atoms::domain::CrystalStructureGenerator::generateLatticeVectors(
            type, params, cellMatrix
        );
        
        SPDLOG_DEBUG("Generated cell matrix:");
        SPDLOG_DEBUG("  v1 = [{:.3f}, {:.3f}, {:.3f}]", 
                     cellMatrix[0][0], cellMatrix[1][0], cellMatrix[2][0]);
        SPDLOG_DEBUG("  v2 = [{:.3f}, {:.3f}, {:.3f}]", 
                     cellMatrix[0][1], cellMatrix[1][1], cellMatrix[2][1]);
        SPDLOG_DEBUG("  v3 = [{:.3f}, {:.3f}, {:.3f}]", 
                     cellMatrix[0][2], cellMatrix[1][2], cellMatrix[2][2]);
        
        if (preserveExistingAtoms) {
            // 2-A) 기존 atom을 유지하는 경로: unit cell만 교체하고 fractional 좌표로 위치를 재계산한다.
            SPDLOG_INFO("Updating unit cell while preserving existing atoms...");
            clearUnitCell();
            createUnitCell(cellMatrix);

            for (auto& atom : createdAtoms) {
                float cartPos[3];
                atoms::domain::fractionalToCartesian(atom.fracPosition, cartPos, cellMatrix);

                atom.position[0] = cartPos[0];
                atom.position[1] = cartPos[1];
                atom.position[2] = cartPos[2];
                atom.tempPosition[0] = cartPos[0];
                atom.tempPosition[1] = cartPos[1];
                atom.tempPosition[2] = cartPos[2];
                atom.tempFracPosition[0] = atom.fracPosition[0];
                atom.tempFracPosition[1] = atom.fracPosition[1];
                atom.tempFracPosition[2] = atom.fracPosition[2];
                atom.tempSymbol = atom.symbol;
                atom.tempRadius = atom.radius;
                atom.modified = false;

                auto it = atomGroups.find(atom.symbol);
                if (it == atomGroups.end()) {
                    continue;
                }
                auto& group = it->second;
                auto idIt = std::find(group.atomIds.begin(), group.atomIds.end(), atom.id);
                if (idIt == group.atomIds.end()) {
                    continue;
                }

                size_t instanceIndex = static_cast<size_t>(std::distance(group.atomIds.begin(), idIt));
                if (instanceIndex >= group.transforms.size()) {
                    continue;
                }

                vtkSmartPointer<vtkTransform> transform = group.transforms[instanceIndex];
                if (!transform) {
                    continue;
                }

                transform->Identity();
                transform->Translate(cartPos[0], cartPos[1], cartPos[2]);

                float adjustedRadius = atom.radius * 0.5f;
                float scaleFactor = adjustedRadius / 0.5f;
                transform->Scale(scaleFactor, scaleFactor, scaleFactor);

                scheduleAtomGroupUpdate(atom.symbol);
            }

            // 2-B) cell 변경 뒤 bond/surrounding atom은 새 geometry 기준으로 재생성한다.
            clearAllBonds();
            if (wasSurroundingsVisible) {
                createSurroundingAtoms();
            } else if (!createdAtoms.empty()) {
                createAllBonds();
            }
        } else {
            // 2-C) 새 lattice로 시작하는 경로: structure state를 비우고 unit cell만 생성한다.
            SPDLOG_INFO("Resetting structure for new lattice...");
            resetStructure();
            createUnitCell(cellMatrix);
            clearAllBonds();
        }
        
        // 3) domain과 renderer 양쪽에서 unit cell visibility를 켠다.
        if (m_vtkRenderer) {
            m_vtkRenderer->setUnitCellVisible(true);
        }
        atoms::domain::setCellVisible(true);
        
        SPDLOG_INFO("Bravais lattice setup complete: {} ({} atoms)",
                    atoms::domain::CrystalStructureGenerator::getLatticeName(type),
                    createdAtoms.size());
        
    } catch (const std::exception& e) {
        // UI 호출 경로에서 예외가 전파되어 render loop가 중단되지 않도록 로그만 남긴다.
        SPDLOG_ERROR("Failed to set Bravais lattice: {}", e.what());
    }
}

bool AtomsTemplate::enterBZPlotMode(
    const std::string& path,
    int npoints,
    bool showVectors,
    bool showLabels,
    std::string& outErrorMessage
) {
    outErrorMessage.clear();
    if (!m_bzPlotController) {
        outErrorMessage = "BZPlotController not initialized";
        SPDLOG_ERROR("{}", outErrorMessage);
        return false;
    }

    const int32_t targetStructureId =
        m_ChargeDensityStructureId >= 0 ? m_ChargeDensityStructureId : m_CurrentStructureId;
    const bool hadVisibleGridData =
        isChargeDensityGridDataVisibleForStructure(targetStructureId);

    setMeasurementVisibilitySuppressedByBZ(true);
    setChargeDensityGridDataSuppressedForBZ(targetStructureId, true);
    const bool success = m_bzPlotController->enterBZPlotMode(
        this,
        cellInfo,
        path,
        npoints,
        showVectors,
        showLabels,
        outErrorMessage
    );
    if (!success) {
        setChargeDensityGridDataSuppressedForBZ(targetStructureId, false);
        setMeasurementVisibilitySuppressedByBZ(false);
    } else if (hadVisibleGridData) {
        VtkViewer::Instance().ResetView();
    }
    return success;
}

void AtomsTemplate::exitBZPlotMode() {
    if (!m_bzPlotController) {
        SPDLOG_ERROR("BZPlotController not initialized");
        return;
    }
    m_bzPlotController->exitBZPlotMode(this);
    const int32_t targetStructureId =
        m_ChargeDensityStructureId >= 0 ? m_ChargeDensityStructureId : m_CurrentStructureId;
    setChargeDensityGridDataSuppressedForBZ(targetStructureId, false);
    setMeasurementVisibilitySuppressedByBZ(false);
}

// ============================================================================
// Atom/Bond renderer interface
// ============================================================================

void AtomsTemplate::initializeUnifiedAtomGroupVTK(const std::string& symbol, float radius) {
    if (m_vtkRenderer) {
        m_vtkRenderer->initializeAtomGroupVTK(symbol, radius);
    }
}

void AtomsTemplate::updateUnifiedAtomGroupVTK(const std::string& symbol) {
    if (atomGroups.find(symbol) == atomGroups.end()) {
        SPDLOG_ERROR("Unified atom group not found for symbol: {}", symbol);
        return;
    }
    
    auto& group = atomGroups[symbol];

    std::vector<vtkSmartPointer<vtkTransform>> filteredTransforms;
    std::vector<atoms::domain::Color4f> filteredColors;
    filteredTransforms.reserve(group.transforms.size());
    filteredColors.reserve(group.colors.size());

    // 1) domain group 전체에서 structure/atom visibility를 통과한 instance만 추린다.
    for (size_t i = 0; i < group.atomIds.size(); ++i) {
        int32_t structureId = -1;
        if (!getAtomStructureId(group.atomIds[i], structureId)) {
            continue;
        }
        if (IsStructureVisible(structureId) && IsAtomVisibleById(group.atomIds[i])) {
            filteredTransforms.push_back(group.transforms[i]);
            filteredColors.push_back(group.colors[i]);
        }
    }
    
    // 2) 필터링된 transform/color 배열만 renderer instancing buffer에 전달한다.
    if (m_vtkRenderer) {
        m_vtkRenderer->updateAtomGroupVTK(symbol, filteredTransforms, filteredColors);
    }
}

void AtomsTemplate::initializeBondGroupVTK(const std::string& bondTypeKey, float radius) {
    if (m_bondRenderer) {
        m_bondRenderer->initializeBondGroup(bondTypeKey, radius);
        return;
    }
    if (m_vtkRenderer) {
        m_vtkRenderer->initializeBondGroup(bondTypeKey, radius);
    }
}

void AtomsTemplate::updateBondGroupVTK(const std::string& bondTypeKey) {
    if (bondGroups.find(bondTypeKey) == bondGroups.end()) {
        SPDLOG_ERROR("Bond group info not found for key: {}", bondTypeKey);
        return;
    }
    
    auto& group = bondGroups[bondTypeKey];

    std::vector<vtkSmartPointer<vtkTransform>> t1;
    std::vector<vtkSmartPointer<vtkTransform>> t2;
    std::vector<atoms::domain::Color4f> c1;
    std::vector<atoms::domain::Color4f> c2;
    t1.reserve(group.transforms1.size());
    t2.reserve(group.transforms2.size());
    c1.reserve(group.colors1.size());
    c2.reserve(group.colors2.size());

    // 1) bond id 기준으로 structure, bond group, 개별 bond visibility를 모두 적용한다.
    for (size_t i = 0; i < group.bondIds.size(); ++i) {
        int32_t structureId = -1;
        if (!getBondStructureId(group.bondIds[i], structureId)) {
            continue;
        }
        if (IsStructureVisible(structureId) &&
            IsBondsVisible(structureId) &&
            IsBondVisibleById(group.bondIds[i])) {
            t1.push_back(group.transforms1[i]);
            t2.push_back(group.transforms2[i]);
            c1.push_back(group.colors1[i]);
            c2.push_back(group.colors2[i]);
        }
    }
    
    // 2) BondRenderer가 있으면 2-color group 구조를 유지한 채 필터링 결과를 전달한다.
    if (m_bondRenderer) {
        atoms::domain::BondGroupInfo filteredGroup = group;
        filteredGroup.transforms1 = std::move(t1);
        filteredGroup.transforms2 = std::move(t2);
        filteredGroup.colors1 = std::move(c1);
        filteredGroup.colors2 = std::move(c2);
        m_bondRenderer->updateBondGroup(bondTypeKey, filteredGroup);
        return;
    }
    // 3) legacy VTKRenderer 경로도 같은 필터링 결과를 사용한다.
    if (m_vtkRenderer) {
        m_vtkRenderer->updateBondGroup(bondTypeKey,
                                       t1,
                                       t2,
                                       c1,
                                       c2);
    }
}

void AtomsTemplate::clearAllBondGroupsVTK() {
    if (m_bondRenderer) {
        m_bondRenderer->clearAllBondGroups();
        return;
    }
    if (m_vtkRenderer) {
        m_vtkRenderer->clearAllBondGroups();
    }
}

/**
 * @brief 지정한 atom id 범위에 대해 bond domain/renderer group을 생성한다.
 *
 * @param[in] atomIds 대상 atom id 목록. 비어 있으면 include flag에 맞는 전체 atom을 대상으로 한다.
 * @param[in] includeOriginal original atom 포함 여부.
 * @param[in] includeSurrounding surrounding atom 포함 여부.
 * @param[in] clearExisting 기존 bond를 먼저 제거할지 여부.
 */
void AtomsTemplate::createBondsForAtoms(
    const std::vector<uint32_t>& atomIds,
    bool includeOriginal, bool includeSurrounding, bool clearExisting
) {
    atoms::domain::createBondsForAtoms(
        this,
        atomIds,
        includeOriginal,
        includeSurrounding,
        clearExisting,
        bondScalingFactor,
        *m_elementDB
    );
}

/**
 * @brief original/surrounding 전체 bond를 full rebuild한다.
 */
void AtomsTemplate::createAllBonds() {
    // Full rebuild path: restart bond serial numbering.
    resetBondIdCounter();
    createBondsForAtoms({}, true, true, true);
}

/**
 * @brief 모든 bond domain group, id visibility override, label actor를 정리한다.
 */
void AtomsTemplate::clearAllBonds() {
    atoms::domain::clearAllBonds(this);
    resetBondIdCounter();
    m_BondVisibilityById.clear();
    m_BondLabelVisibilityById.clear();
    if (m_vtkRenderer) {
        m_vtkRenderer->clearAllBondLabelActors();
    }
}

/**
 * @brief 두 AtomInfo 사이의 bond 생성을 domain layer에 위임한다.
 */
void AtomsTemplate::createBond(
    const atoms::domain::AtomInfo& atom1, 
    const atoms::domain::AtomInfo& atom2, 
    atoms::domain::BondType bondType
) {
    atoms::domain::createBond(this, atom1, atom2, bondType, bondScalingFactor, *m_elementDB);
}

uint32_t AtomsTemplate::generateUniqueBondId() {
    return nextBondId++;
}

void AtomsTemplate::resetBondIdCounter(uint32_t startId) {
    nextBondId = startId;
}

int AtomsTemplate::getTotalBondCount() {
    int totalCount = 0;
    
    for (const auto& [bondTypeKey, group] : bondGroups) {
        totalCount += static_cast<int>(group.transforms1.size());
    }
    
    totalCount += static_cast<int>(createdBonds.size());
    totalCount += static_cast<int>(surroundingBonds.size());
    
    SPDLOG_DEBUG("Total bond count: {} (Groups: {}, Individual: {})", 
                totalCount, 
                totalCount - static_cast<int>(createdBonds.size() + surroundingBonds.size()),
                static_cast<int>(createdBonds.size() + surroundingBonds.size()));
    
    return totalCount;
}

void AtomsTemplate::addBondsToGroups(int atomIndex) {
    atoms::domain::addBondsToGroups(this, atomIndex, bondScalingFactor, *m_elementDB);
}

void AtomsTemplate::updateAllBondGroupThickness() {
    SPDLOG_DEBUG("Updating bond thickness for all groups to {:.1f}", bondThickness);
    atoms::domain::updateAllBondGroupThickness(this, bondThickness);
}

void AtomsTemplate::updateAllBondGroupOpacity() {
    SPDLOG_DEBUG("Updating bond opacity for all groups to {:.1f}", bondOpacity);
    atoms::domain::updateAllBondGroupOpacity(this, bondOpacity);
}

float AtomsTemplate::getBondThickness() const {
    return bondThickness;
}

void AtomsTemplate::setBondThickness(float value) {
    bondThickness = value;
}

float AtomsTemplate::getBondOpacity() const {
    return bondOpacity;
}

void AtomsTemplate::setBondOpacity(float value) {
    bondOpacity = value;
}

float AtomsTemplate::getBondScalingFactor() const {
    return bondScalingFactor;
}

void AtomsTemplate::setBondScalingFactor(float value) {
    bondScalingFactor = value;
}

float AtomsTemplate::getBondToleranceFactor() const {
    return bondToleranceFactor;
}

void AtomsTemplate::setBondToleranceFactor(float value) {
    bondToleranceFactor = value;
}

AtomsTemplate::BondPerfStats AtomsTemplate::getBondPerformanceStats() const {
    BondPerfStats stats;
    stats.lastUpdateTime   = g_performanceStats.lastUpdateTime;
    stats.averageUpdateTime = g_performanceStats.averageUpdateTime;
    stats.updateCount      = g_performanceStats.updateCount;
    return stats;
}

/**
 * @brief atom domain entry와 symbol별 instancing transform을 함께 생성한다.
 *
 * @details renderer 개별 actor를 만들지 않고, atomGroups instancing 데이터에 transform/color를
 * 추가한 뒤 BatchUpdateSystem에 symbol별 update를 예약한다.
 */
void AtomsTemplate::createAtomSphere(
    const char* symbol, 
    // const ImVec4& color, 
    const atoms::domain::Color4f& color, 
    float radius, 
    const float position[3], atoms::domain::AtomType atomType
) {

    std::string symbolStr(symbol);
    
    // 1) symbol group과 기본 visibility state를 보장한다.
    initializeAtomGroup(symbolStr, radius);

    if (m_AtomGroupVisibility.find(symbolStr) == m_AtomGroupVisibility.end()) {
        m_AtomGroupVisibility[symbolStr] = true;
    }

    // 2) instancing transform은 renderer sphere의 기본 반지름 0.5 기준으로 scale한다.
    float adjustedRadius = radius * 0.5f;
    
    vtkSmartPointer<vtkTransform> transform = vtkSmartPointer<vtkTransform>::New();
    transform->Identity();
    transform->Translate(position[0], position[1], position[2]);
    
    float scaleFactor = adjustedRadius / 0.5f;
    transform->Scale(scaleFactor, scaleFactor, scaleFactor);
    
    // 3) surrounding atom은 원본 atom보다 살짝 어둡게 표시한다.
    atoms::domain::Color4f adjustedColor = color;
    if (atomType == atoms::domain::AtomType::SURROUNDING) {
        float colorMultiplier = 200.0f / 255.0f;
        adjustedColor.r *= colorMultiplier;
        adjustedColor.g *= colorMultiplier;
        adjustedColor.b *= colorMultiplier;
    }
    
    // 4) atom id와 original/surrounding container index를 확정한 뒤 group에 추가한다.
    uint32_t atomId = atoms::domain::generateUniqueAtomId();
    
    size_t originalIndex = (atomType == atoms::domain::AtomType::ORIGINAL) ? 
                          createdAtoms.size() : surroundingAtoms.size();
    
    atoms::domain::addAtomToGroup(symbolStr, transform, adjustedColor, atomId, atomType, originalIndex);
    
    // 5) domain AtomInfo를 생성하고 editor 임시값을 현재값과 맞춘다.
    atoms::domain::AtomInfo atomInfo(symbolStr, adjustedColor, radius, position, atomType);
    atomInfo.id = atomId;
    atomInfo.structureId = m_CurrentStructureId;
    atomInfo.isInstanced = true;
    atomInfo.bondRadius = std::max(
        atoms::domain::ElementDatabase::getInstance().getDefaultRadius(symbolStr),
        0.001f);
    
    // 6) 이후 visibility/selection sync가 group transform을 찾을 수 있게 instance index를 저장한다.
    if (atomGroups.find(symbolStr) != atomGroups.end()) {
        atomInfo.instanceIndex = atomGroups[symbolStr].transforms.size() - 1;
    }
    
    atoms::domain::cartesianToFractional(position, atomInfo.fracPosition, cellInfo.invmatrix);
    
    atomInfo.tempSymbol = symbolStr;
    atomInfo.tempPosition[0] = position[0];
    atomInfo.tempPosition[1] = position[1];
    atomInfo.tempPosition[2] = position[2];
    atomInfo.tempFracPosition[0] = atomInfo.fracPosition[0];
    atomInfo.tempFracPosition[1] = atomInfo.fracPosition[1];
    atomInfo.tempFracPosition[2] = atomInfo.fracPosition[2];
    atomInfo.tempRadius = radius;
    atomInfo.modified = false;
    atomInfo.selected = false;
    
    // 7) atom type에 맞는 domain container에 넣고 renderer update를 예약한다.
    if (atomType == atoms::domain::AtomType::ORIGINAL) {
        createdAtoms.push_back(atomInfo);
    } else {
        surroundingAtoms.push_back(atomInfo);
    }
    
    scheduleAtomGroupUpdate(symbolStr);
    
    SPDLOG_DEBUG("Created atom {} with radius {:.3f}, ID {}, type {} (unified system only)", 
                symbolStr, adjustedRadius, atomId, 
                atomType == AtomType::ORIGINAL ? "ORIGINAL" : "SURROUNDING");
}

void AtomsTemplate::clearUnitCell() {
    int32_t structureId = m_CurrentStructureId;
    if (m_vtkRenderer) {
        if (structureId >= 0) {
            m_vtkRenderer->clearUnitCell(structureId);
        } else {
            m_vtkRenderer->clearUnitCell();
        }
    }
    
    if (structureId >= 0) {
        m_UnitCells.erase(structureId);
    } else {
        m_UnitCells.clear();
    }
    
    cellEdgeActors.clear();  // 기존 유지
    atoms::domain::setCellVisible(false);
    cellInfo.hasCell = false;
}

void AtomsTemplate::createUnitCell(const float matrix[3][3]) {
    atoms::domain::setCellMatrix(matrix);

    int32_t structureId = m_CurrentStructureId;
    if (structureId >= 0) {
        auto& entry = m_UnitCells[structureId];
        entry.hasCell = true;
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                entry.matrix[i][j] = matrix[i][j];
            }
        }
        if (m_vtkRenderer) {
            m_vtkRenderer->createUnitCell(structureId, matrix);
            bool effectiveVisible = entry.visible && IsStructureVisible(structureId);
            m_vtkRenderer->setUnitCellVisible(structureId, effectiveVisible);
        }
    } else {
        if (m_vtkRenderer) {
            m_vtkRenderer->createUnitCell(matrix);
        }
    }
    
    atoms::domain::setCellVisible(true);
    cellInfo.hasCell = true;
}

void AtomsTemplate::createSurroundingAtoms() {
    if (m_surroundingAtomManager) {
        m_surroundingAtomManager->createSurroundingAtoms();
    }
}

/**
 * @brief surrounding atom과 관련 bond를 manager에 위임해 숨긴다.
 */
void AtomsTemplate::hideSurroundingAtoms() {
    if (m_surroundingAtomManager) {
        m_surroundingAtomManager->hideSurroundingAtoms();
    }
}

/**
 * @brief AtomEditorUI의 atom 변경분을 domain에 적용하고 renderer/bond를 batch로 갱신한다.
 */
void AtomsTemplate::applyAtomChanges() {
    SPDLOG_INFO("Applying atom changes (bond rebuild only for symbol/position changes)...");
    
    // 전체 atom/bond 재구성 가능성이 있으므로 batch scope 안에서 처리한다.
    BatchGuard guard = createBatchGuard();
    
    try {
        atoms::domain::applyAtomChanges(this, bondScalingFactor, *m_elementDB);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error during applyAtomChanges: {}", e.what());
        
        // domain 적용이 중간에 실패하면 반쯤 적용된 atom/bond container를 비운다.
        createdAtoms.clear();
        createdBonds.clear();
        
        throw;
    }
    
    SPDLOG_INFO("Successfully applied atom changes");
}

void AtomsTemplate::applyCellChanges() {
    SPDLOG_INFO("Cell matrix edit mode ended - applying changes with batch system");
    
    // cell 변경은 atom 위치와 bond geometry에 영향을 주므로 batch scope 안에서 적용한다.
    BatchGuard guard = createBatchGuard();
    
    try {
        atoms::domain::applyCellChanges(this);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error applying cell matrix changes: {}", e.what());
    }
}

/**
 * @brief BatchUpdateSystem이 전달한 renderer update 성능 통계를 기록한다.
 *
 * @param[in] duration batch 실행 시간(ms).
 * @param[in] atomGroupCount 처리된 atom group 수.
 * @param[in] bondGroupCount 처리된 bond group 수.
 */
void AtomsTemplate::updatePerformanceStatsInternal(float duration, 
                                                   size_t atomGroupCount, 
                                                   size_t bondGroupCount) {
    g_performanceStats.lastUpdateTime = duration;
    g_performanceStats.updateCount++;
    
    // 1) 최근 값에 더 무게를 둔 이동 평균을 유지한다.
    if (g_performanceStats.updateCount == 1) {
        g_performanceStats.averageUpdateTime = duration;
    } else {
        float alpha = 0.1f;
        g_performanceStats.averageUpdateTime = 
            alpha * duration + (1.0f - alpha) * g_performanceStats.averageUpdateTime;
    }
    
    // 2) renderer update가 UI frame budget을 크게 넘으면 warning을 남긴다.
    if (duration > 100.0f) {
        SPDLOG_WARN("Batch update took {:.2f} ms - consider optimization", duration);
    }
    
    // 3) UI/debug 표시용 aggregate count를 갱신한다.
    g_performanceStats.totalAtoms = static_cast<int>(createdAtoms.size() + surroundingAtoms.size());
    g_performanceStats.totalGroups = static_cast<int>(atomGroupCount + bondGroupCount);
    g_performanceStats.totalBonds = getTotalBondCount();
    
    // 4) 중간 지연도 debug log에 남겨 batch 대상 규모를 확인할 수 있게 한다.
    if (duration > 50.0f) {
        SPDLOG_DEBUG("Performance details - Duration: {:.2f}ms, Atoms: {}, Groups: {}, Bonds: {}", 
                    duration, g_performanceStats.totalAtoms, 
                    g_performanceStats.totalGroups, g_performanceStats.totalBonds);
    }
}

/**
 * @brief legacy 호출 경로에서 pending group 수를 조회해 성능 통계를 갱신한다.
 *
 * @param[in] duration batch 실행 시간(ms).
 */
void AtomsTemplate::updatePerformanceStats(float duration) {
    // 1) BatchUpdateSystem에서 현재 대기 중인 group 수를 조회한다.
    size_t atomGroupCount = 0;
    size_t bondGroupCount = 0;
    
    if (m_batchSystem) {
        atomGroupCount = m_batchSystem->getPendingAtomGroupCount();
        bondGroupCount = m_batchSystem->getPendingBondGroupCount();
    }
    
    // 2) 실제 통계 계산은 공통 helper에 위임한다.
    updatePerformanceStatsInternal(duration, atomGroupCount, bondGroupCount);
}

const atoms::domain::AtomInfo* AtomsTemplate::findAtomById(uint32_t atomId) const {
    if (atomId == 0) {
        return nullptr;
    }
    for (const auto& atom : createdAtoms) {
        if (atom.id == atomId) {
            return &atom;
        }
    }
    for (const auto& atom : surroundingAtoms) {
        if (atom.id == atomId) {
            return &atom;
        }
    }
    return nullptr;
}

bool AtomsTemplate::resolvePickedAtom(
    vtkActor* actor,
    const double pickPos[3],
    uint32_t& atomId,
    int32_t& structureId,
    std::array<double, 3>& atomPosition) const {
    atomId = 0;
    structureId = -1;
    atomPosition = { 0.0, 0.0, 0.0 };

    if (!actor) {
        return false;
    }

    // 1) picked actor가 어떤 symbol의 instancing group인지 찾는다.
    const std::string symbol = GetSymbolByActor(actor);
    if (symbol.empty()) {
        return false;
    }

    auto it = atomGroups.find(symbol);
    if (it == atomGroups.end()) {
        return false;
    }

    const auto& groupInfo = it->second;
    float minDist = std::numeric_limits<float>::max();
    size_t nearestIndex = SIZE_MAX;

    // 2) picker가 준 world position에 가장 가까운 group transform을 atom 후보로 선택한다.
    for (size_t i = 0; i < groupInfo.transforms.size(); ++i) {
        if (!groupInfo.transforms[i]) {
            continue;
        }
        double* pos = groupInfo.transforms[i]->GetPosition();
        const float dx = static_cast<float>(pickPos[0] - pos[0]);
        const float dy = static_cast<float>(pickPos[1] - pos[1]);
        const float dz = static_cast<float>(pickPos[2] - pos[2]);
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (dist < minDist) {
            minDist = dist;
            nearestIndex = i;
            atomPosition = { pos[0], pos[1], pos[2] };
        }
    }

    if (nearestIndex == SIZE_MAX || nearestIndex >= groupInfo.atomIds.size()) {
        return false;
    }

    // 3) transform index를 atom id로 되돌리고 domain AtomInfo에서 structure id를 확정한다.
    atomId = groupInfo.atomIds[nearestIndex];
    if (atomId == 0) {
        return false;
    }

    const atoms::domain::AtomInfo* atomInfo = findAtomById(atomId);
    if (!atomInfo) {
        return false;
    }

    structureId = atomInfo->structureId;
    return true;
}

std::string AtomsTemplate::GetSymbolByActor(vtkActor* actor) const {
    if (!actor || !m_vtkRenderer) {
        return "";
    }
    
    // VTKRenderer의 atomGroups에서 검색
    for (const auto& [symbol, group] : m_vtkRenderer->getAtomGroups()) {
        if (group.actor.Get() == actor) {
            return symbol;
        }
    }
    
    return "";
}

void AtomsTemplate::UpdateHoveredAtomByPicker(vtkActor* actor, double pickPos[3]) {
    m_HoveredAtom.isHovered = false;
    m_HoveredAtom.displayLabel.clear();
    
    if (!actor) return;
    
    // 1) actor에서 symbol group을 찾고 해당 group의 transform 배열을 읽는다.
    std::string symbol = GetSymbolByActor(actor);
    if (symbol.empty()) return;
    
    auto it = atomGroups.find(symbol);
    if (it == atomGroups.end()) return;
    
    const auto& groupInfo = it->second;
    
    // 2) pick position에 가장 가까운 transform을 찾아 tooltip world 좌표로 저장한다.
    float minDist = std::numeric_limits<float>::max();
    size_t nearestIndex = SIZE_MAX;
    
    for (size_t i = 0; i < groupInfo.transforms.size(); ++i) {
        if (!groupInfo.transforms[i]) continue;
        
        double* pos = groupInfo.transforms[i]->GetPosition();
        float dx = static_cast<float>(pickPos[0] - pos[0]);
        float dy = static_cast<float>(pickPos[1] - pos[1]);
        float dz = static_cast<float>(pickPos[2] - pos[2]);
        float dist = std::sqrt(dx*dx + dy*dy + dz*dz);
        
        if (dist < minDist) {
            minDist = dist;
            nearestIndex = i;
            m_HoveredAtom.isHovered = true;
            m_HoveredAtom.symbol = symbol;
            m_HoveredAtom.x = static_cast<float>(pos[0]);
            m_HoveredAtom.y = static_cast<float>(pos[1]);
            m_HoveredAtom.z = static_cast<float>(pos[2]);
        }
    }

    if (!m_HoveredAtom.isHovered) {
        return;
    }

    m_HoveredAtom.displayLabel = symbol;

    // 3) original atom은 serial number, surrounding atom은 원본 atom serial number를 표시한다.
    if (nearestIndex >= groupInfo.atomTypes.size() ||
        nearestIndex >= groupInfo.originalIndices.size()) {
        return;
    }

    std::unordered_map<uint32_t, size_t> originalSerialByAtomId;
    originalSerialByAtomId.reserve(createdAtoms.size());
    for (size_t atomIndex = 0; atomIndex < createdAtoms.size(); ++atomIndex) {
        const auto& atom = createdAtoms[atomIndex];
        if (atom.id != 0) {
            originalSerialByAtomId[atom.id] = atomIndex + 1;
        }
    }

    const auto atomType = groupInfo.atomTypes[nearestIndex];
    const size_t originalIndex = groupInfo.originalIndices[nearestIndex];

    if (atomType == atoms::domain::AtomType::ORIGINAL) {
        if (originalIndex < createdAtoms.size()) {
            m_HoveredAtom.displayLabel = symbol + "#" + std::to_string(originalIndex + 1);
            return;
        }

        if (nearestIndex < groupInfo.atomIds.size()) {
            const uint32_t atomId = groupInfo.atomIds[nearestIndex];
            auto itSerial = originalSerialByAtomId.find(atomId);
            if (itSerial != originalSerialByAtomId.end()) {
                m_HoveredAtom.displayLabel = symbol + "#" + std::to_string(itSerial->second);
            } else {
                m_HoveredAtom.displayLabel = symbol + "#?";
            }
        } else {
            m_HoveredAtom.displayLabel = symbol + "#?";
        }
        return;
    }

    uint32_t sourceOriginalAtomId = 0;
    if (originalIndex < surroundingAtoms.size()) {
        sourceOriginalAtomId = surroundingAtoms[originalIndex].originalAtomId;
    }

    if (sourceOriginalAtomId == 0 && nearestIndex < groupInfo.atomIds.size()) {
        const uint32_t hoveredAtomId = groupInfo.atomIds[nearestIndex];
        for (const auto& atom : surroundingAtoms) {
            if (atom.id == hoveredAtomId) {
                sourceOriginalAtomId = atom.originalAtomId;
                break;
            }
        }
    }

    auto itSerial = originalSerialByAtomId.find(sourceOriginalAtomId);
    if (itSerial != originalSerialByAtomId.end()) {
        m_HoveredAtom.displayLabel = symbol + "(#" + std::to_string(itSerial->second) + ")";
    } else {
        m_HoveredAtom.displayLabel = symbol + "(#?)";
    }
    
    //if (m_HoveredAtom.isHovered) {
    //    SPDLOG_INFO("Hovered atom: {} ({:.4f}, {:.4f}, {:.4f})", 
    //        m_HoveredAtom.symbol, m_HoveredAtom.x, m_HoveredAtom.y, m_HoveredAtom.z);
    //}
}

void AtomsTemplate::ClearHover() {
    m_HoveredAtom.isHovered = false;
    m_HoveredAtom.displayLabel.clear();
}

void AtomsTemplate::RenderAtomTooltip(float mouseX, float mouseY)
{
    // Node Info 설정이 꺼져 있거나 hover 대상이 없으면 tooltip을 그리지 않는다.
    if (!m_NodeInfoEnabled)
        return;

    if (!m_HoveredAtom.isHovered)
        return;

    ImGui::SetNextWindowPos(
        ImVec2(mouseX + 10.0f, mouseY - 30.0f),
        ImGuiCond_Always
    );

    ImGui::Begin(
        "##AtomHoverTooltip",
        nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoNav |
        ImGuiWindowFlags_NoInputs
    );

    ImGui::SetWindowFontScale(1.2f);

    ImGui::Text(
        "%s (%.4f, %.4f, %.4f)",
        m_HoveredAtom.displayLabel.empty() ? m_HoveredAtom.symbol.c_str() : m_HoveredAtom.displayLabel.c_str(),
        m_HoveredAtom.x,
        m_HoveredAtom.y,
        m_HoveredAtom.z
    );

    ImGui::End();
}

void AtomsTemplate::SelectAtomByPicker(vtkActor* actor, double pickPos[3]) {
    // 1) picked actor/position을 실제 atom id로 변환한다.
    uint32_t atomId = 0;
    int32_t structureId = -1;
    std::array<double, 3> atomPosition {};
    if (!resolvePickedAtom(actor, pickPos, atomId, structureId, atomPosition)) {
        return;
    }

    const atoms::domain::AtomInfo* pickedAtom = findAtomById(atomId);
    if (!pickedAtom) {
        return;
    }

    // 2) surrounding atom을 클릭한 경우에도 원본 created atom을 selection 대상으로 삼는다.
    const uint32_t targetOriginalAtomId =
        (pickedAtom->atomType == atoms::domain::AtomType::SURROUNDING)
            ? pickedAtom->originalAtomId
            : pickedAtom->id;
    if (targetOriginalAtomId == 0) {
        return;
    }

    ClearSelection();

    // 3) 단일 선택 방식이므로 기존 selection을 비우고 대상 atom만 toggle한다.
    atoms::domain::AtomInfo* toggledAtom = nullptr;
    for (auto& atom : createdAtoms) {
        if (atom.id != targetOriginalAtomId) {
            continue;
        }
        atom.selected = !atom.selected;
        toggledAtom = &atom;
        break;
    }

    if (!toggledAtom) {
        return;
    }

    if (toggledAtom->selected) {
        m_SelectedAtom.isSelected = true;
        m_SelectedAtom.symbol = toggledAtom->symbol;
        m_SelectedAtom.x = toggledAtom->position[0];
        m_SelectedAtom.y = toggledAtom->position[1];
        m_SelectedAtom.z = toggledAtom->position[2];
    } else {
        m_SelectedAtom.isSelected = false;
        m_SelectedAtom.symbol.clear();
    }
    m_SelectedActor = nullptr;

    // 4) domain selected flag와 wireframe shell actor를 동기화한다.
    syncCreatedAtomSelectionVisuals();
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::SelectSameElementAtomsByPicker(vtkActor* actor, double pickPos[3]) {
    // 1) 기준 atom을 해석하고 같은 symbol의 visible created atom만 selection 대상으로 삼는다.
    uint32_t atomId = 0;
    int32_t structureId = -1;
    std::array<double, 3> atomPosition {};
    if (!resolvePickedAtom(actor, pickPos, atomId, structureId, atomPosition)) {
        return;
    }
    (void)structureId;
    (void)atomPosition;

    const atoms::domain::AtomInfo* pickedAtom = findAtomById(atomId);
    if (!pickedAtom) {
        return;
    }

    ClearSelection();

    // 2) structure/atom visibility filter를 통과한 같은 원소 atom을 모두 선택한다.
    bool anySelected = false;
    for (auto& atom : createdAtoms) {
        if (atom.id == 0 || atom.structureId < 0) {
            continue;
        }
        if (atom.symbol != pickedAtom->symbol) {
            continue;
        }
        if (!IsStructureVisible(atom.structureId) || !IsAtomVisibleById(atom.id)) {
            continue;
        }
        atom.selected = true;
        anySelected = true;
    }

    // 3) selection summary는 클릭한 atom의 original atom 위치로 표시한다.
    const uint32_t selectedOriginalAtomId =
        (pickedAtom->atomType == atoms::domain::AtomType::SURROUNDING)
            ? pickedAtom->originalAtomId
            : pickedAtom->id;
    const atoms::domain::AtomInfo* selectedAtom = findAtomById(selectedOriginalAtomId);
    if (anySelected && selectedAtom) {
        m_SelectedAtom.isSelected = true;
        m_SelectedAtom.symbol = selectedAtom->symbol;
        m_SelectedAtom.x = selectedAtom->position[0];
        m_SelectedAtom.y = selectedAtom->position[1];
        m_SelectedAtom.z = selectedAtom->position[2];
    } else {
        m_SelectedAtom.isSelected = false;
        m_SelectedAtom.symbol.clear();
    }
    m_SelectedActor = nullptr;

    // 4) domain selected flag와 selection shell actor를 동기화한다.
    syncCreatedAtomSelectionVisuals();
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::ClearCreatedAtomSelection() {
    bool changed = false;
    for (auto& atom : createdAtoms) {
        if (!atom.selected) {
            continue;
        }
        atom.selected = false;
        changed = true;
    }

    ClearSelection();
    if (changed || !m_CreatedAtomSelectionVisuals.empty()) {
        syncCreatedAtomSelectionVisuals();
        VtkViewer::Instance().RequestRender();
    }
}

void AtomsTemplate::SyncCreatedAtomSelectionVisualsFromState() {
    syncCreatedAtomSelectionVisuals();
    VtkViewer::Instance().RequestRender();
}

bool AtomsTemplate::isCenterMeasurementMode() const {
    return m_MeasurementMode == MeasurementMode::GeometricCenter ||
        m_MeasurementMode == MeasurementMode::CenterOfMass;
}

bool AtomsTemplate::IsMeasurementDragSelectionEnabled() const {
    switch (m_MeasurementMode) {
        case MeasurementMode::Distance:
        case MeasurementMode::Angle:
        case MeasurementMode::Dihedral:
            return false;
        case MeasurementMode::GeometricCenter:
        case MeasurementMode::CenterOfMass:
            return true;
        case MeasurementMode::None:
        default:
            return false;
    }
}

void AtomsTemplate::ClearSelection() {
    if (m_SelectedActor) {
        m_SelectedActor->GetProperty()->SetEdgeVisibility(false);
        m_SelectedActor = nullptr;
    }
    m_SelectedAtom.isSelected = false;
    m_SelectedAtom.symbol = "";
}

void AtomsTemplate::EnterMeasurementMode(MeasurementMode mode) {
    if (mode == MeasurementMode::None) {
        ExitMeasurementMode();
        return;
    }
    if (m_MeasurementMode == mode) {
        m_MeasurementPickedAtomIds.clear();
        clearMeasurementPickVisuals();
        ClearSelection();
        VtkViewer::Instance().RequestRender();
        return;
    }

    m_MeasurementMode = mode;
    m_MeasurementPickedAtomIds.clear();
    clearMeasurementPickVisuals();
    syncCreatedAtomSelectionVisuals();
    ClearSelection();
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::ExitMeasurementMode() {
    if (m_MeasurementMode == MeasurementMode::None && m_MeasurementPickedAtomIds.empty()) {
        return;
    }
    m_MeasurementMode = MeasurementMode::None;
    m_MeasurementPickedAtomIds.clear();
    clearMeasurementPickVisuals();
    syncCreatedAtomSelectionVisuals();
    ClearSelection();
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::HandleMeasurementEmptyClick() {
    if (!m_MeasurementPickedAtomIds.empty()) {
        m_MeasurementPickedAtomIds.clear();
        clearMeasurementPickVisuals();
        VtkViewer::Instance().RequestRender();
    }
}

void AtomsTemplate::HandleDragSelectionInScreenRect(
    int x0,
    int y0,
    int x1,
    int y1,
    class vtkRenderer* renderer,
    int viewportHeight,
    bool additive) {
    if (!renderer || viewportHeight <= 0) {
        return;
    }

    // 1) fixed pick count mode(distance/angle/dihedral)는 drag selection을 허용하지 않는다.
    const bool measurementModeActive = IsMeasurementModeActive();
    if (measurementModeActive && !IsMeasurementDragSelectionEnabled()) {
        return;
    }

    // 2) screen rectangle 안의 visible atom id를 수집한다.
    const std::vector<uint32_t> atomIds = collectAtomIdsInScreenRect(
        x0,
        y0,
        x1,
        y1,
        renderer,
        viewportHeight,
        measurementModeActive);

    // 3) measurement mode와 일반 selection mode의 적용 규칙을 분리한다.
    if (measurementModeActive) {
        applyDragSelectionToMeasurement(atomIds, additive);
    } else {
        applyDragSelectionToCreatedAtoms(atomIds, additive);
    }
}

std::vector<uint32_t> AtomsTemplate::collectAtomIdsInScreenRect(
    int x0,
    int y0,
    int x1,
    int y1,
    class vtkRenderer* renderer,
    int viewportHeight,
    bool includeSurrounding) const {
    std::vector<uint32_t> atomIds;
    if (!renderer || viewportHeight <= 0) {
        return atomIds;
    }

    const int minX = std::min(x0, x1);
    const int maxX = std::max(x0, x1);
    const int minY = std::min(y0, y1);
    const int maxY = std::max(y0, y1);
    if (maxX < minX || maxY < minY) {
        return atomIds;
    }

    // 1) 같은 atom이 여러 경로로 들어오지 않도록 id set으로 중복을 제거한다.
    std::unordered_set<uint32_t> uniqueAtomIds;
    uniqueAtomIds.reserve(createdAtoms.size() + surroundingAtoms.size());

    auto appendIfInsideRect = [&](const atoms::domain::AtomInfo& atom) {
        if (atom.id == 0 || atom.structureId < 0) {
            return;
        }
        if (!includeSurrounding && atom.atomType != atoms::domain::AtomType::ORIGINAL) {
            return;
        }
        if (!IsStructureVisible(atom.structureId) || !IsAtomVisibleById(atom.id)) {
            return;
        }

        // 2) world 좌표를 display 좌표로 투영한 뒤 viewport 좌표계로 변환한다.
        renderer->SetWorldPoint(
            static_cast<double>(atom.position[0]),
            static_cast<double>(atom.position[1]),
            static_cast<double>(atom.position[2]),
            1.0);
        renderer->WorldToDisplay();
        const double* display = renderer->GetDisplayPoint();
        if (!display) {
            return;
        }
        if (!std::isfinite(display[0]) || !std::isfinite(display[1]) || !std::isfinite(display[2])) {
            return;
        }
        if (display[2] < 0.0 || display[2] > 1.0) {
            return;
        }

        const double screenX = display[0];
        const double screenY = static_cast<double>(viewportHeight) - display[1];
        if (screenX < static_cast<double>(minX) ||
            screenX > static_cast<double>(maxX) ||
            screenY < static_cast<double>(minY) ||
            screenY > static_cast<double>(maxY)) {
            return;
        }

        if (uniqueAtomIds.insert(atom.id).second) {
            atomIds.push_back(atom.id);
        }
    };

    // 3) 일반 selection은 original atom만, center measurement drag는 surrounding atom까지 포함할 수 있다.
    for (const auto& atom : createdAtoms) {
        appendIfInsideRect(atom);
    }
    if (includeSurrounding) {
        for (const auto& atom : surroundingAtoms) {
            appendIfInsideRect(atom);
        }
    }

    return atomIds;
}

void AtomsTemplate::applyDragSelectionToMeasurement(const std::vector<uint32_t>& atomIds, bool additive) {
    if (!IsMeasurementModeActive()) {
        return;
    }

    const bool centerMode = isCenterMeasurementMode();
    const size_t targetPickCount = measurementTargetPickCount();
    if (!centerMode && targetPickCount == 0) {
        return;
    }

    // 1) additive가 아니면 기존 pick set을 대체한다. fixed count mode는 새 drag 시작 시 목록을 비운다.
    if (!additive) {
        m_MeasurementPickedAtomIds.clear();
    }
    if (!centerMode && m_MeasurementPickedAtomIds.size() >= targetPickCount && !atomIds.empty()) {
        m_MeasurementPickedAtomIds.clear();
    }

    // 2) 같은 structure의 atom만 pick 목록에 누적한다.
    for (uint32_t atomId : atomIds) {
        if (atomId == 0) {
            continue;
        }
        if (std::find(
                m_MeasurementPickedAtomIds.begin(),
                m_MeasurementPickedAtomIds.end(),
                atomId) != m_MeasurementPickedAtomIds.end()) {
            continue;
        }

        const atoms::domain::AtomInfo* atom = findAtomById(atomId);
        if (!atom || atom->structureId < 0) {
            continue;
        }

        if (m_MeasurementPickedAtomIds.empty()) {
            m_MeasurementPickedAtomIds.push_back(atomId);
        } else {
            const atoms::domain::AtomInfo* firstAtom = findAtomById(m_MeasurementPickedAtomIds.front());
            if (!firstAtom || firstAtom->structureId != atom->structureId) {
                m_MeasurementPickedAtomIds.clear();
                m_MeasurementPickedAtomIds.push_back(atomId);
            } else if (centerMode || m_MeasurementPickedAtomIds.size() < targetPickCount) {
                m_MeasurementPickedAtomIds.push_back(atomId);
            }
        }

        if (!centerMode && m_MeasurementPickedAtomIds.size() >= targetPickCount) {
            break;
        }
    }

    // 3) pick visual을 갱신하고 fixed count가 채워지면 measurement를 즉시 생성한다.
    syncMeasurementPickVisuals();
    if (!centerMode && m_MeasurementPickedAtomIds.size() == targetPickCount) {
        createMeasurementFromPickedAtoms();
    }
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::applyDragSelectionToCreatedAtoms(const std::vector<uint32_t>& atomIds, bool additive) {
    if (IsMeasurementModeActive()) {
        return;
    }

    std::unordered_set<uint32_t> selectedIds;
    selectedIds.reserve(atomIds.size());
    for (uint32_t atomId : atomIds) {
        if (atomId != 0) {
            selectedIds.insert(atomId);
        }
    }

    bool changed = false;
    for (auto& atom : createdAtoms) {
        const bool shouldSelect = additive
            ? (atom.selected || selectedIds.find(atom.id) != selectedIds.end())
            : (selectedIds.find(atom.id) != selectedIds.end());
        if (atom.selected != shouldSelect) {
            atom.selected = shouldSelect;
            changed = true;
        }
    }

    if (changed) {
        syncCreatedAtomSelectionVisuals();
        VtkViewer::Instance().RequestRender();
    }
}

void AtomsTemplate::clearCreatedAtomSelectionVisuals() {
    for (auto& visual : m_CreatedAtomSelectionVisuals) {
        if (visual.shellActor) {
            VtkViewer::Instance().RemoveActor(visual.shellActor);
            visual.shellActor = nullptr;
        }
    }
    m_CreatedAtomSelectionVisuals.clear();
}

void AtomsTemplate::syncCreatedAtomSelectionVisuals() {
    // 1) 기존 shell actor를 모두 제거하고 domain selected flag에서 다시 만든다.
    clearCreatedAtomSelectionVisuals();
    if (IsMeasurementModeActive()) {
        return;
    }

    // 2) visible created atom selection만 Viewer에 표시한다.
    for (const auto& atom : createdAtoms) {
        if (!atom.selected || atom.id == 0 || atom.structureId < 0) {
            continue;
        }
        if (!IsStructureVisible(atom.structureId) || !IsAtomVisibleById(atom.id)) {
            continue;
        }

        CreatedAtomSelectionVisual visual;
        visual.atomId = atom.id;
        visual.shellActor = createCreatedAtomSelectionShellActor(atom);
        if (visual.shellActor) {
            VtkViewer::Instance().AddActor(visual.shellActor, false);
        }
        m_CreatedAtomSelectionVisuals.push_back(std::move(visual));
    }
}

void AtomsTemplate::clearMeasurementPickVisuals() {
    for (auto& visual : m_MeasurementPickVisuals) {
        if (visual.shellActor) {
            VtkViewer::Instance().RemoveActor(visual.shellActor);
            visual.shellActor = nullptr;
        }
        if (visual.orderTextActor) {
            VtkViewer::Instance().RemoveActor2D(visual.orderTextActor);
            visual.orderTextActor = nullptr;
        }
    }
    m_MeasurementPickVisuals.clear();
}

void AtomsTemplate::syncMeasurementPickVisuals() {
    // 1) pending pick visual actor를 모두 제거하고 현재 pick 목록 기준으로 재생성한다.
    clearMeasurementPickVisuals();
    if (!IsMeasurementModeActive()) {
        return;
    }

    const bool centerMode = isCenterMeasurementMode();
    std::vector<uint32_t> validPickedAtomIds;
    validPickedAtomIds.reserve(m_MeasurementPickedAtomIds.size());

    // 2) 삭제된 atom id는 버리고, visible pick만 shell/order actor로 표시한다.
    for (size_t index = 0; index < m_MeasurementPickedAtomIds.size(); ++index) {
        const uint32_t atomId = m_MeasurementPickedAtomIds[index];
        const atoms::domain::AtomInfo* atom = findAtomById(atomId);
        if (!atom || atom->structureId < 0) {
            continue;
        }
        validPickedAtomIds.push_back(atomId);

        MeasurementPickVisual visual;
        visual.atomId = atomId;
        visual.order = index + 1;
        visual.shellActor = createMeasurementPickShellActor(*atom, visual.order);
        if (!centerMode) {
            visual.orderTextActor = createMeasurementOrderTextActor(*atom, visual.order);
        }

        const bool visible = !m_MeasurementVisibilitySuppressedByBZ &&
            IsStructureVisible(atom->structureId) &&
            IsAtomVisibleById(atomId);
        if (visual.shellActor) {
            visual.shellActor->SetVisibility(visible ? 1 : 0);
            VtkViewer::Instance().AddActor(visual.shellActor, false);
        }
        if (visual.orderTextActor) {
            visual.orderTextActor->SetVisibility(visible ? 1 : 0);
            VtkViewer::Instance().AddActor2D(visual.orderTextActor, false);
        }
        m_MeasurementPickVisuals.push_back(std::move(visual));
    }
    m_MeasurementPickedAtomIds = std::move(validPickedAtomIds);
}

size_t AtomsTemplate::measurementTargetPickCount() const {
    switch (m_MeasurementMode) {
    case MeasurementMode::Distance:
        return 2;
    case MeasurementMode::Angle:
        return 3;
    case MeasurementMode::Dihedral:
        return 4;
    case MeasurementMode::GeometricCenter:
    case MeasurementMode::CenterOfMass:
        return 0;
    default:
        return 0;
    }
}

void AtomsTemplate::createMeasurementFromPickedAtoms() {
    switch (m_MeasurementMode) {
    case MeasurementMode::Distance:
        if (m_MeasurementPickedAtomIds.size() == 2) {
            createDistanceMeasurement(m_MeasurementPickedAtomIds[0], m_MeasurementPickedAtomIds[1]);
        }
        break;
    case MeasurementMode::Angle:
        if (m_MeasurementPickedAtomIds.size() == 3) {
            createAngleMeasurement(
                m_MeasurementPickedAtomIds[0],
                m_MeasurementPickedAtomIds[1],
                m_MeasurementPickedAtomIds[2]);
        }
        break;
    case MeasurementMode::Dihedral:
        if (m_MeasurementPickedAtomIds.size() == 4) {
            createDihedralMeasurement(
                m_MeasurementPickedAtomIds[0],
                m_MeasurementPickedAtomIds[1],
                m_MeasurementPickedAtomIds[2],
                m_MeasurementPickedAtomIds[3]);
        }
        break;
    case MeasurementMode::GeometricCenter:
    case MeasurementMode::CenterOfMass:
        commitCenterMeasurementFromPickedAtoms();
        break;
    default:
        break;
    }
}

void AtomsTemplate::HandleMeasurementClickByPicker(vtkActor* actor, double pickPos[3]) {
    if (!IsMeasurementModeActive()) {
        return;
    }

    const bool centerMode = isCenterMeasurementMode();
    const size_t targetPickCount = measurementTargetPickCount();
    if (!centerMode && targetPickCount == 0) {
        return;
    }

    // 1) click 위치에서 atom id와 structure id를 해석한다. 빈 공간 클릭은 pending pick을 취소한다.
    uint32_t atomId = 0;
    int32_t structureId = -1;
    std::array<double, 3> atomPosition {};
    if (!resolvePickedAtom(actor, pickPos, atomId, structureId, atomPosition)) {
        HandleMeasurementEmptyClick();
        return;
    }
    (void)atomPosition;
    if (structureId < 0) {
        return;
    }

    // 2) fixed count mode에서 이미 완료된 pick 목록이 있으면 새 measurement 입력으로 다시 시작한다.
    if (!centerMode && m_MeasurementPickedAtomIds.size() >= targetPickCount) {
        m_MeasurementPickedAtomIds.clear();
    }

    // 3) 첫 pick은 기준 structure를 정한다.
    if (m_MeasurementPickedAtomIds.empty()) {
        m_MeasurementPickedAtomIds.push_back(atomId);
        syncMeasurementPickVisuals();
        VtkViewer::Instance().RequestRender();
        return;
    }

    // 4) 같은 atom 중복 click은 목록을 유지하고 visual만 재동기화한다.
    if (std::find(
            m_MeasurementPickedAtomIds.begin(),
            m_MeasurementPickedAtomIds.end(),
            atomId) != m_MeasurementPickedAtomIds.end()) {
        syncMeasurementPickVisuals();
        VtkViewer::Instance().RequestRender();
        return;
    }

    // 5) structure가 바뀌면 새 structure의 첫 pick으로 재시작한다.
    const atoms::domain::AtomInfo* firstAtom = findAtomById(m_MeasurementPickedAtomIds.front());
    if (!firstAtom || firstAtom->structureId != structureId) {
        m_MeasurementPickedAtomIds.clear();
        m_MeasurementPickedAtomIds.push_back(atomId);
        syncMeasurementPickVisuals();
        VtkViewer::Instance().RequestRender();
        return;
    }

    if (!centerMode && m_MeasurementPickedAtomIds.size() >= targetPickCount) {
        m_MeasurementPickedAtomIds.clear();
        m_MeasurementPickedAtomIds.push_back(atomId);
        syncMeasurementPickVisuals();
        VtkViewer::Instance().RequestRender();
        return;
    }

    // 6) pick이 완성되면 mode별 measurement 생성 함수로 넘긴다.
    m_MeasurementPickedAtomIds.push_back(atomId);
    syncMeasurementPickVisuals();
    if (!centerMode && m_MeasurementPickedAtomIds.size() == targetPickCount) {
        createMeasurementFromPickedAtoms();
    }
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::RenderMeasurementModeOverlay() {
    if (!IsMeasurementModeActive()) {
        return;
    }

    // 1) 현재 measurement mode에 맞는 overlay title을 정한다.
    const char* modeLabel = "Measurement Mode";
    const bool centerMode = isCenterMeasurementMode();
    if (m_MeasurementMode == MeasurementMode::Distance) {
        modeLabel = "Distance Mode";
    } else if (m_MeasurementMode == MeasurementMode::Angle) {
        modeLabel = "Angle Mode";
    } else if (m_MeasurementMode == MeasurementMode::Dihedral) {
        modeLabel = "Dihedral Mode";
    } else if (m_MeasurementMode == MeasurementMode::GeometricCenter) {
        modeLabel = "Geometric Center Mode";
    } else if (m_MeasurementMode == MeasurementMode::CenterOfMass) {
        modeLabel = "Center of Mass Mode";
    }

    // 2) Viewer toolbar 아래에 auto-size child panel을 배치한다.
    const ImVec2 contentMin = ImGui::GetWindowContentRegionMin();
    const float overlayX = contentMin.x + 12.0f * App::UiScale();
    const float toolbarTopPadding = 5.0f * static_cast<float>(App::DevicePixelRatio());
    const float toolbarReservedHeight = 56.0f * App::UiScale();
    const float overlayY = contentMin.y + toolbarTopPadding + toolbarReservedHeight;
    ImGui::SetCursorPos(ImVec2(overlayX, overlayY));
    const ImVec2 overlayPadding(12.0f * App::UiScale(), 10.0f * App::UiScale());
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, overlayPadding);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.35f));
    const ImGuiChildFlags overlayChildFlags =
        ImGuiChildFlags_AutoResizeX |
        ImGuiChildFlags_AutoResizeY |
        ImGuiChildFlags_AlwaysUseWindowPadding;
    if (ImGui::BeginChild(
            "##MeasurementModeOverlay",
            ImVec2(0.0f, 0.0f),
            overlayChildFlags,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(modeLabel);
        ImGui::SameLine();
        if (ImGui::Button("Exit")) {
            ExitMeasurementMode();
        }

        if (centerMode) {
            const size_t pickedCount = m_MeasurementPickedAtomIds.size();
            const bool canApply = pickedCount >= 2;

            // 3) center 계열 mode는 2개 이상 pick 후 Apply/Enter로 확정한다.
            ImGui::Spacing();
            ImGui::Text("Selected: %zu", pickedCount);

            bool applyTriggered = false;
            ImGui::BeginDisabled(!canApply);
            if (ImGui::Button("Apply")) {
                applyTriggered = true;
            }
            ImGui::EndDisabled();
            ImGui::SameLine();
            if (ImGui::Button("Clear")) {
                m_MeasurementPickedAtomIds.clear();
                clearMeasurementPickVisuals();
                VtkViewer::Instance().RequestRender();
            }

            const ImGuiIO& io = ImGui::GetIO();
            const bool typing = io.WantTextInput || ImGui::IsAnyItemActive();
            if (!typing && canApply &&
                (ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
                 ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false))) {
                applyTriggered = true;
            }

            if (applyTriggered) {
                commitCenterMeasurementFromPickedAtoms();
            }
        }

        // 4) mode별 style panel 상태를 선택하고 펼쳐져 있으면 control을 렌더링한다.
        bool* stylePanelExpanded = nullptr;
        switch (m_MeasurementMode) {
        case MeasurementMode::Distance:
            stylePanelExpanded = &m_DistanceStylePanelExpanded;
            break;
        case MeasurementMode::Angle:
            stylePanelExpanded = &m_AngleStylePanelExpanded;
            break;
        case MeasurementMode::Dihedral:
            stylePanelExpanded = &m_DihedralStylePanelExpanded;
            break;
        case MeasurementMode::GeometricCenter:
            stylePanelExpanded = &m_GeometricCenterStylePanelExpanded;
            break;
        case MeasurementMode::CenterOfMass:
            stylePanelExpanded = &m_CenterOfMassStylePanelExpanded;
            break;
        default:
            break;
        }
        if (stylePanelExpanded) {
            ImGui::Spacing();
            if (ImGui::Button(*stylePanelExpanded ? "Preference (Collapse)" : "Preference (Expand)")) {
                *stylePanelExpanded = !(*stylePanelExpanded);
            }
            if (*stylePanelExpanded) {
                renderMeasurementStyleOptionsOverlay();
            }
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);
}

void AtomsTemplate::clampMeasurementStyles() {
    // 1) ImGui slider/color edit에서 들어온 값을 renderer가 허용하는 범위로 제한한다.
    auto clampColor = [](std::array<float, 3>& color) {
        for (float& channel : color) {
            channel = clampFloatRange(channel, 0.0f, 1.0f);
        }
    };

    clampColor(m_DistanceStyle.lineColor);
    m_DistanceStyle.lineWidth = clampFloatRange(
        m_DistanceStyle.lineWidth,
        kMinMeasurementLineWidth,
        kMaxMeasurementLineWidth);
    m_DistanceStyle.labelScale = snapToOneDecimal(clampFloatRange(
        m_DistanceStyle.labelScale,
        kMinMeasurementLabelScale,
        kMaxMeasurementLabelScale));

    clampColor(m_AngleStyle.lineColor);
    m_AngleStyle.lineWidth = clampFloatRange(
        m_AngleStyle.lineWidth,
        kMinMeasurementLineWidth,
        kMaxMeasurementLineWidth);
    m_AngleStyle.arcRadiusScale = snapToOneDecimal(clampFloatRange(
        m_AngleStyle.arcRadiusScale,
        kMinAngleArcRadiusScale,
        kMaxAngleArcRadiusScale));
    m_AngleStyle.labelScale = snapToOneDecimal(clampFloatRange(
        m_AngleStyle.labelScale,
        kMinMeasurementLabelScale,
        kMaxMeasurementLabelScale));

    clampColor(m_DihedralStyle.baseLineColor);
    m_DihedralStyle.baseLineWidth = clampFloatRange(
        m_DihedralStyle.baseLineWidth,
        kMinMeasurementLineWidth,
        kMaxMeasurementLineWidth);
    clampColor(m_DihedralStyle.helperPlane1Color);
    m_DihedralStyle.helperPlane1Opacity = clampFloatRange(
        m_DihedralStyle.helperPlane1Opacity,
        kMinDihedralPlaneOpacity,
        kMaxDihedralPlaneOpacity);
    clampColor(m_DihedralStyle.helperPlane2Color);
    m_DihedralStyle.helperPlane2Opacity = clampFloatRange(
        m_DihedralStyle.helperPlane2Opacity,
        kMinDihedralPlaneOpacity,
        kMaxDihedralPlaneOpacity);
    m_DihedralStyle.labelScale = snapToOneDecimal(clampFloatRange(
        m_DihedralStyle.labelScale,
        kMinMeasurementLabelScale,
        kMaxMeasurementLabelScale));

    // 2) center 계열 style은 같은 구조를 쓰므로 local helper로 공통 clamp한다.
    auto clampCenterStyle = [&](CenterStyle& style) {
        clampColor(style.centerPlusColor);
        style.centerPlusScale = snapToOneDecimal(clampFloatRange(
            style.centerPlusScale,
            kMinMeasurementLabelScale,
            kMaxMeasurementLabelScale));
        clampColor(style.selectedPlusColor);
        style.selectedPlusScale = snapToOneDecimal(clampFloatRange(
            style.selectedPlusScale,
            kMinMeasurementLabelScale,
            kMaxMeasurementLabelScale));
        style.coordinateLabelScale = snapToOneDecimal(clampFloatRange(
            style.coordinateLabelScale,
            kMinMeasurementLabelScale,
            kMaxMeasurementLabelScale));
    };
    clampCenterStyle(m_GeometricCenterStyle);
    clampCenterStyle(m_CenterOfMassStyle);
}

void AtomsTemplate::applyDistanceStyleToMeasurement(DistanceMeasurement& measurement) {
    applyLineStyleToActor(
        measurement.lineActor,
        m_DistanceStyle.lineColor,
        m_DistanceStyle.lineWidth);
    applyTextScaleToActor(
        measurement.textActor,
        m_DistanceStyle.labelScale,
        kMeasurementValueBaseFontSize);
}

void AtomsTemplate::applyAngleStyleToMeasurement(AngleMeasurement& measurement) {
    applyLineStyleToActor(
        measurement.lineActor12,
        m_AngleStyle.lineColor,
        m_AngleStyle.lineWidth);
    applyLineStyleToActor(
        measurement.lineActor23,
        m_AngleStyle.lineColor,
        m_AngleStyle.lineWidth);
    applyLineStyleToActor(
        measurement.arcActor,
        m_AngleStyle.lineColor,
        m_AngleStyle.lineWidth);
    applyTextScaleToActor(
        measurement.textActor,
        m_AngleStyle.labelScale,
        kMeasurementValueBaseFontSize);
}

void AtomsTemplate::applyDihedralStyleToMeasurement(DihedralMeasurement& measurement) {
    // 1) 세 base segment는 동일한 line style을 공유한다.
    applyLineStyleToActor(
        measurement.lineActor12,
        m_DihedralStyle.baseLineColor,
        m_DihedralStyle.baseLineWidth);
    applyLineStyleToActor(
        measurement.lineActor23,
        m_DihedralStyle.baseLineColor,
        m_DihedralStyle.baseLineWidth);
    applyLineStyleToActor(
        measurement.lineActor34,
        m_DihedralStyle.baseLineColor,
        m_DihedralStyle.baseLineWidth);

    // 2) helper plane은 별도 색상/투명도 설정을 유지한다.
    if (measurement.helperPlaneActor1) {
        vtkProperty* property = measurement.helperPlaneActor1->GetProperty();
        if (property) {
            property->SetColor(
                static_cast<double>(m_DihedralStyle.helperPlane1Color[0]),
                static_cast<double>(m_DihedralStyle.helperPlane1Color[1]),
                static_cast<double>(m_DihedralStyle.helperPlane1Color[2]));
            property->SetOpacity(static_cast<double>(m_DihedralStyle.helperPlane1Opacity));
            property->SetRepresentationToSurface();
            property->SetEdgeVisibility(false);
        }
    }
    if (measurement.helperPlaneActor2) {
        vtkProperty* property = measurement.helperPlaneActor2->GetProperty();
        if (property) {
            property->SetColor(
                static_cast<double>(m_DihedralStyle.helperPlane2Color[0]),
                static_cast<double>(m_DihedralStyle.helperPlane2Color[1]),
                static_cast<double>(m_DihedralStyle.helperPlane2Color[2]));
            property->SetOpacity(static_cast<double>(m_DihedralStyle.helperPlane2Opacity));
            property->SetRepresentationToSurface();
            property->SetEdgeVisibility(false);
        }
    }

    // 3) value label scale은 text actor property에 직접 적용한다.
    applyTextScaleToActor(
        measurement.textActor,
        m_DihedralStyle.labelScale,
        kMeasurementValueBaseFontSize);
}

void AtomsTemplate::applyCenterStyleToMeasurement(CenterMeasurement& measurement) {
    const CenterStyle& activeStyle =
        measurement.type == MeasurementType::CenterOfMass
        ? m_CenterOfMassStyle
        : m_GeometricCenterStyle;

    // 1) center marker '+'는 생성 당시 font size를 기준으로 scale한다.
    if (measurement.centerPlusTextActor) {
        vtkTextProperty* property = textPropertyFromActor2D(measurement.centerPlusTextActor);
        if (property) {
            property->SetColor(
                static_cast<double>(activeStyle.centerPlusColor[0]),
                static_cast<double>(activeStyle.centerPlusColor[1]),
                static_cast<double>(activeStyle.centerPlusColor[2]));
            const int baseFontSize = measurement.centerPlusBaseFontSize > 0
                ? measurement.centerPlusBaseFontSize
                : property->GetFontSize();
            property->SetFontSize(scaledFontSize(baseFontSize, activeStyle.centerPlusScale));
        }
    }

    // 2) selected atom marker들은 각 actor의 base font size를 따로 보존한다.
    for (size_t i = 0; i < measurement.selectedAtomPlusTextActors.size(); ++i) {
        vtkSmartPointer<vtkActor2D>& actor = measurement.selectedAtomPlusTextActors[i];
        vtkTextProperty* property = textPropertyFromActor2D(actor);
        if (!property) {
            continue;
        }
        property->SetColor(
            static_cast<double>(activeStyle.selectedPlusColor[0]),
            static_cast<double>(activeStyle.selectedPlusColor[1]),
            static_cast<double>(activeStyle.selectedPlusColor[2]));
        const int baseFontSize =
            (i < measurement.selectedAtomPlusBaseFontSizes.size() &&
             measurement.selectedAtomPlusBaseFontSizes[i] > 0)
            ? measurement.selectedAtomPlusBaseFontSizes[i]
            : property->GetFontSize();
        property->SetFontSize(scaledFontSize(baseFontSize, activeStyle.selectedPlusScale));
    }

    // 3) coordinate label은 center marker와 별도 scale을 사용한다.
    if (measurement.centerCoordinateTextActor) {
        vtkTextProperty* property = textPropertyFromActor2D(measurement.centerCoordinateTextActor);
        if (property) {
            const int baseFontSize = measurement.centerCoordinateBaseFontSize > 0
                ? measurement.centerCoordinateBaseFontSize
                : kMeasurementValueBaseFontSize;
            property->SetFontSize(scaledFontSize(baseFontSize, activeStyle.coordinateLabelScale));
        }
    }
}

bool AtomsTemplate::rebuildAngleMeasurementGeometry(AngleMeasurement& measurement) {
    // 1) 저장된 atom id가 아직 같은 structure를 가리키는지 확인한다.
    const atoms::domain::AtomInfo* atom1 = findAtomById(measurement.atomId1);
    const atoms::domain::AtomInfo* atom2 = findAtomById(measurement.atomId2);
    const atoms::domain::AtomInfo* atom3 = findAtomById(measurement.atomId3);
    if (!atom1 || !atom2 || !atom3) {
        return false;
    }
    if (atom1->structureId < 0 ||
        atom1->structureId != atom2->structureId ||
        atom1->structureId != atom3->structureId ||
        atom1->structureId != measurement.structureId) {
        return false;
    }

    // 2) 현재 style의 arc radius scale로 angle geometry를 다시 계산한다.
    double angleDeg = 0.0;
    std::array<double, 3> arcStart {};
    std::array<double, 3> arcEnd {};
    std::array<double, 3> arcCenter {};
    std::array<double, 3> textPos {};
    if (!computeAngleMeasurementGeometry(
            atom1->position,
            atom2->position,
            atom3->position,
            static_cast<double>(m_AngleStyle.arcRadiusScale),
            angleDeg,
            arcStart,
            arcEnd,
            arcCenter,
            textPos)) {
        return false;
    }

    // 3) 기존 arc/text actor를 제거하고 새 actor로 교체한다.
    vtkSmartPointer<vtkActor> newArcActor = createAngleArcActor(arcStart, arcEnd, arcCenter);
    vtkSmartPointer<vtkActor2D> newTextActor =
        createMeasurementValueTextActor(formatAngleText(angleDeg), textPos);

    if (measurement.arcActor) {
        VtkViewer::Instance().RemoveMeasurementOverlayActor(measurement.arcActor);
    }
    if (measurement.textActor) {
        VtkViewer::Instance().RemoveActor2D(measurement.textActor);
    }

    measurement.angleDeg = angleDeg;
    measurement.arcActor = std::move(newArcActor);
    measurement.textActor = std::move(newTextActor);

    // 4) 새 actor를 Viewer overlay layer에 다시 등록한다.
    if (measurement.arcActor) {
        VtkViewer::Instance().AddMeasurementOverlayActor(measurement.arcActor, false);
    }
    if (measurement.textActor) {
        VtkViewer::Instance().AddActor2D(measurement.textActor, false, true);
    }

    return true;
}

void AtomsTemplate::applyDistanceStyleToAllMeasurements() {
    for (auto& measurement : m_DistanceMeasurements) {
        applyDistanceStyleToMeasurement(measurement);
        applyDistanceMeasurementVisibility(measurement);
    }
}

void AtomsTemplate::applyAngleStyleToAllMeasurements(bool rebuildGeometry) {
    for (auto& measurement : m_AngleMeasurements) {
        if (rebuildGeometry) {
            rebuildAngleMeasurementGeometry(measurement);
        }
        applyAngleStyleToMeasurement(measurement);
        applyAngleMeasurementVisibility(measurement);
    }
}

void AtomsTemplate::applyDihedralStyleToAllMeasurements() {
    for (auto& measurement : m_DihedralMeasurements) {
        applyDihedralStyleToMeasurement(measurement);
        applyDihedralMeasurementVisibility(measurement);
    }
}

void AtomsTemplate::applyCenterStyleToAllMeasurements() {
    for (auto& measurement : m_CenterMeasurements) {
        applyCenterStyleToMeasurement(measurement);
        applyCenterMeasurementVisibility(measurement);
    }
}

void AtomsTemplate::renderMeasurementStyleOptionsOverlay() {
    bool styleChanged = false;
    bool rebuildAngleGeometry = false;

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextUnformatted("Style");

    constexpr ImGuiColorEditFlags colorFlags = ImGuiColorEditFlags_NoInputs;

    // 1) 현재 measurement mode에 맞는 style control만 표시한다.
    switch (m_MeasurementMode) {
    case MeasurementMode::Distance:
        styleChanged |= ImGui::ColorEdit3(
            "Line Color##DistanceStyle",
            m_DistanceStyle.lineColor.data(),
            colorFlags);
        styleChanged |= ImGui::SliderFloat(
            "Line Width (px)##DistanceStyle",
            &m_DistanceStyle.lineWidth,
            kMinMeasurementLineWidth,
            kMaxMeasurementLineWidth,
            "%.1f");
        styleChanged |= ImGui::SliderFloat(
            "Value Label Size##DistanceStyle",
            &m_DistanceStyle.labelScale,
            kMinMeasurementLabelScale,
            kMaxMeasurementLabelScale,
            "%.1fx");
        if (ImGui::Button("Reset Style##DistanceStyle")) {
            m_DistanceStyle = DistanceStyle {};
            styleChanged = true;
        }
        break;
    case MeasurementMode::Angle:
        styleChanged |= ImGui::ColorEdit3(
            "Line(1,2) Color##AngleStyle",
            m_AngleStyle.lineColor.data(),
            colorFlags);
        styleChanged |= ImGui::SliderFloat(
            "Line Width (px)##AngleStyle",
            &m_AngleStyle.lineWidth,
            kMinMeasurementLineWidth,
            kMaxMeasurementLineWidth,
            "%.1f");
        if (ImGui::SliderFloat(
                "Arc Radius Scale##AngleStyle",
                &m_AngleStyle.arcRadiusScale,
                kMinAngleArcRadiusScale,
                kMaxAngleArcRadiusScale,
                "%.1fx")) {
            styleChanged = true;
            rebuildAngleGeometry = true;
        }
        styleChanged |= ImGui::SliderFloat(
            "Value Label Size##AngleStyle",
            &m_AngleStyle.labelScale,
            kMinMeasurementLabelScale,
            kMaxMeasurementLabelScale,
            "%.1fx");
        if (ImGui::Button("Reset Style##AngleStyle")) {
            m_AngleStyle = AngleStyle {};
            styleChanged = true;
            rebuildAngleGeometry = true;
        }
        break;
    case MeasurementMode::Dihedral:
        styleChanged |= ImGui::ColorEdit3(
            "Base Line Color##DihedralStyle",
            m_DihedralStyle.baseLineColor.data(),
            colorFlags);
        styleChanged |= ImGui::SliderFloat(
            "Base Line Width (px)##DihedralStyle",
            &m_DihedralStyle.baseLineWidth,
            kMinMeasurementLineWidth,
            kMaxMeasurementLineWidth,
            "%.1f");
        styleChanged |= ImGui::ColorEdit3(
            "Helper Plane 1 Color##DihedralStyle",
            m_DihedralStyle.helperPlane1Color.data(),
            colorFlags);
        styleChanged |= ImGui::SliderFloat(
            "Helper Plane 1 Opacity##DihedralStyle",
            &m_DihedralStyle.helperPlane1Opacity,
            kMinDihedralPlaneOpacity,
            kMaxDihedralPlaneOpacity,
            "%.2f");
        styleChanged |= ImGui::ColorEdit3(
            "Helper Plane 2 Color##DihedralStyle",
            m_DihedralStyle.helperPlane2Color.data(),
            colorFlags);
        styleChanged |= ImGui::SliderFloat(
            "Helper Plane 2 Opacity##DihedralStyle",
            &m_DihedralStyle.helperPlane2Opacity,
            kMinDihedralPlaneOpacity,
            kMaxDihedralPlaneOpacity,
            "%.2f");
        styleChanged |= ImGui::SliderFloat(
            "Value Label Size##DihedralStyle",
            &m_DihedralStyle.labelScale,
            kMinMeasurementLabelScale,
            kMaxMeasurementLabelScale,
            "%.1fx");
        if (ImGui::Button("Reset Style##DihedralStyle")) {
            m_DihedralStyle = DihedralStyle {};
            styleChanged = true;
        }
        break;
    case MeasurementMode::GeometricCenter: {
        CenterStyle& style = m_GeometricCenterStyle;
        styleChanged |= ImGui::ColorEdit3(
            "Center + Color##GeometricCenterStyle",
            style.centerPlusColor.data(),
            colorFlags);
        styleChanged |= ImGui::SliderFloat(
            "Center + Size##GeometricCenterStyle",
            &style.centerPlusScale,
            kMinMeasurementLabelScale,
            kMaxMeasurementLabelScale,
            "%.1fx");
        styleChanged |= ImGui::ColorEdit3(
            "Selected + Color##GeometricCenterStyle",
            style.selectedPlusColor.data(),
            colorFlags);
        styleChanged |= ImGui::SliderFloat(
            "Selected + Size##GeometricCenterStyle",
            &style.selectedPlusScale,
            kMinMeasurementLabelScale,
            kMaxMeasurementLabelScale,
            "%.1fx");
        styleChanged |= ImGui::SliderFloat(
            "Coordinate Text Size##GeometricCenterStyle",
            &style.coordinateLabelScale,
            kMinMeasurementLabelScale,
            kMaxMeasurementLabelScale,
            "%.1fx");
        if (ImGui::Button("Reset Style##GeometricCenterStyle")) {
            style = CenterStyle {};
            styleChanged = true;
        }
        break;
    }
    case MeasurementMode::CenterOfMass: {
        CenterStyle& style = m_CenterOfMassStyle;
        styleChanged |= ImGui::ColorEdit3(
            "Center + Color##CenterOfMassStyle",
            style.centerPlusColor.data(),
            colorFlags);
        styleChanged |= ImGui::SliderFloat(
            "Center + Size##CenterOfMassStyle",
            &style.centerPlusScale,
            kMinMeasurementLabelScale,
            kMaxMeasurementLabelScale,
            "%.1fx");
        styleChanged |= ImGui::ColorEdit3(
            "Selected + Color##CenterOfMassStyle",
            style.selectedPlusColor.data(),
            colorFlags);
        styleChanged |= ImGui::SliderFloat(
            "Selected + Size##CenterOfMassStyle",
            &style.selectedPlusScale,
            kMinMeasurementLabelScale,
            kMaxMeasurementLabelScale,
            "%.1fx");
        styleChanged |= ImGui::SliderFloat(
            "Coordinate Text Size##CenterOfMassStyle",
            &style.coordinateLabelScale,
            kMinMeasurementLabelScale,
            kMaxMeasurementLabelScale,
            "%.1fx");
        if (ImGui::Button("Reset Style##CenterOfMassStyle")) {
            style = CenterStyle {};
            styleChanged = true;
        }
        break;
    }
    default:
        break;
    }

    if (!styleChanged) {
        return;
    }

    // 2) 변경값을 clamp한 뒤 해당 measurement type의 기존 actor에 즉시 반영한다.
    clampMeasurementStyles();
    switch (m_MeasurementMode) {
    case MeasurementMode::Distance:
        applyDistanceStyleToAllMeasurements();
        break;
    case MeasurementMode::Angle:
        applyAngleStyleToAllMeasurements(rebuildAngleGeometry);
        break;
    case MeasurementMode::Dihedral:
        applyDihedralStyleToAllMeasurements();
        break;
    case MeasurementMode::GeometricCenter:
    case MeasurementMode::CenterOfMass:
        applyCenterStyleToAllMeasurements();
        break;
    default:
        break;
    }
    VtkViewer::Instance().RequestRender();
}

std::string AtomsTemplate::buildMeasurementAtomLabel(const atoms::domain::AtomInfo* atom) const {
    if (!atom) {
        return "?#?";
    }

    auto findOriginalSerial = [&](uint32_t originalAtomId) -> std::string {
        if (originalAtomId == 0) {
            return "?";
        }
        for (size_t atomIndex = 0; atomIndex < createdAtoms.size(); ++atomIndex) {
            if (createdAtoms[atomIndex].id == originalAtomId) {
                return std::to_string(atomIndex + 1);
            }
        }
        return "?";
    };

    if (atom->atomType == atoms::domain::AtomType::ORIGINAL) {
        return atom->symbol + "#" + findOriginalSerial(atom->id);
    }
    return atom->symbol + "(#" + findOriginalSerial(atom->originalAtomId) + ")";
}

std::string AtomsTemplate::buildCenterMeasurementDisplayName(
    MeasurementType type,
    const std::vector<uint32_t>& atomIds) const {
    const char* prefix = "Center";
    if (type == MeasurementType::GeometricCenter) {
        prefix = "Geometric Center";
    } else if (type == MeasurementType::CenterOfMass) {
        prefix = "Center of Mass";
    }

    constexpr size_t kPreviewLimit = 3;
    std::ostringstream oss;
    oss << prefix << " (" << atomIds.size() << " atoms: ";
    if (atomIds.empty()) {
        oss << "?";
    } else {
        const size_t previewCount = std::min(atomIds.size(), kPreviewLimit);
        for (size_t i = 0; i < previewCount; ++i) {
            const atoms::domain::AtomInfo* atom = findAtomById(atomIds[i]);
            if (i > 0) {
                oss << "-";
            }
            oss << buildMeasurementAtomLabel(atom);
        }
        if (atomIds.size() > previewCount) {
            oss << "-...";
        }
    }
    oss << ")";
    return oss.str();
}

bool AtomsTemplate::createGeometricCenterMeasurement(const std::vector<uint32_t>& atomIds) {
    return createCenterMeasurement(MeasurementType::GeometricCenter, atomIds);
}

bool AtomsTemplate::createCenterOfMassMeasurement(const std::vector<uint32_t>& atomIds) {
    return createCenterMeasurement(MeasurementType::CenterOfMass, atomIds);
}

bool AtomsTemplate::createCenterMeasurement(
    MeasurementType type,
    const std::vector<uint32_t>& atomIds) {
    if (atomIds.size() < 2) {
        return false;
    }

    // 1) 중복 atom을 제거하고 모든 atom이 같은 structure에 속하는지 검증한다.
    std::unordered_set<uint32_t> uniqueAtomIds;
    uniqueAtomIds.reserve(atomIds.size());

    std::vector<const atoms::domain::AtomInfo*> atoms;
    atoms.reserve(atomIds.size());
    int32_t structureId = -1;
    for (uint32_t atomId : atomIds) {
        if (atomId == 0 || !uniqueAtomIds.insert(atomId).second) {
            continue;
        }
        const atoms::domain::AtomInfo* atom = findAtomById(atomId);
        if (!atom || atom->structureId < 0) {
            continue;
        }
        if (structureId < 0) {
            structureId = atom->structureId;
        }
        if (atom->structureId != structureId) {
            return false;
        }
        atoms.push_back(atom);
    }
    if (atoms.size() < 2 || structureId < 0) {
        return false;
    }

    // 2) measurement type에 따라 geometric center 또는 mass-weighted center를 계산한다.
    std::array<double, 3> centerPos { 0.0, 0.0, 0.0 };
    if (type == MeasurementType::GeometricCenter) {
        for (const auto* atom : atoms) {
            centerPos[0] += static_cast<double>(atom->position[0]);
            centerPos[1] += static_cast<double>(atom->position[1]);
            centerPos[2] += static_cast<double>(atom->position[2]);
        }
        const double scale = 1.0 / static_cast<double>(atoms.size());
        centerPos[0] *= scale;
        centerPos[1] *= scale;
        centerPos[2] *= scale;
    } else if (type == MeasurementType::CenterOfMass) {
        double totalMass = 0.0;
        for (const auto* atom : atoms) {
            double mass = 0.0;
            if (m_elementDB) {
                mass = static_cast<double>(m_elementDB->getAtomicMass(atom->symbol));
            }
            if (mass <= 0.0) {
                SPDLOG_WARN(
                    "Invalid atomic mass for '{}' while computing center of mass. Falling back to 1.0",
                    atom->symbol);
                mass = 1.0;
            }
            centerPos[0] += static_cast<double>(atom->position[0]) * mass;
            centerPos[1] += static_cast<double>(atom->position[1]) * mass;
            centerPos[2] += static_cast<double>(atom->position[2]) * mass;
            totalMass += mass;
        }
        if (totalMass <= 1e-12) {
            return false;
        }
        centerPos[0] /= totalMass;
        centerPos[1] /= totalMass;
        centerPos[2] /= totalMass;
    } else {
        return false;
    }

    // 3) marker 크기는 선택된 atom들의 화면 표시 radius 평균을 기준으로 잡는다.
    std::vector<uint32_t> measurementAtomIds;
    measurementAtomIds.reserve(atoms.size());
    double markerRadiusSum = 0.0;
    for (const auto* atom : atoms) {
        measurementAtomIds.push_back(atom->id);
        markerRadiusSum += renderedSelectionSphereRadius(*atom);
    }
    const double markerRadius =
        std::max(0.05, markerRadiusSum / static_cast<double>(atoms.size()));
    const size_t styleIndex = m_NextCenterMarkerStyleIndex++;
    const CenterStyle& activeStyle =
        type == MeasurementType::CenterOfMass
        ? m_CenterOfMassStyle
        : m_GeometricCenterStyle;
    const std::array<double, 3> centerPlusColor = toDoubleColor(activeStyle.centerPlusColor);
    constexpr std::array<double, 3> kCenterCircleColor = { 1.0, 0.0, 0.0 };
    const std::array<double, 3> selectedPlusColor = toDoubleColor(activeStyle.selectedPlusColor);
    constexpr std::array<double, 3> kSelectedCircleColor = { 0.55, 0.55, 0.55 };
    constexpr double kCenterCircleOpacity = 0.4;
    constexpr double kSelectedCircleOpacity = 0.35;
    const std::array<double, 3> centerTextPos = {
        centerPos[0],
        centerPos[1],
        centerPos[2] - std::max(0.04, markerRadius * 1.35)
    };

    // 4) center marker, coordinate label, 선택 atom marker actor를 생성한다.
    CenterMeasurement measurement;
    measurement.id = m_NextMeasurementId++;
    measurement.structureId = structureId;
    measurement.type = type;
    measurement.atomIds = std::move(measurementAtomIds);
    measurement.centerPos = centerPos;
    measurement.displayName = buildCenterMeasurementDisplayName(type, measurement.atomIds);
    measurement.visible = true;
    measurement.styleIndex = styleIndex;
    measurement.centerBackgroundCircleActor = createCircleTextActor(
        centerPos,
        markerRadius,
        kCenterCircleColor,
        kCenterCircleOpacity);
    measurement.centerPlusTextActor = createPlusTextActor(
        centerPos,
        markerRadius,
        centerPlusColor);
    measurement.centerCoordinateTextActor = createMeasurementValueTextActor(
        formatCenterCoordinateText(type, centerPos),
        centerTextPos);
    if (measurement.centerPlusTextActor) {
        vtkTextProperty* property = textPropertyFromActor2D(measurement.centerPlusTextActor);
        if (property) {
            measurement.centerPlusBaseFontSize = property->GetFontSize();
        }
    }
    if (measurement.centerCoordinateTextActor) {
        vtkTextProperty* property = textPropertyFromActor2D(measurement.centerCoordinateTextActor);
        if (property) {
            measurement.centerCoordinateBaseFontSize = property->GetFontSize();
        }
    }

    for (const auto* atom : atoms) {
        const std::array<double, 3> atomPos = {
            static_cast<double>(atom->position[0]),
            static_cast<double>(atom->position[1]),
            static_cast<double>(atom->position[2])
        };
        const double atomMarkerRadius = renderedSelectionSphereRadius(*atom);
        vtkSmartPointer<vtkActor2D> atomBackgroundCircle = createCircleTextActor(
            atomPos,
            atomMarkerRadius,
            kSelectedCircleColor,
            kSelectedCircleOpacity);
        if (atomBackgroundCircle) {
            VtkViewer::Instance().AddActor2D(atomBackgroundCircle, false);
            measurement.selectedAtomBackgroundCircleActors.push_back(std::move(atomBackgroundCircle));
        }
        vtkSmartPointer<vtkActor2D> atomPlusText = createPlusTextActor(
            atomPos,
            atomMarkerRadius,
            selectedPlusColor);
        if (atomPlusText) {
            vtkTextProperty* property = textPropertyFromActor2D(atomPlusText);
            if (property) {
                measurement.selectedAtomPlusBaseFontSizes.push_back(property->GetFontSize());
            } else {
                measurement.selectedAtomPlusBaseFontSizes.push_back(0);
            }
            VtkViewer::Instance().AddActor2D(atomPlusText, false);
            measurement.selectedAtomPlusTextActors.push_back(std::move(atomPlusText));
        }
    }
    if (measurement.centerBackgroundCircleActor) {
        VtkViewer::Instance().AddActor2D(measurement.centerBackgroundCircleActor, false);
    }
    if (measurement.centerPlusTextActor) {
        VtkViewer::Instance().AddActor2D(measurement.centerPlusTextActor, false);
    }
    if (measurement.centerCoordinateTextActor) {
        VtkViewer::Instance().AddActor2D(measurement.centerCoordinateTextActor, false, true);
    }

    // 5) 현재 style과 visibility를 적용한 뒤 state container에 보관한다.
    applyCenterStyleToMeasurement(measurement);
    applyCenterMeasurementVisibility(measurement);
    m_CenterMeasurements.push_back(std::move(measurement));
    return true;
}

bool AtomsTemplate::commitCenterMeasurementFromPickedAtoms() {
    if (!isCenterMeasurementMode()) {
        return false;
    }

    // 1) pending pick 목록에서 중복/무효 atom을 제거하고 첫 structure id를 기준으로 맞춘다.
    std::vector<uint32_t> atomIds;
    atomIds.reserve(m_MeasurementPickedAtomIds.size());
    std::unordered_set<uint32_t> uniqueAtomIds;
    uniqueAtomIds.reserve(m_MeasurementPickedAtomIds.size());

    int32_t structureId = -1;
    for (uint32_t atomId : m_MeasurementPickedAtomIds) {
        if (atomId == 0 || !uniqueAtomIds.insert(atomId).second) {
            continue;
        }
        const atoms::domain::AtomInfo* atom = findAtomById(atomId);
        if (!atom || atom->structureId < 0) {
            continue;
        }
        if (structureId < 0) {
            structureId = atom->structureId;
        }
        if (atom->structureId != structureId) {
            continue;
        }
        atomIds.push_back(atomId);
    }
    if (atomIds.size() < 2) {
        // 2) center measurement는 최소 2개 atom이 필요하다. 부족하면 valid pick만 유지한다.
        m_MeasurementPickedAtomIds = std::move(atomIds);
        syncMeasurementPickVisuals();
        VtkViewer::Instance().RequestRender();
        return false;
    }

    bool created = false;
    if (m_MeasurementMode == MeasurementMode::GeometricCenter) {
        created = createGeometricCenterMeasurement(atomIds);
    } else if (m_MeasurementMode == MeasurementMode::CenterOfMass) {
        created = createCenterOfMassMeasurement(atomIds);
    }
    if (!created) {
        return false;
    }

    // 3) 생성 성공 후 pending pick visual을 지우고 viewer를 갱신한다.
    m_MeasurementPickedAtomIds.clear();
    clearMeasurementPickVisuals();
    VtkViewer::Instance().RequestRender();
    return true;
}

void AtomsTemplate::createDistanceMeasurement(uint32_t atomId1, uint32_t atomId2) {
    // 1) 두 endpoint id가 서로 다르고 같은 structure에 속하는지 검증한다.
    if (atomId1 == 0 || atomId2 == 0 || atomId1 == atomId2) {
        return;
    }

    const atoms::domain::AtomInfo* atom1 = findAtomById(atomId1);
    const atoms::domain::AtomInfo* atom2 = findAtomById(atomId2);
    if (!atom1 || !atom2) {
        return;
    }
    if (atom1->structureId < 0 || atom1->structureId != atom2->structureId) {
        return;
    }

    // 2) distance 값과 표시 이름을 만들고 line/text actor를 생성한다.
    DistanceMeasurement measurement;
    measurement.id = m_NextMeasurementId++;
    measurement.structureId = atom1->structureId;
    measurement.atomId1 = atomId1;
    measurement.atomId2 = atomId2;
    measurement.distance = calcDistance(atom1->position, atom2->position);
    measurement.displayName = "Distance (" +
        buildMeasurementAtomLabel(atom1) + "-" +
        buildMeasurementAtomLabel(atom2) + ")";
    measurement.visible = true;
    measurement.lineActor = createSegmentedDistanceLineActor(atom1->position, atom2->position);
    measurement.textActor = createDistanceTextActor(
        formatDistanceText(measurement.distance), atom1->position, atom2->position);
    applyDistanceStyleToMeasurement(measurement);

    // 3) actor를 viewer에 등록하고 effective visibility를 적용한다.
    if (measurement.lineActor) {
        VtkViewer::Instance().AddMeasurementOverlayActor(measurement.lineActor, false);
    }
    if (measurement.textActor) {
        VtkViewer::Instance().AddActor2D(measurement.textActor, false, true);
    }
    applyDistanceMeasurementVisibility(measurement);
    m_DistanceMeasurements.push_back(std::move(measurement));
}

void AtomsTemplate::createAngleMeasurement(uint32_t atomId1, uint32_t atomId2, uint32_t atomId3) {
    // 1) 세 endpoint id가 모두 유효하고 같은 structure에 속하는지 검증한다.
    if (atomId1 == 0 || atomId2 == 0 || atomId3 == 0) {
        return;
    }
    if (atomId1 == atomId2 || atomId2 == atomId3 || atomId1 == atomId3) {
        return;
    }

    const atoms::domain::AtomInfo* atom1 = findAtomById(atomId1);
    const atoms::domain::AtomInfo* atom2 = findAtomById(atomId2);
    const atoms::domain::AtomInfo* atom3 = findAtomById(atomId3);
    if (!atom1 || !atom2 || !atom3) {
        return;
    }
    if (atom1->structureId < 0 ||
        atom1->structureId != atom2->structureId ||
        atom1->structureId != atom3->structureId) {
        return;
    }

    // 2) geometry helper가 angle 값, arc endpoint, label 위치를 계산한다.
    double angleDeg = 0.0;
    std::array<double, 3> arcStart {};
    std::array<double, 3> arcEnd {};
    std::array<double, 3> arcCenter {};
    std::array<double, 3> textPos {};
    if (!computeAngleMeasurementGeometry(
            atom1->position,
            atom2->position,
            atom3->position,
            static_cast<double>(m_AngleStyle.arcRadiusScale),
            angleDeg,
            arcStart,
            arcEnd,
            arcCenter,
            textPos)) {
        return;
    }

    // 3) 두 segment line, arc, value label actor를 생성한다.
    AngleMeasurement measurement;
    measurement.id = m_NextMeasurementId++;
    measurement.structureId = atom1->structureId;
    measurement.atomId1 = atomId1;
    measurement.atomId2 = atomId2;
    measurement.atomId3 = atomId3;
    measurement.angleDeg = angleDeg;
    measurement.displayName = "Angle (" +
        buildMeasurementAtomLabel(atom1) + "-" +
        buildMeasurementAtomLabel(atom2) + "-" +
        buildMeasurementAtomLabel(atom3) + ")";
    measurement.visible = true;
    measurement.lineActor12 = createMeasurementLineActor(atom1->position, atom2->position);
    measurement.lineActor23 = createMeasurementLineActor(atom2->position, atom3->position);
    measurement.arcActor = createAngleArcActor(arcStart, arcEnd, arcCenter);
    measurement.textActor = createMeasurementValueTextActor(formatAngleText(measurement.angleDeg), textPos);
    applyAngleStyleToMeasurement(measurement);

    // 4) actor 등록 후 visibility를 적용하고 state container에 저장한다.
    if (measurement.lineActor12) {
        VtkViewer::Instance().AddMeasurementOverlayActor(measurement.lineActor12, false);
    }
    if (measurement.lineActor23) {
        VtkViewer::Instance().AddMeasurementOverlayActor(measurement.lineActor23, false);
    }
    if (measurement.arcActor) {
        VtkViewer::Instance().AddMeasurementOverlayActor(measurement.arcActor, false);
    }
    if (measurement.textActor) {
        VtkViewer::Instance().AddActor2D(measurement.textActor, false, true);
    }
    applyAngleMeasurementVisibility(measurement);
    m_AngleMeasurements.push_back(std::move(measurement));
}

void AtomsTemplate::createDihedralMeasurement(
    uint32_t atomId1,
    uint32_t atomId2,
    uint32_t atomId3,
    uint32_t atomId4) {
    // 1) 네 endpoint id가 모두 유효하고 같은 structure에 속하는지 검증한다.
    if (atomId1 == 0 || atomId2 == 0 || atomId3 == 0 || atomId4 == 0) {
        return;
    }
    if (atomId1 == atomId2 || atomId1 == atomId3 || atomId1 == atomId4 ||
        atomId2 == atomId3 || atomId2 == atomId4 || atomId3 == atomId4) {
        return;
    }

    const atoms::domain::AtomInfo* atom1 = findAtomById(atomId1);
    const atoms::domain::AtomInfo* atom2 = findAtomById(atomId2);
    const atoms::domain::AtomInfo* atom3 = findAtomById(atomId3);
    const atoms::domain::AtomInfo* atom4 = findAtomById(atomId4);
    if (!atom1 || !atom2 || !atom3 || !atom4) {
        return;
    }
    if (atom1->structureId < 0 ||
        atom1->structureId != atom2->structureId ||
        atom1->structureId != atom3->structureId ||
        atom1->structureId != atom4->structureId) {
        return;
    }

    // 2) oriented dihedral angle과 helper plane/arc geometry를 계산한다.
    DihedralGeometry geometry;
    if (!computeDihedralMeasurementGeometry(
            atom1->position,
            atom2->position,
            atom3->position,
            atom4->position,
            geometry)) {
        return;
    }

    // 3) base line 3개, helper plane 2개, helper arc, value label actor를 생성한다.
    DihedralMeasurement measurement;
    measurement.id = m_NextMeasurementId++;
    measurement.structureId = atom1->structureId;
    measurement.atomId1 = atomId1;
    measurement.atomId2 = atomId2;
    measurement.atomId3 = atomId3;
    measurement.atomId4 = atomId4;
    measurement.dihedralDeg = geometry.dihedralDeg;
    measurement.displayName = "Dihedral (" +
        buildMeasurementAtomLabel(atom1) + "-" +
        buildMeasurementAtomLabel(atom2) + "-" +
        buildMeasurementAtomLabel(atom3) + "-" +
        buildMeasurementAtomLabel(atom4) + ")";
    measurement.visible = true;
    measurement.lineActor12 = createMeasurementLineActor(atom1->position, atom2->position);
    measurement.lineActor23 = createMeasurementLineActor(atom2->position, atom3->position);
    measurement.lineActor34 = createMeasurementLineActor(atom3->position, atom4->position);
    measurement.helperPlaneActor1 = createDihedralHelperPlaneActor(geometry.helperPlaneQuadA);
    measurement.helperPlaneActor2 = createDihedralHelperPlaneActor(geometry.helperPlaneQuadB);
    measurement.helperArcActor = createDihedralHelperArcActor(geometry.helperArcPoints);
    measurement.textActor = createMeasurementValueTextActor(
        formatDihedralText(measurement.dihedralDeg),
        geometry.textPos);
    applyDihedralStyleToMeasurement(measurement);

    // 4) actor type에 맞는 Viewer layer에 등록한다.
    if (measurement.lineActor12) {
        VtkViewer::Instance().AddMeasurementOverlayActor(measurement.lineActor12, false);
    }
    if (measurement.lineActor23) {
        VtkViewer::Instance().AddMeasurementOverlayActor(measurement.lineActor23, false);
    }
    if (measurement.lineActor34) {
        VtkViewer::Instance().AddMeasurementOverlayActor(measurement.lineActor34, false);
    }
    if (measurement.helperPlaneActor1) {
        VtkViewer::Instance().AddActor(measurement.helperPlaneActor1, false);
    }
    if (measurement.helperPlaneActor2) {
        VtkViewer::Instance().AddActor(measurement.helperPlaneActor2, false);
    }
    if (measurement.helperArcActor) {
        VtkViewer::Instance().AddMeasurementOverlayActor(measurement.helperArcActor, false);
    }
    if (measurement.textActor) {
        VtkViewer::Instance().AddActor2D(measurement.textActor, false, true);
    }

    // 5) visibility를 반영하고 state container에 저장한다.
    applyDihedralMeasurementVisibility(measurement);
    m_DihedralMeasurements.push_back(std::move(measurement));
}

void AtomsTemplate::applyDistanceMeasurementVisibility(DistanceMeasurement& measurement) {
    const bool effectiveVisible = !m_MeasurementVisibilitySuppressedByBZ &&
        measurement.visible &&
        IsStructureVisible(measurement.structureId);
    if (measurement.lineActor) {
        measurement.lineActor->SetVisibility(effectiveVisible ? 1 : 0);
    }
    if (measurement.textActor) {
        measurement.textActor->SetVisibility(effectiveVisible ? 1 : 0);
    }
}

void AtomsTemplate::applyAngleMeasurementVisibility(AngleMeasurement& measurement) {
    const bool effectiveVisible = !m_MeasurementVisibilitySuppressedByBZ &&
        measurement.visible &&
        IsStructureVisible(measurement.structureId);
    if (measurement.lineActor12) {
        measurement.lineActor12->SetVisibility(effectiveVisible ? 1 : 0);
    }
    if (measurement.lineActor23) {
        measurement.lineActor23->SetVisibility(effectiveVisible ? 1 : 0);
    }
    if (measurement.arcActor) {
        measurement.arcActor->SetVisibility(effectiveVisible ? 1 : 0);
    }
    if (measurement.textActor) {
        measurement.textActor->SetVisibility(effectiveVisible ? 1 : 0);
    }
}

void AtomsTemplate::applyDihedralMeasurementVisibility(DihedralMeasurement& measurement) {
    const bool effectiveVisible = !m_MeasurementVisibilitySuppressedByBZ &&
        measurement.visible &&
        IsStructureVisible(measurement.structureId);
    if (measurement.lineActor12) {
        measurement.lineActor12->SetVisibility(effectiveVisible ? 1 : 0);
    }
    if (measurement.lineActor23) {
        measurement.lineActor23->SetVisibility(effectiveVisible ? 1 : 0);
    }
    if (measurement.lineActor34) {
        measurement.lineActor34->SetVisibility(effectiveVisible ? 1 : 0);
    }
    if (measurement.helperPlaneActor1) {
        measurement.helperPlaneActor1->SetVisibility(effectiveVisible ? 1 : 0);
    }
    if (measurement.helperPlaneActor2) {
        measurement.helperPlaneActor2->SetVisibility(effectiveVisible ? 1 : 0);
    }
    if (measurement.helperArcActor) {
        measurement.helperArcActor->SetVisibility(effectiveVisible ? 1 : 0);
    }
    if (measurement.textActor) {
        measurement.textActor->SetVisibility(effectiveVisible ? 1 : 0);
    }
}

void AtomsTemplate::applyCenterMeasurementVisibility(CenterMeasurement& measurement) {
    const bool effectiveVisible = !m_MeasurementVisibilitySuppressedByBZ &&
        measurement.visible &&
        IsStructureVisible(measurement.structureId);
    if (measurement.centerBackgroundCircleActor) {
        measurement.centerBackgroundCircleActor->SetVisibility(effectiveVisible ? 1 : 0);
    }
    if (measurement.centerPlusTextActor) {
        measurement.centerPlusTextActor->SetVisibility(effectiveVisible ? 1 : 0);
    }
    if (measurement.centerCoordinateTextActor) {
        measurement.centerCoordinateTextActor->SetVisibility(effectiveVisible ? 1 : 0);
    }
    for (auto& actor : measurement.selectedAtomBackgroundCircleActors) {
        if (actor) {
            actor->SetVisibility(effectiveVisible ? 1 : 0);
        }
    }
    for (auto& actor : measurement.selectedAtomPlusTextActors) {
        if (actor) {
            actor->SetVisibility(effectiveVisible ? 1 : 0);
        }
    }
}

void AtomsTemplate::setMeasurementVisibilitySuppressedByBZ(bool suppressed) {
    if (m_MeasurementVisibilitySuppressedByBZ == suppressed) {
        return;
    }
    m_MeasurementVisibilitySuppressedByBZ = suppressed;
    for (auto& measurement : m_DistanceMeasurements) {
        applyDistanceMeasurementVisibility(measurement);
    }
    for (auto& measurement : m_AngleMeasurements) {
        applyAngleMeasurementVisibility(measurement);
    }
    for (auto& measurement : m_DihedralMeasurements) {
        applyDihedralMeasurementVisibility(measurement);
    }
    for (auto& measurement : m_CenterMeasurements) {
        applyCenterMeasurementVisibility(measurement);
    }
    syncMeasurementPickVisuals();
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::removeDistanceMeasurementActors(DistanceMeasurement& measurement) {
    if (measurement.lineActor) {
        VtkViewer::Instance().RemoveMeasurementOverlayActor(measurement.lineActor);
        measurement.lineActor = nullptr;
    }
    if (measurement.textActor) {
        VtkViewer::Instance().RemoveActor2D(measurement.textActor);
        measurement.textActor = nullptr;
    }
}

void AtomsTemplate::removeAngleMeasurementActors(AngleMeasurement& measurement) {
    if (measurement.lineActor12) {
        VtkViewer::Instance().RemoveMeasurementOverlayActor(measurement.lineActor12);
        measurement.lineActor12 = nullptr;
    }
    if (measurement.lineActor23) {
        VtkViewer::Instance().RemoveMeasurementOverlayActor(measurement.lineActor23);
        measurement.lineActor23 = nullptr;
    }
    if (measurement.arcActor) {
        VtkViewer::Instance().RemoveMeasurementOverlayActor(measurement.arcActor);
        measurement.arcActor = nullptr;
    }
    if (measurement.textActor) {
        VtkViewer::Instance().RemoveActor2D(measurement.textActor);
        measurement.textActor = nullptr;
    }
}

void AtomsTemplate::removeDihedralMeasurementActors(DihedralMeasurement& measurement) {
    if (measurement.lineActor12) {
        VtkViewer::Instance().RemoveMeasurementOverlayActor(measurement.lineActor12);
        measurement.lineActor12 = nullptr;
    }
    if (measurement.lineActor23) {
        VtkViewer::Instance().RemoveMeasurementOverlayActor(measurement.lineActor23);
        measurement.lineActor23 = nullptr;
    }
    if (measurement.lineActor34) {
        VtkViewer::Instance().RemoveMeasurementOverlayActor(measurement.lineActor34);
        measurement.lineActor34 = nullptr;
    }
    if (measurement.helperPlaneActor1) {
        VtkViewer::Instance().RemoveActor(measurement.helperPlaneActor1);
        measurement.helperPlaneActor1 = nullptr;
    }
    if (measurement.helperPlaneActor2) {
        VtkViewer::Instance().RemoveActor(measurement.helperPlaneActor2);
        measurement.helperPlaneActor2 = nullptr;
    }
    if (measurement.helperArcActor) {
        VtkViewer::Instance().RemoveMeasurementOverlayActor(measurement.helperArcActor);
        measurement.helperArcActor = nullptr;
    }
    if (measurement.textActor) {
        VtkViewer::Instance().RemoveActor2D(measurement.textActor);
        measurement.textActor = nullptr;
    }
}

void AtomsTemplate::removeCenterMeasurementActors(CenterMeasurement& measurement) {
    if (measurement.centerBackgroundCircleActor) {
        VtkViewer::Instance().RemoveActor2D(measurement.centerBackgroundCircleActor);
        measurement.centerBackgroundCircleActor = nullptr;
    }
    if (measurement.centerPlusTextActor) {
        VtkViewer::Instance().RemoveActor2D(measurement.centerPlusTextActor);
        measurement.centerPlusTextActor = nullptr;
    }
    if (measurement.centerCoordinateTextActor) {
        VtkViewer::Instance().RemoveActor2D(measurement.centerCoordinateTextActor);
        measurement.centerCoordinateTextActor = nullptr;
    }
    for (auto& actor : measurement.selectedAtomBackgroundCircleActors) {
        if (!actor) {
            continue;
        }
        VtkViewer::Instance().RemoveActor2D(actor);
        actor = nullptr;
    }
    measurement.selectedAtomBackgroundCircleActors.clear();
    for (auto& actor : measurement.selectedAtomPlusTextActors) {
        if (!actor) {
            continue;
        }
        VtkViewer::Instance().RemoveActor2D(actor);
        actor = nullptr;
    }
    measurement.selectedAtomPlusTextActors.clear();
    measurement.selectedAtomPlusBaseFontSizes.clear();
}

void AtomsTemplate::clearAllDistanceMeasurements() {
    for (auto& measurement : m_DistanceMeasurements) {
        removeDistanceMeasurementActors(measurement);
    }
    m_DistanceMeasurements.clear();
    m_MeasurementPickedAtomIds.clear();
    clearMeasurementPickVisuals();
    if (m_AngleMeasurements.empty() &&
        m_DihedralMeasurements.empty() &&
        m_CenterMeasurements.empty()) {
        m_NextMeasurementId = 1;
        m_NextCenterMarkerStyleIndex = 0;
    }
}

void AtomsTemplate::clearAllAngleMeasurements() {
    for (auto& measurement : m_AngleMeasurements) {
        removeAngleMeasurementActors(measurement);
    }
    m_AngleMeasurements.clear();
    m_MeasurementPickedAtomIds.clear();
    clearMeasurementPickVisuals();
    if (m_DistanceMeasurements.empty() &&
        m_DihedralMeasurements.empty() &&
        m_CenterMeasurements.empty()) {
        m_NextMeasurementId = 1;
        m_NextCenterMarkerStyleIndex = 0;
    }
}

void AtomsTemplate::clearAllDihedralMeasurements() {
    for (auto& measurement : m_DihedralMeasurements) {
        removeDihedralMeasurementActors(measurement);
    }
    m_DihedralMeasurements.clear();
    m_MeasurementPickedAtomIds.clear();
    clearMeasurementPickVisuals();
    if (m_DistanceMeasurements.empty() &&
        m_AngleMeasurements.empty() &&
        m_CenterMeasurements.empty()) {
        m_NextMeasurementId = 1;
        m_NextCenterMarkerStyleIndex = 0;
    }
}

void AtomsTemplate::clearAllCenterMeasurements() {
    for (auto& measurement : m_CenterMeasurements) {
        removeCenterMeasurementActors(measurement);
    }
    m_CenterMeasurements.clear();
    m_MeasurementPickedAtomIds.clear();
    clearMeasurementPickVisuals();
    if (m_DistanceMeasurements.empty() &&
        m_AngleMeasurements.empty() &&
        m_DihedralMeasurements.empty()) {
        m_NextMeasurementId = 1;
        m_NextCenterMarkerStyleIndex = 0;
    }
}

void AtomsTemplate::removeDistanceMeasurementsByStructure(int32_t structureId) {
    if (structureId < 0) {
        return;
    }
    m_DistanceMeasurements.erase(
        std::remove_if(
            m_DistanceMeasurements.begin(),
            m_DistanceMeasurements.end(),
            [&](DistanceMeasurement& measurement) {
                if (measurement.structureId != structureId) {
                    return false;
                }
                removeDistanceMeasurementActors(measurement);
                return true;
            }),
        m_DistanceMeasurements.end());
}

void AtomsTemplate::removeAngleMeasurementsByStructure(int32_t structureId) {
    if (structureId < 0) {
        return;
    }
    m_AngleMeasurements.erase(
        std::remove_if(
            m_AngleMeasurements.begin(),
            m_AngleMeasurements.end(),
            [&](AngleMeasurement& measurement) {
                if (measurement.structureId != structureId) {
                    return false;
                }
                removeAngleMeasurementActors(measurement);
                return true;
            }),
        m_AngleMeasurements.end());
}

void AtomsTemplate::removeDihedralMeasurementsByStructure(int32_t structureId) {
    if (structureId < 0) {
        return;
    }
    m_DihedralMeasurements.erase(
        std::remove_if(
            m_DihedralMeasurements.begin(),
            m_DihedralMeasurements.end(),
            [&](DihedralMeasurement& measurement) {
                if (measurement.structureId != structureId) {
                    return false;
                }
                removeDihedralMeasurementActors(measurement);
                return true;
            }),
        m_DihedralMeasurements.end());
}

void AtomsTemplate::removeCenterMeasurementsByStructure(int32_t structureId) {
    if (structureId < 0) {
        return;
    }
    m_CenterMeasurements.erase(
        std::remove_if(
            m_CenterMeasurements.begin(),
            m_CenterMeasurements.end(),
            [&](CenterMeasurement& measurement) {
                if (measurement.structureId != structureId) {
                    return false;
                }
                removeCenterMeasurementActors(measurement);
                return true;
            }),
        m_CenterMeasurements.end());
}

void AtomsTemplate::pruneInvalidDistanceMeasurements() {
    // 1) pending pick이 삭제된 atom을 참조하면 pick 목록을 비운다.
    if (!m_MeasurementPickedAtomIds.empty()) {
        bool allPickedValid = true;
        for (uint32_t pickedAtomId : m_MeasurementPickedAtomIds) {
            const atoms::domain::AtomInfo* atom = findAtomById(pickedAtomId);
            if (!atom || atom->structureId < 0) {
                allPickedValid = false;
                break;
            }
        }
        if (!allPickedValid) {
            m_MeasurementPickedAtomIds.clear();
        }
    }

    // 2) 저장된 endpoint가 없거나 structure가 달라진 measurement actor를 제거한다.
    m_DistanceMeasurements.erase(
        std::remove_if(
            m_DistanceMeasurements.begin(),
            m_DistanceMeasurements.end(),
            [&](DistanceMeasurement& measurement) {
                const atoms::domain::AtomInfo* atom1 = findAtomById(measurement.atomId1);
                const atoms::domain::AtomInfo* atom2 = findAtomById(measurement.atomId2);
                const bool invalid = (!atom1 || !atom2 ||
                                      measurement.structureId < 0 ||
                                      atom1->structureId != measurement.structureId ||
                                      atom2->structureId != measurement.structureId);
                if (invalid) {
                    removeDistanceMeasurementActors(measurement);
                }
                return invalid;
            }),
        m_DistanceMeasurements.end());
}

void AtomsTemplate::pruneInvalidAngleMeasurements() {
    m_AngleMeasurements.erase(
        std::remove_if(
            m_AngleMeasurements.begin(),
            m_AngleMeasurements.end(),
            [&](AngleMeasurement& measurement) {
                const atoms::domain::AtomInfo* atom1 = findAtomById(measurement.atomId1);
                const atoms::domain::AtomInfo* atom2 = findAtomById(measurement.atomId2);
                const atoms::domain::AtomInfo* atom3 = findAtomById(measurement.atomId3);
                const bool invalid = (!atom1 || !atom2 || !atom3 ||
                                      measurement.structureId < 0 ||
                                      atom1->structureId != measurement.structureId ||
                                      atom2->structureId != measurement.structureId ||
                                      atom3->structureId != measurement.structureId);
                if (invalid) {
                    removeAngleMeasurementActors(measurement);
                }
                return invalid;
            }),
        m_AngleMeasurements.end());
}

void AtomsTemplate::pruneInvalidDihedralMeasurements() {
    m_DihedralMeasurements.erase(
        std::remove_if(
            m_DihedralMeasurements.begin(),
            m_DihedralMeasurements.end(),
            [&](DihedralMeasurement& measurement) {
                const atoms::domain::AtomInfo* atom1 = findAtomById(measurement.atomId1);
                const atoms::domain::AtomInfo* atom2 = findAtomById(measurement.atomId2);
                const atoms::domain::AtomInfo* atom3 = findAtomById(measurement.atomId3);
                const atoms::domain::AtomInfo* atom4 = findAtomById(measurement.atomId4);
                const bool invalid = (!atom1 || !atom2 || !atom3 || !atom4 ||
                                      measurement.structureId < 0 ||
                                      atom1->structureId != measurement.structureId ||
                                      atom2->structureId != measurement.structureId ||
                                      atom3->structureId != measurement.structureId ||
                                      atom4->structureId != measurement.structureId);
                if (invalid) {
                    removeDihedralMeasurementActors(measurement);
                }
                return invalid;
            }),
        m_DihedralMeasurements.end());
}

void AtomsTemplate::pruneInvalidCenterMeasurements() {
    // center measurement는 2개 이상의 atom과 동일 structure 조건을 유지해야 한다.
    m_CenterMeasurements.erase(
        std::remove_if(
            m_CenterMeasurements.begin(),
            m_CenterMeasurements.end(),
            [&](CenterMeasurement& measurement) {
                if (measurement.structureId < 0 || measurement.atomIds.size() < 2) {
                    removeCenterMeasurementActors(measurement);
                    return true;
                }

                for (uint32_t atomId : measurement.atomIds) {
                    const atoms::domain::AtomInfo* atom = findAtomById(atomId);
                    if (!atom || atom->structureId != measurement.structureId) {
                        removeCenterMeasurementActors(measurement);
                        return true;
                    }
                }
                return false;
            }),
        m_CenterMeasurements.end());
}

std::vector<AtomsTemplate::MeasurementListItem>
AtomsTemplate::GetMeasurementsForStructure(int32_t structureId) {
    // 1) list를 만들기 전에 삭제된 atom을 참조하는 measurement를 제거한다.
    pruneInvalidDistanceMeasurements();
    pruneInvalidAngleMeasurements();
    pruneInvalidDihedralMeasurements();
    pruneInvalidCenterMeasurements();

    std::vector<MeasurementListItem> items;
    items.reserve(
        m_DistanceMeasurements.size() +
        m_AngleMeasurements.size() +
        m_DihedralMeasurements.size() +
        m_CenterMeasurements.size());

    // 2) 각 measurement container를 공통 list item 형식으로 합친다.
    for (const auto& measurement : m_DistanceMeasurements) {
        if (measurement.structureId != structureId) {
            continue;
        }
        MeasurementListItem item;
        item.id = measurement.id;
        item.type = MeasurementType::Distance;
        item.displayName = measurement.displayName;
        item.visible = measurement.visible;
        items.push_back(std::move(item));
    }
    for (const auto& measurement : m_AngleMeasurements) {
        if (measurement.structureId != structureId) {
            continue;
        }
        MeasurementListItem item;
        item.id = measurement.id;
        item.type = MeasurementType::Angle;
        item.displayName = measurement.displayName;
        item.visible = measurement.visible;
        items.push_back(std::move(item));
    }
    for (const auto& measurement : m_DihedralMeasurements) {
        if (measurement.structureId != structureId) {
            continue;
        }
        MeasurementListItem item;
        item.id = measurement.id;
        item.type = MeasurementType::Dihedral;
        item.displayName = measurement.displayName;
        item.visible = measurement.visible;
        items.push_back(std::move(item));
    }
    for (const auto& measurement : m_CenterMeasurements) {
        if (measurement.structureId != structureId) {
            continue;
        }
        MeasurementListItem item;
        item.id = measurement.id;
        item.type = measurement.type;
        item.displayName = measurement.displayName;
        item.visible = measurement.visible;
        items.push_back(std::move(item));
    }

    // 3) UI 표시 순서가 안정적이도록 id 기준으로 정렬한다.
    std::sort(items.begin(), items.end(), [](const MeasurementListItem& lhs, const MeasurementListItem& rhs) {
        return lhs.id < rhs.id;
    });
    return items;
}

void AtomsTemplate::SetMeasurementVisible(uint32_t measurementId, bool visible) {
    for (auto& measurement : m_DistanceMeasurements) {
        if (measurement.id != measurementId) {
            continue;
        }
        measurement.visible = visible;
        applyDistanceMeasurementVisibility(measurement);
        VtkViewer::Instance().RequestRender();
        return;
    }
    for (auto& measurement : m_AngleMeasurements) {
        if (measurement.id != measurementId) {
            continue;
        }
        measurement.visible = visible;
        applyAngleMeasurementVisibility(measurement);
        VtkViewer::Instance().RequestRender();
        return;
    }
    for (auto& measurement : m_DihedralMeasurements) {
        if (measurement.id != measurementId) {
            continue;
        }
        measurement.visible = visible;
        applyDihedralMeasurementVisibility(measurement);
        VtkViewer::Instance().RequestRender();
        return;
    }
    for (auto& measurement : m_CenterMeasurements) {
        if (measurement.id != measurementId) {
            continue;
        }
        measurement.visible = visible;
        applyCenterMeasurementVisibility(measurement);
        VtkViewer::Instance().RequestRender();
        return;
    }
}

void AtomsTemplate::RemoveMeasurement(uint32_t measurementId) {
    // 1) distance measurement는 가장 먼저 검색하고 actor 제거 후 container에서 삭제한다.
    auto distanceIt = std::find_if(
        m_DistanceMeasurements.begin(),
        m_DistanceMeasurements.end(),
        [&](const DistanceMeasurement& measurement) {
            return measurement.id == measurementId;
        });
    if (distanceIt != m_DistanceMeasurements.end()) {
        removeDistanceMeasurementActors(*distanceIt);
        m_DistanceMeasurements.erase(distanceIt);
        VtkViewer::Instance().RequestRender();
        return;
    }

    // 2) angle이 아니면 dihedral, center 순으로 같은 id를 찾는다.
    auto angleIt = std::find_if(
        m_AngleMeasurements.begin(),
        m_AngleMeasurements.end(),
        [&](const AngleMeasurement& measurement) {
            return measurement.id == measurementId;
        });
    if (angleIt == m_AngleMeasurements.end()) {
        auto dihedralIt = std::find_if(
            m_DihedralMeasurements.begin(),
            m_DihedralMeasurements.end(),
            [&](const DihedralMeasurement& measurement) {
                return measurement.id == measurementId;
            });
        if (dihedralIt != m_DihedralMeasurements.end()) {
            removeDihedralMeasurementActors(*dihedralIt);
            m_DihedralMeasurements.erase(dihedralIt);
            VtkViewer::Instance().RequestRender();
            return;
        }

        auto centerIt = std::find_if(
            m_CenterMeasurements.begin(),
            m_CenterMeasurements.end(),
            [&](const CenterMeasurement& measurement) {
                return measurement.id == measurementId;
            });
        if (centerIt == m_CenterMeasurements.end()) {
            return;
        }
        removeCenterMeasurementActors(*centerIt);
        m_CenterMeasurements.erase(centerIt);
        VtkViewer::Instance().RequestRender();
        return;
    }

    // 3) angle measurement 삭제 경로.
    removeAngleMeasurementActors(*angleIt);
    m_AngleMeasurements.erase(angleIt);
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::RemoveMeasurementsByStructure(int32_t structureId) {
    if (structureId < 0) {
        return;
    }

    // 1) structure 제거/숨김 경로에서 타입별 actor와 state를 모두 삭제한다.
    removeDihedralMeasurementsByStructure(structureId);
    removeAngleMeasurementsByStructure(structureId);
    removeDistanceMeasurementsByStructure(structureId);
    removeCenterMeasurementsByStructure(structureId);

    // 2) measurement가 완전히 비면 id/style 순번을 초기 상태로 되돌린다.
    if (m_DistanceMeasurements.empty() &&
        m_AngleMeasurements.empty() &&
        m_DihedralMeasurements.empty() &&
        m_CenterMeasurements.empty()) {
        m_NextMeasurementId = 1;
        m_NextCenterMarkerStyleIndex = 0;
    }
    VtkViewer::Instance().RequestRender();
}

std::vector<AtomsTemplate::DistanceMeasurementListItem>
AtomsTemplate::GetDistanceMeasurementsForStructure(int32_t structureId) {
    pruneInvalidDistanceMeasurements();

    std::vector<DistanceMeasurementListItem> items;
    for (const auto& measurement : m_DistanceMeasurements) {
        if (measurement.structureId != structureId) {
            continue;
        }
        DistanceMeasurementListItem item;
        item.id = measurement.id;
        item.displayName = measurement.displayName;
        item.visible = measurement.visible;
        items.push_back(std::move(item));
    }
    return items;
}

void AtomsTemplate::SetDistanceMeasurementVisible(uint32_t measurementId, bool visible) {
    SetMeasurementVisible(measurementId, visible);
}

void AtomsTemplate::RemoveDistanceMeasurement(uint32_t measurementId) {
    RemoveMeasurement(measurementId);
}


bool AtomsTemplate::LoadChgcarFile(const std::string& filePath) {
    SPDLOG_INFO("Loading CHGCAR file: {}", filePath);

    auto result = atoms::infrastructure::ChgcarParser::parse(filePath);
    return LoadChgcarParsedData(result);
}

bool AtomsTemplate::LoadChgcarParsedData(const atoms::infrastructure::ChgcarParser::ParseResult& result) {
    if (!result.success) {
        SPDLOG_ERROR("Failed to parse CHGCAR: {}", result.errorMessage);
        return false;
    }

    // 1) atom/cell/mesh 적용 중 renderer update를 batch로 묶는다.
    BatchGuard guard = createBatchGuard();


    // 2) CHGCAR lattice를 domain cellInfo와 cell manager에 동기화한다.
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            cellInfo.matrix[i][j] = result.lattice[i][j];
        }
    }
    cellInfo.modified = true;
    cellInfo.hasCell = true;
    atoms::domain::calculateInverseMatrix(cellInfo.matrix, cellInfo.invmatrix);
    atoms::domain::setCellMatrix(result.lattice);
 
    
    // 3) unit cell actor를 만든다.
    createUnitCell(result.lattice);
    
    // 4) element/count/position 배열을 atom domain state와 renderer group으로 변환한다.
    int atomIndex = 0;
    std::vector<uint32_t> newAtomIds;
    for (size_t elemIdx = 0; elemIdx < result.elements.size(); ++elemIdx) {
        const std::string& symbol = result.elements[elemIdx];
        int count = result.atomCounts[elemIdx];
        
        // ElementDatabase에서 정보 가져오기
        float radius = 1.0f;
        atoms::domain::Color4f color = {0.5f, 0.5f, 0.5f, 1.0f};
        
        if (m_elementDB) {
            const auto* elemInfo = m_elementDB->getElementInfo(symbol);
            if (elemInfo) {
                radius = elemInfo->covalentRadius;
                color = elemInfo->defaultColor;
            } else {
                // ElementDatabase에 상세 정보가 없으면 기본 fallback API를 사용한다.
                radius = m_elementDB->getDefaultRadius(symbol);
                color = m_elementDB->getDefaultColor(symbol);
            }
        }
        
        for (int i = 0; i < count; ++i) {
            const auto& pos = result.positions[atomIndex];
            
            float cartPos[3];
            if (result.isDirect) {
                // Direct(분수) 좌표 -> Cartesian 변환
                atoms::domain::fractionalToCartesian(pos.data(), cartPos, result.lattice);
            } else {
                cartPos[0] = pos[0];
                cartPos[1] = pos[1];
                cartPos[2] = pos[2];
            }
            
            createAtomSphere(symbol.c_str(), color, radius, cartPos, 
                            atoms::domain::AtomType::ORIGINAL);
            if (!atoms::domain::createdAtoms.empty()) {
                newAtomIds.push_back(atoms::domain::createdAtoms.back().id);
            }
            
            atomIndex++;
        }
    }
    
    // 5) 이번 CHGCAR import로 추가된 atom만 대상으로 bond를 생성한다.
    if (!newAtomIds.empty()) {
        createBondsForAtoms(newAtomIds, true, false, false);
    }
    
    // 6) cell actor는 CHGCAR structure와 함께 기본 표시한다.
    setCellVisible(true);
    
    // 7) volumetric block이 없고 density만 있으면 단일 charge block으로 정규화한다.
    std::vector<atoms::infrastructure::ChgcarParser::VolumetricBlock> blocks = result.volumetricBlocks;
    if (blocks.empty() && !result.density.empty()) {
        atoms::infrastructure::ChgcarParser::VolumetricBlock block;
        block.label = "charge";
        block.gridShape = result.gridShape;
        block.density = result.density;
        block.minValue = result.minValue;
        block.maxValue = result.maxValue;
        blocks.push_back(std::move(block));
    }

    if (!blocks.empty()) {
        // 8) 기존 charge density mesh/UI state를 지우고 CHGCAR block별 grid mesh를 등록한다.
        ClearChargeDensity();

        MeshManager& meshManager = MeshManager::Instance();
        const int32_t parentId = m_CurrentStructureId >= 0 ? m_CurrentStructureId : 0;
        std::vector<atoms::ui::ChargeDensityUI::GridDataEntry> gridEntries;
        bool createdAnyGridMesh = false;
        std::string firstGridName;

        for (size_t blockIndex = 0; blockIndex < blocks.size(); ++blockIndex) {
            // 9) 각 volumetric block은 surface/volume용 VTK dataset과 UI grid entry를 함께 만든다.
            const auto& block = blocks[blockIndex];
            if (block.density.empty()) {
                continue;
            }

            std::string gridName = block.label;
            if (gridName.empty()) {
                gridName = "noname_";
                if (blockIndex + 1 < 10) {
                    gridName += "0";
                }
                gridName += std::to_string(blockIndex + 1);
            }

            auto blockResult = createChgcarBlockResult(result, block);
            vtkSmartPointer<vtkDataSet> surfaceDataSet;
            vtkSmartPointer<vtkDataSet> mediumSurfaceDataSet;
            vtkSmartPointer<vtkDataSet> lowSurfaceDataSet;
            vtkSmartPointer<vtkDataSet> volumeDataSet;
            vtkSmartPointer<vtkDataSet> mediumVolumeDataSet;
            vtkSmartPointer<vtkDataSet> lowVolumeDataSet;

            if (createChgcarDataSets(blockResult, surfaceDataSet, volumeDataSet)) {
                const auto mediumResult = createDownsampledChgcarResult(blockResult, 2);
                if (!isSameGridShape(blockResult, mediumResult)) {
                    createChgcarDataSets(mediumResult, mediumSurfaceDataSet, mediumVolumeDataSet);
                }

                const auto lowResult = createDownsampledChgcarResult(blockResult, 4);
                if (!isSameGridShape(blockResult, lowResult)) {
                    createChgcarDataSets(lowResult, lowSurfaceDataSet, lowVolumeDataSet);
                }
            }

            if (!surfaceDataSet) {
                SPDLOG_ERROR("Failed to create CHGCAR grid data set for '{}'", gridName);
                return false;
            }

            Mesh* mesh = meshManager.InsertMesh(gridName.c_str(), nullptr, nullptr, surfaceDataSet, parentId);
            if (!mesh) {
                SPDLOG_ERROR("Failed to create CHGCAR grid mesh for '{}'", gridName);
                return false;
            }

            mesh->SetVolumeQualityDataSets(surfaceDataSet, mediumSurfaceDataSet, lowSurfaceDataSet,
                                           volumeDataSet, mediumVolumeDataSet, lowVolumeDataSet);
            mesh->SetVolumeMeshVisibility(IsStructureVisible(parentId));
            SetChargeDensityAdvancedGridVisible(mesh->GetId(), false, false);
            SetChargeDensityAdvancedGridVisible(mesh->GetId(), true, false);

            if (!createdAnyGridMesh) {
                m_ChargeDensityVolumeMeshId = mesh->GetId();
                firstGridName = gridName;
                createdAnyGridMesh = true;
            }

            auto gridEntry = createChgcarGridDataEntry(blockResult, gridName);
            if (gridEntry.values.empty()) {
                SPDLOG_ERROR("Failed to create CHGCAR grid data entry for '{}'", gridName);
                return false;
            }
            gridEntries.push_back(std::move(gridEntry));
        }

        // 10) UI가 선택할 grid entry와 ModelTree child mesh가 모두 생성되었는지 확인한다.
        if (!createdAnyGridMesh || gridEntries.empty()) {
            SPDLOG_ERROR("Failed to create CHGCAR grid mesh");
            return false;
        }

        // 11) ChargeDensityUI를 첫 grid로 초기화하고 structure visibility와 연결한다.
        if (m_chargeDensityUI) {
            m_chargeDensityUI->setGridDataEntries(std::move(gridEntries));
            if (!firstGridName.empty() &&
                (!m_chargeDensityUI->isLoadedFromGrid() ||
                 m_chargeDensityUI->getLoadedDataName() != firstGridName)) {
                if (!m_chargeDensityUI->selectSimpleGridByName(firstGridName)) {
                    SPDLOG_ERROR("Failed to load CHGCAR grid data entry '{}'", firstGridName);
                    return false;
                }
            }

            SetChargeDensityStructureId(m_CurrentStructureId);
            const bool structureVisible = IsStructureVisible(m_CurrentStructureId);
            m_chargeDensityUI->setStructureVisible(structureVisible);
        }
    }

    applyChargeDensityViewType();

    SPDLOG_INFO("CHGCAR loaded: {} atoms, {}x{}x{} grid",
                atomIndex, result.gridShape[0], result.gridShape[1], result.gridShape[2]);

    return true;
}

void AtomsTemplate::ClearChargeDensity() {
    // 1) UI 내부 simple/slice grid state를 먼저 비운다.
    if (m_chargeDensityUI) {
        m_chargeDensityUI->clear();
    }
    m_ActiveChargeDensityGridMeshId = -1;

    // 2) 현재 charge density structure 아래에 등록된 volume mesh child를 수집한다.
    MeshManager& meshManager = MeshManager::Instance();
    std::vector<int32_t> gridMeshIds;
    if (m_ChargeDensityStructureId >= 0 && meshManager.GetMeshTree()) {
        const TreeNode* structureNode = meshManager.GetMeshTree()->GetTreeNodeById(m_ChargeDensityStructureId);
        if (structureNode) {
            const TreeNode* child = structureNode->GetLeftChild();
            while (child) {
                const int32_t childId = child->GetId();
                const Mesh* mesh = meshManager.GetMeshById(childId);
                if (mesh && !mesh->IsXsfStructure() && mesh->GetVolumeMeshActor()) {
                    gridMeshIds.push_back(childId);
                }
                child = child->GetRightSibling();
            }
        }
    }

    if (m_ChargeDensityVolumeMeshId >= 0 &&
        std::find(gridMeshIds.begin(), gridMeshIds.end(), m_ChargeDensityVolumeMeshId) == gridMeshIds.end()) {
        gridMeshIds.push_back(m_ChargeDensityVolumeMeshId);
    }

    // 3) MeshManager에서 grid mesh를 제거하고 facade의 id cache를 초기화한다.
    for (int32_t meshId : gridMeshIds) {
        meshManager.DeleteMesh(meshId);
    }

    m_ChargeDensityVolumeMeshId = -1;
    m_ChargeDensityStructureId = -1;
}

bool AtomsTemplate::HasChargeDensity() const {
    return m_chargeDensityUI && m_chargeDensityUI->hasData();
}

bool AtomsTemplate::IsChargeDensityVisible() const {
    if (!m_chargeDensityUI) return false;
    return m_chargeDensityUI->isAnyIsosurfaceVisible();
}

void AtomsTemplate::SetChargeDensityVisible(bool visible) {
    if (m_chargeDensityUI) {
        if (visible) {
            m_chargeDensityUI->setAllSimpleGridVisible(true);
            m_chargeDensityUI->setIsosurfaceVisible(true);
            m_chargeDensityUI->setMultipleIsosurfacesVisible(false);
        } else {
            m_chargeDensityUI->setAllSimpleGridVisible(false);
            m_chargeDensityUI->setIsosurfaceVisible(false);
            m_chargeDensityUI->setMultipleIsosurfacesVisible(false);
        }
    }
}

bool AtomsTemplate::IsChargeDensitySimpleViewActive() const {
    return m_ChargeDensityViewType == ChargeDensityViewType::Simple;
}

void AtomsTemplate::SyncChargeDensityViewTypeState() {
    applyChargeDensityViewType();
}

void AtomsTemplate::SetChargeDensityStructureId(int32_t id) {
    if (id < 0) {
        m_ChargeDensityStructureId = -1;
        return;
    }
    m_ChargeDensityStructureId = id;
    if (m_chargeDensityUI) {
        m_chargeDensityUI->setStructureVisible(IsStructureVisible(id));
    }
    applyChargeDensityViewType();
}

void AtomsTemplate::RegisterStructure(int32_t id, const std::string& name) {
    if (id < 0) {
        return;
    }
    StructureEntry entry;
    entry.id = id;
    entry.name = name;
    entry.visible = true;
    m_Structures[id] = entry;
    m_StructureBondsVisible[id] = true;
    m_CurrentStructureId = id;
}

void AtomsTemplate::RemoveStructure(int32_t id) {
    auto it = m_Structures.find(id);
    if (it == m_Structures.end()) {
        return;
    }

    // 1) structure id를 참조하는 overlay/measurement actor를 먼저 제거한다.
    removeDihedralMeasurementsByStructure(id);
    removeAngleMeasurementsByStructure(id);
    removeDistanceMeasurementsByStructure(id);
    removeCenterMeasurementsByStructure(id);

    // 2) registry, per-structure bond visibility, unit cell actor/state를 정리한다.
    m_Structures.erase(it);
    m_StructureBondsVisible.erase(id);
    auto cellIt = m_UnitCells.find(id);
    if (cellIt != m_UnitCells.end()) {
        if (m_vtkRenderer) {
            m_vtkRenderer->clearUnitCell(id);
        }
        m_UnitCells.erase(cellIt);
    }
    if (m_CurrentStructureId == id) {
        m_CurrentStructureId = -1;
        atoms::domain::setCellVisible(false);
        cellInfo.hasCell = false;
    }

    if (m_ChargeDensityStructureId == id) {
        ClearChargeDensity();
    }

    // 3) 제거 전 atom 배열을 보존해 legacy index 기반 bond를 id로 해석할 수 있게 한다.
    std::vector<atoms::domain::AtomInfo> oldCreated = createdAtoms;
    std::vector<atoms::domain::AtomInfo> oldSurrounding = surroundingAtoms;

    // 4) 제거 대상 atom id를 모으고 id 기반 visibility override를 삭제한다.
    std::unordered_set<uint32_t> removedAtomIds;
    for (const auto& atom : oldCreated) {
        if (atom.structureId == id) {
            removedAtomIds.insert(atom.id);
        }
    }
    for (const auto& atom : oldSurrounding) {
        if (atom.structureId == id) {
            removedAtomIds.insert(atom.id);
        }
    }
    for (uint32_t atomId : removedAtomIds) {
        m_AtomVisibilityById.erase(atomId);
        m_AtomLabelVisibilityById.erase(atomId);
    }

    createdAtoms.erase(std::remove_if(createdAtoms.begin(), createdAtoms.end(), [id](const atoms::domain::AtomInfo& atom) {
        return atom.structureId == id;
    }), createdAtoms.end());
    surroundingAtoms.erase(std::remove_if(surroundingAtoms.begin(), surroundingAtoms.end(), [id](const atoms::domain::AtomInfo& atom) {
        return atom.structureId == id;
    }), surroundingAtoms.end());

    // 5) 남은 atom의 새 container index를 만들고 atomGroups의 transform/color/id 배열을 압축한다.
    std::unordered_map<uint32_t, int> newCreatedIndex;
    std::unordered_map<uint32_t, int> newSurroundingIndex;
    for (size_t i = 0; i < createdAtoms.size(); ++i) {
        newCreatedIndex[createdAtoms[i].id] = static_cast<int>(i);
    }
    for (size_t i = 0; i < surroundingAtoms.size(); ++i) {
        newSurroundingIndex[surroundingAtoms[i].id] = static_cast<int>(i);
    }

    for (auto itGroup = atomGroups.begin(); itGroup != atomGroups.end(); ) {
        auto& group = itGroup->second;
        std::vector<vtkSmartPointer<vtkTransform>> transforms;
        std::vector<atoms::domain::Color4f> colors;
        std::vector<uint32_t> atomIds;
        std::vector<atoms::domain::AtomType> atomTypes;
        std::vector<size_t> originalIndices;

        for (size_t i = 0; i < group.atomIds.size(); ++i) {
            uint32_t atomId = group.atomIds[i];
            if (removedAtomIds.find(atomId) != removedAtomIds.end()) {
                continue;
            }
            transforms.push_back(group.transforms[i]);
            colors.push_back(group.colors[i]);
            atomIds.push_back(atomId);
            atomTypes.push_back(group.atomTypes[i]);
            auto itCreated = newCreatedIndex.find(atomId);
            if (itCreated != newCreatedIndex.end()) {
                originalIndices.push_back(static_cast<size_t>(itCreated->second));
            } else {
                auto itSur = newSurroundingIndex.find(atomId);
                if (itSur != newSurroundingIndex.end()) {
                    originalIndices.push_back(static_cast<size_t>(itSur->second));
                } else {
                    originalIndices.push_back(SIZE_MAX);
                }
            }
        }

        group.transforms = std::move(transforms);
        group.colors = std::move(colors);
        group.atomIds = std::move(atomIds);
        group.atomTypes = std::move(atomTypes);
        group.originalIndices = std::move(originalIndices);

        if (group.atomIds.empty()) {
            if (m_vtkRenderer) {
                m_vtkRenderer->clearAtomGroupVTK(itGroup->first);
            }
            itGroup = atomGroups.erase(itGroup);
        } else {
            ++itGroup;
        }
    }

    // 6) legacy index-only bond가 남아 있을 수 있으므로 old container 기준으로 atom id를 복원한다.
    auto resolveAtomId = [&](int index, atoms::domain::BondType type) -> uint32_t {
        if (index >= 0) {
            if (type == atoms::domain::BondType::SURROUNDING) {
                if (index < static_cast<int>(oldSurrounding.size())) return oldSurrounding[index].id;
                if (index < static_cast<int>(oldCreated.size())) return oldCreated[index].id;
            } else {
                if (index < static_cast<int>(oldCreated.size())) return oldCreated[index].id;
                if (index < static_cast<int>(oldSurrounding.size())) return oldSurrounding[index].id;
            }
        } else {
            int s = -index - 1;
            if (s >= 0 && s < static_cast<int>(oldSurrounding.size())) return oldSurrounding[s].id;
        }
        return 0;
    };

    // 7) 제거 대상 bond id와 per-bond visibility override를 정리한다.
    std::unordered_set<uint32_t> removedBondIds;
    for (const auto& bond : createdBonds) {
        if (bond.structureId == id) {
            removedBondIds.insert(bond.id);
        }
    }
    for (const auto& bond : surroundingBonds) {
        if (bond.structureId == id) {
            removedBondIds.insert(bond.id);
        }
    }
    for (uint32_t bondId : removedBondIds) {
        m_BondVisibilityById.erase(bondId);
        m_BondLabelVisibilityById.erase(bondId);
    }

    createdBonds.erase(std::remove_if(createdBonds.begin(), createdBonds.end(), [id](const atoms::domain::BondInfo& bond) {
        return bond.structureId == id;
    }), createdBonds.end());
    surroundingBonds.erase(std::remove_if(surroundingBonds.begin(), surroundingBonds.end(), [id](const atoms::domain::BondInfo& bond) {
        return bond.structureId == id;
    }), surroundingBonds.end());

    // 8) 남은 bond의 endpoint index를 새 atom container index 기준으로 재계산한다.
    auto updateBondIndex = [&](atoms::domain::BondInfo& bond) {
        uint32_t atom1Id = bond.atom1Id != 0 ? bond.atom1Id : resolveAtomId(bond.atom1Index, bond.bondType);
        uint32_t atom2Id = bond.atom2Id != 0 ? bond.atom2Id : resolveAtomId(bond.atom2Index, bond.bondType);
        int newIdx1 = -1;
        int newIdx2 = -1;
        if (bond.bondType == atoms::domain::BondType::SURROUNDING) {
            auto it1 = newSurroundingIndex.find(atom1Id);
            auto it2 = newSurroundingIndex.find(atom2Id);
            if (it1 != newSurroundingIndex.end()) newIdx1 = it1->second;
            if (it2 != newSurroundingIndex.end()) newIdx2 = it2->second;
            if (newIdx1 == -1) {
                auto it1c = newCreatedIndex.find(atom1Id);
                if (it1c != newCreatedIndex.end()) newIdx1 = it1c->second;
            }
            if (newIdx2 == -1) {
                auto it2c = newCreatedIndex.find(atom2Id);
                if (it2c != newCreatedIndex.end()) newIdx2 = it2c->second;
            }
        } else {
            auto it1 = newCreatedIndex.find(atom1Id);
            auto it2 = newCreatedIndex.find(atom2Id);
            if (it1 != newCreatedIndex.end()) newIdx1 = it1->second;
            if (it2 != newCreatedIndex.end()) newIdx2 = it2->second;
            if (newIdx1 == -1) {
                auto it1s = newSurroundingIndex.find(atom1Id);
                if (it1s != newSurroundingIndex.end()) newIdx1 = -(it1s->second + 1);
            }
            if (newIdx2 == -1) {
                auto it2s = newSurroundingIndex.find(atom2Id);
                if (it2s != newSurroundingIndex.end()) newIdx2 = -(it2s->second + 1);
            }
        }
        bond.atom1Id = atom1Id;
        bond.atom2Id = atom2Id;
        bond.atom1Index = newIdx1;
        bond.atom2Index = newIdx2;
    };

    for (auto& bond : createdBonds) {
        updateBondIndex(bond);
    }
    for (auto& bond : surroundingBonds) {
        updateBondIndex(bond);
    }

    // 9) bondGroups의 instancing 배열에서 제거된 bond id를 제외한다.
    for (auto& [key, group] : bondGroups) {
        std::vector<vtkSmartPointer<vtkTransform>> transforms1;
        std::vector<vtkSmartPointer<vtkTransform>> transforms2;
        std::vector<atoms::domain::Color4f> colors1;
        std::vector<atoms::domain::Color4f> colors2;
        std::vector<uint32_t> bondIds;
        for (size_t i = 0; i < group.bondIds.size(); ++i) {
            uint32_t bondId = group.bondIds[i];
            if (removedBondIds.find(bondId) != removedBondIds.end()) {
                continue;
            }
            transforms1.push_back(group.transforms1[i]);
            transforms2.push_back(group.transforms2[i]);
            colors1.push_back(group.colors1[i]);
            colors2.push_back(group.colors2[i]);
            bondIds.push_back(bondId);
        }
        group.transforms1 = std::move(transforms1);
        group.transforms2 = std::move(transforms2);
        group.colors1 = std::move(colors1);
        group.colors2 = std::move(colors2);
        group.bondIds = std::move(bondIds);
    }

    // 10) renderer buffers, labels, measurement/selection visibility를 현재 domain state에 맞춘다.
    refreshRenderedGroups();
}

void AtomsTemplate::RemoveUnassignedData() {
    // 1) structure id가 아직 붙지 않은 import residue를 제거 대상으로 수집한다.
    std::vector<atoms::domain::AtomInfo> oldCreated = createdAtoms;
    std::vector<atoms::domain::AtomInfo> oldSurrounding = surroundingAtoms;

    std::unordered_set<uint32_t> removedAtomIds;
    for (const auto& atom : oldCreated) {
        if (atom.structureId < 0) {
            removedAtomIds.insert(atom.id);
        }
    }
    for (const auto& atom : oldSurrounding) {
        if (atom.structureId < 0) {
            removedAtomIds.insert(atom.id);
        }
    }
    for (uint32_t atomId : removedAtomIds) {
        m_AtomVisibilityById.erase(atomId);
        m_AtomLabelVisibilityById.erase(atomId);
    }

    if (removedAtomIds.empty()) {
        // 2) atom residue가 없어도 legacy unassigned unit cell state는 정리한다.
        if (m_vtkRenderer) {
            m_vtkRenderer->clearUnitCell(-1);
        }
        if (m_CurrentStructureId < 0) {
            atoms::domain::setCellVisible(false);
            cellInfo.hasCell = false;
        }
        return;
    }

    // 3) unassigned atom을 domain container에서 제거한다.
    createdAtoms.erase(std::remove_if(createdAtoms.begin(), createdAtoms.end(), [](const atoms::domain::AtomInfo& atom) {
        return atom.structureId < 0;
    }), createdAtoms.end());
    surroundingAtoms.erase(std::remove_if(surroundingAtoms.begin(), surroundingAtoms.end(), [](const atoms::domain::AtomInfo& atom) {
        return atom.structureId < 0;
    }), surroundingAtoms.end());

    std::unordered_map<uint32_t, int> newCreatedIndex;
    std::unordered_map<uint32_t, int> newSurroundingIndex;
    for (size_t i = 0; i < createdAtoms.size(); ++i) {
        newCreatedIndex[createdAtoms[i].id] = static_cast<int>(i);
    }
    for (size_t i = 0; i < surroundingAtoms.size(); ++i) {
        newSurroundingIndex[surroundingAtoms[i].id] = static_cast<int>(i);
    }

    // 4) atomGroups instancing 배열을 남은 atom id 기준으로 압축한다.
    for (auto itGroup = atomGroups.begin(); itGroup != atomGroups.end(); ) {
        auto& group = itGroup->second;
        std::vector<vtkSmartPointer<vtkTransform>> transforms;
        std::vector<atoms::domain::Color4f> colors;
        std::vector<uint32_t> atomIds;
        std::vector<atoms::domain::AtomType> atomTypes;
        std::vector<size_t> originalIndices;

        for (size_t i = 0; i < group.atomIds.size(); ++i) {
            uint32_t atomId = group.atomIds[i];
            if (removedAtomIds.find(atomId) != removedAtomIds.end()) {
                continue;
            }
            transforms.push_back(group.transforms[i]);
            colors.push_back(group.colors[i]);
            atomIds.push_back(atomId);
            atomTypes.push_back(group.atomTypes[i]);
            auto itCreated = newCreatedIndex.find(atomId);
            if (itCreated != newCreatedIndex.end()) {
                originalIndices.push_back(static_cast<size_t>(itCreated->second));
            } else {
                auto itSur = newSurroundingIndex.find(atomId);
                if (itSur != newSurroundingIndex.end()) {
                    originalIndices.push_back(static_cast<size_t>(itSur->second));
                } else {
                    originalIndices.push_back(SIZE_MAX);
                }
            }
        }

        group.transforms = std::move(transforms);
        group.colors = std::move(colors);
        group.atomIds = std::move(atomIds);
        group.atomTypes = std::move(atomTypes);
        group.originalIndices = std::move(originalIndices);

        if (group.atomIds.empty()) {
            if (m_vtkRenderer) {
                m_vtkRenderer->clearAtomGroupVTK(itGroup->first);
            }
            itGroup = atomGroups.erase(itGroup);
        } else {
            ++itGroup;
        }
    }

    // 5) legacy index-only bond가 남아 있을 수 있으므로 old container에서 endpoint id를 복원한다.
    auto resolveAtomId = [&](int index, atoms::domain::BondType type) -> uint32_t {
        if (index >= 0) {
            if (type == atoms::domain::BondType::SURROUNDING) {
                if (index < static_cast<int>(oldSurrounding.size())) return oldSurrounding[index].id;
                if (index < static_cast<int>(oldCreated.size())) return oldCreated[index].id;
            } else {
                if (index < static_cast<int>(oldCreated.size())) return oldCreated[index].id;
                if (index < static_cast<int>(oldSurrounding.size())) return oldSurrounding[index].id;
            }
        } else {
            int s = -index - 1;
            if (s >= 0 && s < static_cast<int>(oldSurrounding.size())) return oldSurrounding[s].id;
        }
        return 0;
    };

    // 6) unassigned bond와 per-bond override를 제거한다.
    std::unordered_set<uint32_t> removedBondIds;
    for (const auto& bond : createdBonds) {
        if (bond.structureId < 0) {
            removedBondIds.insert(bond.id);
        }
    }
    for (const auto& bond : surroundingBonds) {
        if (bond.structureId < 0) {
            removedBondIds.insert(bond.id);
        }
    }
    for (uint32_t bondId : removedBondIds) {
        m_BondVisibilityById.erase(bondId);
        m_BondLabelVisibilityById.erase(bondId);
    }

    createdBonds.erase(std::remove_if(createdBonds.begin(), createdBonds.end(), [](const atoms::domain::BondInfo& bond) {
        return bond.structureId < 0;
    }), createdBonds.end());
    surroundingBonds.erase(std::remove_if(surroundingBonds.begin(), surroundingBonds.end(), [](const atoms::domain::BondInfo& bond) {
        return bond.structureId < 0;
    }), surroundingBonds.end());

    // 7) 남은 bond endpoint index를 새 atom container index에 맞춘다.
    auto updateBondIndex = [&](atoms::domain::BondInfo& bond) {
        uint32_t atom1Id = bond.atom1Id != 0 ? bond.atom1Id : resolveAtomId(bond.atom1Index, bond.bondType);
        uint32_t atom2Id = bond.atom2Id != 0 ? bond.atom2Id : resolveAtomId(bond.atom2Index, bond.bondType);
        int newIdx1 = -1;
        int newIdx2 = -1;
        if (bond.bondType == atoms::domain::BondType::SURROUNDING) {
            auto it1 = newSurroundingIndex.find(atom1Id);
            auto it2 = newSurroundingIndex.find(atom2Id);
            if (it1 != newSurroundingIndex.end()) newIdx1 = it1->second;
            if (it2 != newSurroundingIndex.end()) newIdx2 = it2->second;
            if (newIdx1 == -1) {
                auto it1c = newCreatedIndex.find(atom1Id);
                if (it1c != newCreatedIndex.end()) newIdx1 = it1c->second;
            }
            if (newIdx2 == -1) {
                auto it2c = newCreatedIndex.find(atom2Id);
                if (it2c != newCreatedIndex.end()) newIdx2 = it2c->second;
            }
        } else {
            auto it1 = newCreatedIndex.find(atom1Id);
            auto it2 = newCreatedIndex.find(atom2Id);
            if (it1 != newCreatedIndex.end()) newIdx1 = it1->second;
            if (it2 != newCreatedIndex.end()) newIdx2 = it2->second;
            if (newIdx1 == -1) {
                auto it1s = newSurroundingIndex.find(atom1Id);
                if (it1s != newSurroundingIndex.end()) newIdx1 = -(it1s->second + 1);
            }
            if (newIdx2 == -1) {
                auto it2s = newSurroundingIndex.find(atom2Id);
                if (it2s != newSurroundingIndex.end()) newIdx2 = -(it2s->second + 1);
            }
        }
        bond.atom1Id = atom1Id;
        bond.atom2Id = atom2Id;
        bond.atom1Index = newIdx1;
        bond.atom2Index = newIdx2;
    };

    for (auto& bond : createdBonds) {
        updateBondIndex(bond);
    }
    for (auto& bond : surroundingBonds) {
        updateBondIndex(bond);
    }

    // 8) bondGroups instancing 배열을 남은 bond id 기준으로 압축한다.
    for (auto& [key, group] : bondGroups) {
        std::vector<vtkSmartPointer<vtkTransform>> transforms1;
        std::vector<vtkSmartPointer<vtkTransform>> transforms2;
        std::vector<atoms::domain::Color4f> colors1;
        std::vector<atoms::domain::Color4f> colors2;
        std::vector<uint32_t> bondIds;
        for (size_t i = 0; i < group.bondIds.size(); ++i) {
            uint32_t bondId = group.bondIds[i];
            if (removedBondIds.find(bondId) != removedBondIds.end()) {
                continue;
            }
            transforms1.push_back(group.transforms1[i]);
            transforms2.push_back(group.transforms2[i]);
            colors1.push_back(group.colors1[i]);
            colors2.push_back(group.colors2[i]);
            bondIds.push_back(bondId);
        }
        group.transforms1 = std::move(transforms1);
        group.transforms2 = std::move(transforms2);
        group.colors1 = std::move(colors1);
        group.colors2 = std::move(colors2);
        group.bondIds = std::move(bondIds);
    }

    if (m_vtkRenderer) {
        m_vtkRenderer->clearUnitCell(-1);
    }
    if (m_CurrentStructureId < 0) {
        atoms::domain::setCellVisible(false);
        cellInfo.hasCell = false;
    }
    if (m_ChargeDensityStructureId < 0 && HasChargeDensity()) {
        ClearChargeDensity();
    }

    // 9) renderer buffers와 labels를 압축된 domain state에 맞춘다.
    refreshRenderedGroups();
}

bool AtomsTemplate::IsStructureVisible(int32_t id) const {
    if (id < 0) {
        return m_StructureVisible;
    }
    auto it = m_Structures.find(id);
    if (it == m_Structures.end()) {
        return m_StructureVisible;
    }
    return it->second.visible;
}

void AtomsTemplate::SetStructureVisible(int32_t id, bool visible) {
    if (id < 0) {
        SetStructureVisible(visible);
        return;
    }
    auto it = m_Structures.find(id);
    if (it == m_Structures.end()) {
        return;
    }
    it->second.visible = visible;
    auto cellIt = m_UnitCells.find(id);
    if (cellIt != m_UnitCells.end() && m_vtkRenderer) {
        bool effectiveVisible = visible && cellIt->second.visible;
        m_vtkRenderer->setUnitCellVisible(id, effectiveVisible);
    }
    if (id == m_CurrentStructureId) {
        bool cellVisible = false;
        if (cellIt != m_UnitCells.end()) {
            cellVisible = visible && cellIt->second.visible;
        }
        atoms::domain::setCellVisible(cellVisible);
    }
    if (m_chargeDensityUI && m_ChargeDensityStructureId == id) {
        m_chargeDensityUI->setStructureVisible(visible);
    }
    if (!visible) {
        ApplyChargeDensityAdvancedGridVisibilityForStructure(id);
    }
    refreshRenderedGroups();
}

std::vector<AtomsTemplate::StructureEntry> AtomsTemplate::GetStructures() const {
    std::vector<StructureEntry> structures;
    structures.reserve(m_Structures.size());
    for (const auto& [id, entry] : m_Structures) {
        structures.push_back(entry);
    }
    std::sort(structures.begin(), structures.end(), [](const StructureEntry& a, const StructureEntry& b) {
        return a.id < b.id;
    });
    return structures;
}

size_t AtomsTemplate::GetAtomCountForStructure(int32_t id) const {
    size_t count = 0;
    for (const auto& atom : createdAtoms) {
        if (atom.structureId == id) {
            ++count;
        }
    }
    return count;
}

bool AtomsTemplate::HasUnitCell(int32_t id) const {
    auto it = m_UnitCells.find(id);
    if (it == m_UnitCells.end()) {
        return false;
    }
    return it->second.hasCell;
}

bool AtomsTemplate::IsUnitCellVisible(int32_t id) const {
    auto it = m_UnitCells.find(id);
    if (it == m_UnitCells.end()) {
        return false;
    }
    return it->second.visible;
}

void AtomsTemplate::SetUnitCellVisible(int32_t id, bool visible) {
    if (id < 0) {
        setCellVisible(visible);
        return;
    }
    auto it = m_UnitCells.find(id);
    if (it == m_UnitCells.end()) {
        return;
    }
    it->second.visible = visible;
    if (m_vtkRenderer) {
        bool effectiveVisible = visible && IsStructureVisible(id);
        m_vtkRenderer->setUnitCellVisible(id, effectiveVisible);
    }
    if (id == m_CurrentStructureId) {
        bool effectiveVisible = visible && IsStructureVisible(id);
        atoms::domain::setCellVisible(effectiveVisible);
    }
    VtkViewer::Instance().RequestRender();
}

void AtomsTemplate::refreshRenderedGroups() {
    // 1) atom reference가 사라진 measurement를 제거해 dangling actor 갱신을 막는다.
    pruneInvalidCenterMeasurements();
    pruneInvalidDihedralMeasurements();
    pruneInvalidAngleMeasurements();
    pruneInvalidDistanceMeasurements();

    // 2) atom/bond group instancing buffers를 visibility filter 기준으로 다시 보낸다.
    for (const auto& [symbol, group] : atomGroups) {
        (void)group;
        updateUnifiedAtomGroupVTK(symbol);
    }
    for (const auto& [key, group] : bondGroups) {
        (void)group;
        updateBondGroupVTK(key);
    }

    // 3) labels, measurement visibility, pick/selection overlay를 모두 현재 상태에 동기화한다.
    refreshLabelActors();
    for (auto& measurement : m_DistanceMeasurements) {
        applyDistanceMeasurementVisibility(measurement);
    }
    for (auto& measurement : m_AngleMeasurements) {
        applyAngleMeasurementVisibility(measurement);
    }
    for (auto& measurement : m_DihedralMeasurements) {
        applyDihedralMeasurementVisibility(measurement);
    }
    for (auto& measurement : m_CenterMeasurements) {
        applyCenterMeasurementVisibility(measurement);
    }
    syncMeasurementPickVisuals();
    syncCreatedAtomSelectionVisuals();
    if (m_chargeDensityUI) {
        m_chargeDensityUI->refreshMagnetizationArrowSamples();
    }
}

void AtomsTemplate::refreshLabelActors() {
    if (!m_vtkRenderer) {
        return;
    }

    // 1) created atom label은 현재 vector 순서를 serial number로 사용한다.
    std::unordered_map<uint32_t, size_t> originalSerialByAtomId;
    originalSerialByAtomId.reserve(createdAtoms.size());
    for (size_t atomIndex = 0; atomIndex < createdAtoms.size(); ++atomIndex) {
        const auto& atom = createdAtoms[atomIndex];
        if (atom.id != 0) {
            originalSerialByAtomId[atom.id] = atomIndex + 1;
        }
    }

    std::vector<atoms::infrastructure::VTKRenderer::LabelActorSpec> atomLabels;
    atomLabels.reserve(createdAtoms.size() + surroundingAtoms.size());
    for (size_t atomIndex = 0; atomIndex < createdAtoms.size(); ++atomIndex) {
        const auto& atom = createdAtoms[atomIndex];
        if (atom.id == 0 || atom.structureId < 0) {
            continue;
        }
        if (!IsAtomLabelVisibleById(atom.id)) {
            continue;
        }
        if (!IsStructureVisible(atom.structureId) || !IsAtomVisibleById(atom.id)) {
            continue;
        }

        atoms::infrastructure::VTKRenderer::LabelActorSpec spec;
        spec.id = atom.id;
        spec.text = atom.symbol + "#" + std::to_string(atomIndex + 1);
        spec.worldPosition = {
            static_cast<double>(atom.position[0]),
            static_cast<double>(atom.position[1]),
            static_cast<double>(atom.position[2])
        };
        spec.visible = true;
        atomLabels.push_back(std::move(spec));
    }

    // 2) surrounding atom label은 연결된 original atom serial number를 표시한다.
    for (const auto& atom : surroundingAtoms) {
        if (atom.id == 0 || atom.structureId < 0) {
            continue;
        }
        if (!IsAtomLabelVisibleById(atom.id)) {
            continue;
        }
        if (!IsStructureVisible(atom.structureId) || !IsAtomVisibleById(atom.id)) {
            continue;
        }

        atoms::infrastructure::VTKRenderer::LabelActorSpec spec;
        spec.id = atom.id;
        auto originalSerialIt = originalSerialByAtomId.find(atom.originalAtomId);
        if (originalSerialIt != originalSerialByAtomId.end()) {
            spec.text = atom.symbol + "(#" + std::to_string(originalSerialIt->second) + ")";
        } else {
            spec.text = atom.symbol + "(#?)";
        }
        spec.worldPosition = {
            static_cast<double>(atom.position[0]),
            static_cast<double>(atom.position[1]),
            static_cast<double>(atom.position[2])
        };
        spec.visible = true;
        atomLabels.push_back(std::move(spec));
    }

    std::vector<atoms::infrastructure::VTKRenderer::LabelActorSpec> bondLabels;
    bondLabels.reserve(createdBonds.size() + surroundingBonds.size());
    // 3) bond label은 endpoint visibility와 bond label override를 모두 통과한 bond만 만든다.
    auto appendBondLabel = [&](const atoms::domain::BondInfo& bond) {
        if (bond.id == 0 || bond.structureId < 0) {
            return;
        }
        if (!IsBondLabelVisibleById(bond.id)) {
            return;
        }
        if (!IsStructureVisible(bond.structureId) ||
            !IsBondsVisible(bond.structureId) ||
            !IsBondVisibleById(bond.id)) {
            return;
        }

        const atoms::domain::AtomInfo* atom1 = resolveBondAtom(bond, true);
        const atoms::domain::AtomInfo* atom2 = resolveBondAtom(bond, false);
        if (!atom1 || !atom2) {
            return;
        }

        const std::string bondTypeLabel = bond.bondGroupKey.empty() ? "Bond" : bond.bondGroupKey;

        atoms::infrastructure::VTKRenderer::LabelActorSpec spec;
        spec.id = bond.id;
        spec.text = bondTypeLabel + "#" + std::to_string(bond.id);
        spec.worldPosition = {
            (static_cast<double>(atom1->position[0]) + static_cast<double>(atom2->position[0])) * 0.5,
            (static_cast<double>(atom1->position[1]) + static_cast<double>(atom2->position[1])) * 0.5,
            (static_cast<double>(atom1->position[2]) + static_cast<double>(atom2->position[2])) * 0.5
        };
        spec.visible = true;
        bondLabels.push_back(std::move(spec));
    };

    for (const auto& bond : createdBonds) {
        appendBondLabel(bond);
    }
    for (const auto& bond : surroundingBonds) {
        appendBondLabel(bond);
    }

    // 4) renderer가 기존 label actor set과 새 spec set을 비교해 생성/삭제/갱신한다.
    m_vtkRenderer->syncAtomLabelActors(atomLabels);
    m_vtkRenderer->syncBondLabelActors(bondLabels);
}

std::string AtomsTemplate::makeStructureKey(const std::string& baseKey, int32_t structureId) {
    return baseKey + "#" + std::to_string(structureId);
}

bool AtomsTemplate::getAtomStructureId(uint32_t atomId, int32_t& structureId) {
    for (const auto& atom : createdAtoms) {
        if (atom.id == atomId) {
            structureId = atom.structureId;
            return true;
        }
    }
    for (const auto& atom : surroundingAtoms) {
        if (atom.id == atomId) {
            structureId = atom.structureId;
            return true;
        }
    }
    return false;
}

bool AtomsTemplate::getBondStructureId(uint32_t bondId, int32_t& structureId) {
    for (const auto& bond : createdBonds) {
        if (bond.id == bondId) {
            structureId = bond.structureId;
            return true;
        }
    }
    for (const auto& bond : surroundingBonds) {
        if (bond.id == bondId) {
            structureId = bond.structureId;
            return true;
        }
    }
    return false;
}
