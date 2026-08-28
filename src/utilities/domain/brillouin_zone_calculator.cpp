/**
 * @file brillouin_zone_calculator.cpp
 * @brief Voro++ 기반 BZ facet 계산을 구현한다.
 */
#include "brillouin_zone_calculator.h"
#include "special_points.h"
#include "../../config/log_config.h"
#include <voro++.hh>
#include <cmath>
#include <algorithm>
#include <sstream>

namespace utilities::brillouin_zone {

std::vector<std::array<double, 4>> BZCalculator::generateLatticePoints(
    const double icell[3][3])
{
    std::vector<std::array<double, 4>> points;
    points.reserve(27);

    int id = 0;

    // Python의 (3, 3, 3) index grid와 동일하게 -1..1 범위의 계수를 순회한다.
    for (int i = -1; i <= 1; i++) {
        for (int j = -1; j <= 1; j++) {
            for (int k = -1; k <= 1; k++) {
                // reciprocal basis의 선형 결합으로 Cartesian reciprocal point를 만든다.
                double x = i * icell[0][0] + j * icell[1][0] + k * icell[2][0];
                double y = i * icell[0][1] + j * icell[1][1] + k * icell[2][1];
                double z = i * icell[0][2] + j * icell[1][2] + k * icell[2][2];

                points.push_back({x, y, z, static_cast<double>(id)});
                id++;
            }
        }
    }

    SPDLOG_DEBUG("Generated {} lattice points", points.size());
    return points;
}

std::array<double, 6> BZCalculator::calculateBounds(
    const std::vector<std::array<double, 4>>& points,
    double margin)
{
    if (points.empty()) {
        return {-2.0, 2.0, -2.0, 2.0, -2.0, 2.0};
    }

    // 첫 점을 초기 bounds로 삼고 나머지 reciprocal point를 순회하며 확장한다.
    double xmin = points[0][0], xmax = points[0][0];
    double ymin = points[0][1], ymax = points[0][1];
    double zmin = points[0][2], zmax = points[0][2];

    for (const auto& p : points) {
        xmin = std::min(xmin, p[0]);
        xmax = std::max(xmax, p[0]);
        ymin = std::min(ymin, p[1]);
        ymax = std::max(ymax, p[1]);
        zmin = std::min(zmin, p[2]);
        zmax = std::max(zmax, p[2]);
    }

    // Voro++ container가 boundary에 너무 붙지 않도록 각 축에 margin을 더한다.
    xmin -= margin; xmax += margin;
    ymin -= margin; ymax += margin;
    zmin -= margin; zmax += margin;

    SPDLOG_DEBUG("Calculated bounds: x[{:.3f}, {:.3f}], y[{:.3f}, {:.3f}], z[{:.3f}, {:.3f}]",
                xmin, xmax, ymin, ymax, zmin, zmax);

    return {xmin, xmax, ymin, ymax, zmin, zmax};
}

std::array<double, 3> BZCalculator::calculateNormal(
    const std::array<double, 3>& point1,
    const std::array<double, 3>& point2)
{
    // Voronoi ridge 양쪽 lattice point의 합 방향을 facet normal 후보로 사용한다.
    double nx = point1[0] + point2[0];
    double ny = point1[1] + point2[1];
    double nz = point1[2] + point2[2];

    // 렌더링과 로그 비교에서 바로 사용할 수 있도록 단위 벡터로 정규화한다.
    double norm = std::sqrt(nx*nx + ny*ny + nz*nz);

    if (norm < 1e-10) {
        SPDLOG_WARN("Normal vector has near-zero length");
        return {0.0, 0.0, 1.0};
    }

    return {nx/norm, ny/norm, nz/norm};
}

BZVerticesResult BZCalculator::calculateBZVertices(const double icell[3][3]) {
    BZVerticesResult result;

    try {
        // 1. 중심점을 포함하는 3x3x3 reciprocal lattice point cloud를 생성한다.
        auto points = generateLatticePoints(icell);

        if (points.size() != 27) {
            result.errorMessage = "Failed to generate 27 lattice points";
            SPDLOG_ERROR("{}", result.errorMessage);
            return result;
        }

        // 생성 순서상 중심 격자점 ID는 13이다:
        // id = (i+1)*9 + (j+1)*3 + (k+1), i=j=k=0.
        const int centralId = 13;
        SPDLOG_INFO("Central lattice point ID: {}", centralId);
        SPDLOG_DEBUG("Central point: ({:.3f}, {:.3f}, {:.3f})",
                    points[centralId][0], points[centralId][1], points[centralId][2]);

        // 2. 모든 reciprocal point를 포함하는 Voro++ container bounds를 계산한다.
        auto bounds = calculateBounds(points);

        // 3. 비주기 Voro++ container를 생성한다. BZ는 중심점 주변의 단일 Voronoi cell이다.
        voro::container con(
            bounds[0], bounds[1],  // x 범위
            bounds[2], bounds[3],  // y 범위
            bounds[4], bounds[5],  // z 범위
            6, 6, 6,               // 블록 분할 (성능 최적화)
            false, false, false,   // 주기성 (x, y, z) - BZ는 주기성 없음
            8                      // 메모리 할당 단위
        );

        SPDLOG_DEBUG("Created Voro++ container with bounds [{:.3f}, {:.3f}] x [{:.3f}, {:.3f}] x [{:.3f}, {:.3f}]",
                    bounds[0], bounds[1], bounds[2], bounds[3], bounds[4], bounds[5]);

        // 4. Voro++가 Voronoi cell을 구성할 수 있도록 모든 reciprocal point를 등록한다.
        for (const auto& p : points) {
            int id = static_cast<int>(p[3]);
            con.put(id, p[0], p[1], p[2]);
        }
        SPDLOG_DEBUG("Added {} points to Voro++ container", points.size());

        // 5. 전체 container를 순회해 중심점 ID의 Voronoi cell만 계산한다.
        voro::voronoicell_neighbor cell;

        voro::c_loop_all vl(con);
        bool cellComputed = false;

        if (vl.start()) {
            do {
                int currentId = vl.pid();
                if (currentId == centralId) {
                    cellComputed = con.compute_cell(cell, vl);
                    break;
                }
            } while (vl.inc());
        }

        if (!cellComputed) {
            result.errorMessage = "Failed to compute Voronoi cell for central point";
            SPDLOG_ERROR("{}", result.errorMessage);
            return result;
        }

        SPDLOG_INFO("Successfully computed Voronoi cell");
        SPDLOG_DEBUG("  Number of faces: {}", cell.number_of_faces());
        SPDLOG_DEBUG("  Number of edges: {}", cell.number_of_edges());

        // 6. Voro++ cell에서 vertex 좌표, face별 vertex index, 이웃 point ID를 추출한다.
        std::vector<double> allVertices;
        std::vector<int> faceVertexIndices;
        std::vector<int> neighborIds;

        cell.vertices(allVertices);
        cell.face_vertices(faceVertexIndices);
        cell.neighbors(neighborIds);

        int numVertices = allVertices.size() / 3;
        SPDLOG_DEBUG("  Total vertices: {}", numVertices);
        SPDLOG_DEBUG("  Neighbor count: {}", neighborIds.size());

        // 7. 각 Voronoi face를 렌더러가 소비하는 BZFacet 구조로 변환한다.
        int offset = 0;
        for (size_t faceIdx = 0; faceIdx < neighborIds.size(); faceIdx++) {
            int numFaceVertices = faceVertexIndices[offset];
            int neighborId = neighborIds[faceIdx];

            BZFacet facet;
            facet.neighborId = neighborId;

            // Voro++의 압축된 face vertex index 배열에서 현재 face의 꼭지점을 복원한다.
            for (int i = 1; i <= numFaceVertices; i++) {
                int vIdx = faceVertexIndices[offset + i];

                if (vIdx < 0 || vIdx >= numVertices) {
                    SPDLOG_WARN("Invalid vertex index: {} (max: {})", vIdx, numVertices - 1);
                    continue;
                }

                facet.vertices.push_back({
                    allVertices[3 * vIdx],
                    allVertices[3 * vIdx + 1],
                    allVertices[3 * vIdx + 2]
                });
            }

            // 중심점과 이웃 reciprocal point로부터 face normal을 계산한다.
            std::array<double, 3> neighborPoint = {
                points[neighborId][0],
                points[neighborId][1],
                points[neighborId][2]
            };
            std::array<double, 3> centralPoint = {0.0, 0.0, 0.0};

            facet.normal = calculateNormal(centralPoint, neighborPoint);

            result.facets.push_back(facet);

            SPDLOG_DEBUG("  Face {}: {} vertices, neighbor ID {}, normal ({:.3f}, {:.3f}, {:.3f})",
                        faceIdx, numFaceVertices, neighborId,
                        facet.normal[0], facet.normal[1], facet.normal[2]);

            offset += numFaceVertices + 1;
        }

        result.success = true;
        SPDLOG_INFO("BZ calculation completed: {} facets generated", result.facets.size());

    } catch (const std::exception& e) {
        result.success = false;
        result.errorMessage = std::string("Exception during BZ calculation: ") + e.what();
        SPDLOG_ERROR("{}", result.errorMessage);
    }

    return result;
}

namespace BZTestUtils {

void createCubicReciprocalLattice(double icell[3][3], double a) {
    // simple cubic의 reciprocal basis는 같은 축 방향에 2π/a 스케일을 갖는다.
    const double factor = 2.0 * M_PI / a;

    // b1, b2, b3를 행 단위로 채운다.
    icell[0][0] = factor;
    icell[0][1] = 0.0;
    icell[0][2] = 0.0;

    icell[1][0] = 0.0;
    icell[1][1] = factor;
    icell[1][2] = 0.0;

    icell[2][0] = 0.0;
    icell[2][1] = 0.0;
    icell[2][2] = factor;

    SPDLOG_DEBUG("Created cubic reciprocal lattice with a = {:.3f}", a);
}

void printBZResult(const BZVerticesResult& result) {
    // 실패 결과는 facet 목록을 순회하지 않고 오류 메시지만 남긴다.
    if (!result.success) {
        SPDLOG_ERROR("BZ calculation failed: {}", result.errorMessage);
        return;
    }

    SPDLOG_INFO("========================================");
    SPDLOG_INFO("BZ Calculation Result");
    SPDLOG_INFO("========================================");
    SPDLOG_INFO("Number of facets: {}", result.facets.size());
    SPDLOG_INFO("");

    // facet별 이웃 ID, normal, vertex 좌표를 사람이 비교하기 쉬운 형태로 출력한다.
    for (size_t i = 0; i < result.facets.size(); i++) {
        const auto& facet = result.facets[i];

        SPDLOG_INFO("Facet {}:", i);
        SPDLOG_INFO("  Neighbor ID: {}", facet.neighborId);
        SPDLOG_INFO("  Normal: ({:.6f}, {:.6f}, {:.6f})",
                   facet.normal[0], facet.normal[1], facet.normal[2]);
        SPDLOG_INFO("  Vertices ({}):", facet.vertices.size());

        for (size_t j = 0; j < facet.vertices.size(); j++) {
            const auto& v = facet.vertices[j];
            SPDLOG_INFO("    Vertex {}: ({:.6f}, {:.6f}, {:.6f})",
                       j, v[0], v[1], v[2]);
        }
        SPDLOG_INFO("");
    }

    SPDLOG_INFO("========================================");
}

bool compareToPythonResult(
    const BZVerticesResult& cppResult,
    const std::vector<std::array<double, 3>>& pythonVertices,
    const std::vector<std::vector<int>>& pythonRidgeVertices)
{
    if (!cppResult.success) {
        SPDLOG_ERROR("C++ result is not successful, cannot compare");
        return false;
    }

    SPDLOG_INFO("========================================");
    SPDLOG_INFO("Comparing C++ result with Python result");
    SPDLOG_INFO("========================================");

    // 1. BZ facet 수가 Python ridge 수와 같은지 먼저 비교한다.
    SPDLOG_INFO("Number of facets - C++: {}, Python: {}",
               cppResult.facets.size(), pythonRidgeVertices.size());

    bool facetCountMatch = (cppResult.facets.size() == pythonRidgeVertices.size());
    if (!facetCountMatch) {
        SPDLOG_WARN("Facet count mismatch!");
    }

    // 2. Python vertex 총수를 로그로 남겨 입력 fixture의 크기를 확인한다.
    SPDLOG_INFO("Python vertices count: {}", pythonVertices.size());

    // 3. 각 face의 vertex 개수를 비교한다. 좌표 값 비교는 별도 정밀도 기준이 필요하다.
    int matchingFaces = 0;
    for (size_t i = 0; i < std::min(cppResult.facets.size(), pythonRidgeVertices.size()); i++) {
        size_t cppVertCount = cppResult.facets[i].vertices.size();
        size_t pyVertCount = pythonRidgeVertices[i].size();

        if (cppVertCount == pyVertCount) {
            matchingFaces++;
        }

        SPDLOG_DEBUG("Face {}: C++ {} vertices, Python {} vertices",
                    i, cppVertCount, pyVertCount);
    }

    SPDLOG_INFO("Matching faces (vertex count): {}/{}",
               matchingFaces, std::min(cppResult.facets.size(), pythonRidgeVertices.size()));

    bool isMatch = facetCountMatch && (matchingFaces == cppResult.facets.size());

    if (isMatch) {
        SPDLOG_INFO("✓ Results match!");
    } else {
        SPDLOG_WARN("✗ Results do not match completely");
    }

    SPDLOG_INFO("========================================");

    return isMatch;
}

} // namespace BZTestUtils

} // namespace utilities::brillouin_zone
