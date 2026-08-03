/**
 * @file bz_plot.h
 * @brief Brillouin zone facet 계산 결과와 BZ plot mode 전환 컨트롤러를 선언한다.
 */
#pragma once

#include <vector>
#include <array>
#include <string>
#include <cmath>
#include <map>

struct CellInfo;
class AtomsTemplate;

namespace atoms {
namespace domain {

/**
 * @brief Brillouin zone의 한 facet을 표현한다.
 *
 * Python 구현의 `bz1.append((vor.vertices[vertices], normal))` 원소에 대응한다.
 * vertex 좌표와 normal은 모두 Cartesian reciprocal-space 좌표계 기준이다.
 */
struct BZFacet {
    std::vector<std::array<double, 3>> vertices; ///< Facet을 구성하는 꼭지점 목록.
    std::array<double, 3> normal;                ///< 바깥쪽을 향하도록 정규화된 facet normal.
    int neighborId;                              ///< Facet을 만든 인접 reciprocal lattice point ID.
    
    BZFacet() : neighborId(-1) {
        normal = {0.0, 0.0, 0.0};
    }
};

/**
 * @brief Brillouin zone facet 계산의 성공 여부와 결과 데이터를 담는다.
 */
struct BZVerticesResult {
    std::vector<BZFacet> facets; ///< 계산된 BZ facet 목록. 실패 시 비어 있을 수 있다.
    bool success;                ///< Voro++ 계산과 facet 추출이 성공했으면 `true`.
    std::string errorMessage;    ///< 실패 원인을 설명하는 메시지. 성공 시 비어 있을 수 있다.
    
    BZVerticesResult() : success(false) {}
};

/**
 * @brief 3x3x3 reciprocal lattice point 집합으로부터 1st Brillouin zone facet을 계산한다.
 *
 * Python의 `bz_vertices()` 함수를 Voro++ 기반으로 이식한 정적 유틸리티이다.
 * 중심 reciprocal lattice point의 Voronoi cell을 계산하고, 각 face를 BZ facet으로
 * 변환한다.
 *
 * @note 모든 입력/출력 좌표는 Cartesian reciprocal-space 좌표계이다.
 * @warning `icell`은 `2π * inv(cell).T`가 반영된 역격자 행렬이어야 한다.
 */
class BZCalculator {
public:
    /**
     * @brief 역격자 벡터에서 1st Brillouin zone의 facet 목록을 계산한다.
     *
     * Python 기준 흐름:
     * @code{.py}
     * def bz_vertices(icell):
     *     from scipy.spatial import Voronoi
     *     I = (np.indices((3, 3, 3)) - 1).reshape((3, 27))
     *     G = np.dot(icell.T, I).T
     *     vor = Voronoi(G)
     *     bz1 = []
     *     for vertices, points in zip(vor.ridge_vertices, vor.ridge_points):
     *         if -1 not in vertices and 13 in points:
     *             normal = G[points].sum(0)
     *             normal /= (normal**2).sum()**0.5
     *             bz1.append((vor.vertices[vertices], normal))
     *     return bz1
     * @endcode
     *
     * @param icell 역격자 벡터 3x3 행렬. `icell[0]`, `icell[1]`, `icell[2]`는
     *        각각 b1, b2, b3이며 `2π * inv(cell).T` 기준이다.
     * @return BZ facet 목록과 성공/실패 상태를 담은 결과 구조체.
     */
    static BZVerticesResult calculateBZVertices(const double icell[3][3]);
    
    /**
     * @brief 중심점을 포함하는 3x3x3 reciprocal lattice point를 생성한다.
     *
     * Python 기준식은 `I = (np.indices((3, 3, 3)) - 1).reshape((3, 27))`,
     * `G = np.dot(icell.T, I).T`이다.
     *
     * @param icell 역격자 벡터 3x3 행렬.
     * @return `{x, y, z, id}` 형식의 27개 reciprocal lattice point 목록.
     *         중심점 `(0, 0, 0)`의 ID는 13이다.
     */
    static std::vector<std::array<double, 4>> generateLatticePoints(
        const double icell[3][3]);
    
    /**
     * @brief Voronoi ridge를 공유하는 두 lattice point에서 facet normal을 계산한다.
     *
     * Python 기준식은 `normal = G[points].sum(0)` 후 정규화이다. 중심점과 이웃점을
     * 전달하면 이웃점 방향의 단위 벡터가 반환된다.
     *
     * @param point1 첫 번째 reciprocal lattice point.
     * @param point2 두 번째 reciprocal lattice point.
     * @return 정규화된 normal. 길이가 거의 0이면 `{0, 0, 1}`을 반환한다.
     */
    static std::array<double, 3> calculateNormal(
        const std::array<double, 3>& point1,
        const std::array<double, 3>& point2);
    
    /**
     * @brief Voro++ container를 만들기 위한 축 정렬 bounds를 계산한다.
     *
     * @param points `{x, y, z, id}` 형식의 reciprocal lattice point 목록.
     * @param margin 각 축 최소/최대값에 추가할 여유 폭.
     * @return `{xmin, xmax, ymin, ymax, zmin, zmax}` 순서의 bounds.
     */
    static std::array<double, 6> calculateBounds(
        const std::vector<std::array<double, 4>>& points,
        double margin = 0.5);
};

/**
 * @brief BZ 계산 검증과 디버깅에 사용하는 보조 함수 모음.
 *
 * @note 런타임 BZ plot 경로의 필수 요소는 아니며, 테스트/로그 비교 용도이다.
 */
namespace BZTestUtils {
    /**
     * @brief simple cubic reciprocal lattice 행렬을 생성한다.
     *
     * @param[out] icell 결과를 기록할 3x3 역격자 행렬.
     * @param[in] a real-space cubic lattice constant.
     */
    void createCubicReciprocalLattice(double icell[3][3], double a = 1.0);
    
    /**
     * @brief BZ 계산 결과를 로그로 출력한다.
     *
     * @param result 출력할 BZ 계산 결과.
     */
    void printBZResult(const BZVerticesResult& result);
    
    /**
     * @brief Python `scipy.spatial.Voronoi` 결과와 C++ 계산 결과를 비교한다.
     *
     * 현재 비교는 facet 개수와 face별 vertex 개수 중심의 경량 검증이다.
     *
     * @param cppResult C++ `BZCalculator` 결과.
     * @param pythonVertices Python에서 계산된 Voronoi vertex 좌표 목록.
     * @param pythonRidgeVertices Python에서 계산된 ridge vertex index 목록.
     * @return 구조적 비교가 일치하면 `true`.
     */
    bool compareToPythonResult(
        const BZVerticesResult& cppResult,
        const std::vector<std::array<double, 3>>& pythonVertices,
        const std::vector<std::vector<int>>& pythonRidgeVertices);
}

/**
 * @brief 특수 k-point 계산과 path 보간을 위한 legacy 선언 모음.
 *
 * @warning 현재 `bz_plot.cpp`에는 이 클래스의 함수 구현이 없다. 활성 BZ 렌더링 경로는
 *          `special_points.h`의 `SpecialPointsDatabase`, `PathParser`,
 *          `KpointsInterpolator`를 사용한다.
 */
class BandpathCalculator {
public:
    /**
     * @brief cubic 격자의 특수점 Cartesian 좌표를 계산한다.
     *
     * @param icell 역격자 벡터 3x3 행렬.
     * @return 특수점 이름과 Cartesian 좌표의 맵.
     */
    static std::map<std::string, std::array<double, 3>> getCubicSpecialPoints(
        const double icell[3][3]);
    
    /**
     * @brief path 문자열을 특수점 라벨 배열로 파싱한다.
     *
     * @param path 경로 문자열. 예: `"GXMGRX"`.
     * @return 특수점 라벨 배열.
     */
    static std::vector<std::string> parsePath(const std::string& path);
    
    /**
     * @brief 두 k-point 사이를 선형 보간한다.
     *
     * @param start 시작 k-point.
     * @param end 끝 k-point.
     * @param npoints 보간 점 개수. 양 끝점을 포함한다.
     * @return 보간된 k-point 배열.
     */
    static std::vector<std::array<double, 3>> interpolateSegment(
        const std::array<double, 3>& start,
        const std::array<double, 3>& end,
        int npoints);
    
    /**
     * @brief path를 따라 k-point 배열을 생성한다.
     *
     * @param path 경로 문자열. 예: `"GXMGRX"`.
     * @param icell 역격자 벡터 3x3 행렬.
     * @param npointsPerSegment 각 label-to-label 구간당 보간 점 개수.
     * @return 생성된 k-point 좌표 배열.
     */
    static std::vector<std::array<double, 3>> generateKpoints(
        const std::string& path,
        const double icell[3][3],
        int npointsPerSegment = 50);
};

/**
 * @brief BZ plot mode 진입/종료 시 계산, 렌더러 표시 상태, camera 복구를 조정한다.
 *
 * `AtomsTemplate`에서 renderer 가시성 토글과 BZ actor 생성/정리를 위임받는다.
 * 계산 자체는 @ref BZCalculator, actor 생성은 `VTKRenderer::createCompleteBZPlot()`에
 * 맡기며, 이 클래스는 mode 전환 중 scene/camera 상태를 보존한다.
 */
class BZPlotController {
public:
    /**
     * @brief 현재 cell 정보로 BZ plot mode에 진입한다.
     *
     * 이 함수는 BZ facet을 계산하고, 기존 atom/bond/cell 표시를 숨긴 뒤, renderer에
     * BZ actor 생성을 요청한다. path가 `"All"`, `"all"`, `"ALL"`이면 현재 cell에서
     * lattice type을 자동 감지해 기본 path를 선택한다.
     *
     * @param parent renderer와 viewer 접근을 제공하는 상위 `AtomsTemplate`.
     * @param cellInfo 현재 real-space cell과 inverse matrix 정보.
     * @param path 사용할 band path 문자열 또는 `"All"` 예약어.
     * @param npoints band path에 배분할 k-point 개수.
     * @param showVectors reciprocal vector 표시 여부.
     * @param showLabels special k-point label 표시 여부.
     * @param[out] outErrorMessage 실패 시 사용자에게 전달할 오류 메시지.
     * @return BZ 계산과 renderer actor 생성 요청이 성공하면 `true`.
     */
    bool enterBZPlotMode(
        AtomsTemplate* parent,
        const CellInfo& cellInfo,
        const std::string& path,
        int npoints,
        bool showVectors,
        bool showLabels,
        std::string& outErrorMessage);

    /**
     * @brief BZ plot actor를 제거하고 crystal mode 표시 상태와 camera를 복구한다.
     *
     * @param parent renderer 접근을 제공하는 상위 `AtomsTemplate`. `nullptr`이면 가능한
     *        camera 복구와 render 요청만 수행한다.
     */
    void exitBZPlotMode(AtomsTemplate* parent);

private:
    /**
     * @brief BZ mode 진입 전 VTK camera 상태를 보존한다.
     */
    struct CameraState {
        std::array<double, 3> position {0.0, 0.0, 0.0};      ///< Camera position.
        std::array<double, 3> focalPoint {0.0, 0.0, 0.0};    ///< Camera focal point.
        std::array<double, 3> viewUp {0.0, 1.0, 0.0};        ///< Camera up vector.
        std::array<double, 2> clippingRange {0.0, 0.0};      ///< Near/far clipping range.
        double parallelScale = 1.0;                          ///< Parallel projection scale.
        bool parallelProjection = false;                     ///< Parallel projection enabled state.
    };

    bool m_wasCellVisible = false;     ///< BZ mode 진입 전 unit cell actor 표시 여부.
    bool m_hasSavedCamera = false;     ///< `m_savedCameraState`가 유효한지 여부.
    CameraState m_savedCameraState;    ///< BZ mode 진입 전 camera 상태.
};

} // namespace domain
} // namespace atoms
