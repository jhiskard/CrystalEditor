/**
 * @file cell_manager.cpp
 * @brief CellInfo 전역 상태 조작, inverse matrix 계산, cell 변경 적용 흐름을 구현한다.
 *
 * @details 이 구현 파일은 domain cell matrix를 기준으로 Cartesian/Fractional 좌표 변환을 제공한다.
 * applyCellChanges()는 AtomsTemplate facade를 통해 unit cell actor 재생성과 surrounding atom
 * 재생성을 요청하므로 순수 domain 상태와 renderer 동기화 경계가 함께 존재한다.
 */
#include "cell_manager.h"
#include "../../config/log_config.h"
#include "../atoms_template.h"
#include "atom_manager.h"


// atoms 기능이 공유하는 현재 unit cell 상태와 legacy renderer actor 목록.
CellInfo cellInfo;
std::vector<vtkSmartPointer<vtkActor>> cellEdgeActors;
bool cellVisible = false;

namespace atoms::domain {

void setCellVisible(bool visible) {
    cellVisible = visible;
}

bool isCellVisible() {
    return cellVisible;
}

bool hasUnitCell() {
    return cellInfo.hasCell;
}

void setCellMatrix(const float matrix[3][3]) {
    // 1) 호출자가 전달한 lattice vector matrix를 domain 전역 상태에 복사한다.
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            cellInfo.matrix[i][j] = matrix[i][j];
        }
    }

    // 2) 좌표 변환 호출부가 즉시 새 matrix를 사용할 수 있도록 inverse를 동기화한다.
    calculateInverseMatrix(cellInfo.matrix, cellInfo.invmatrix);
}

void getCellMatrix(float out[3][3]) {
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            out[i][j] = cellInfo.matrix[i][j];
        }
    }
}

void getCellInverse(float out[3][3]) {
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            out[i][j] = cellInfo.invmatrix[i][j];
        }
    }
}

void setCellModified(bool modified) {
    cellInfo.modified = modified;
}

bool isCellModified() {
    return cellInfo.modified;
}

void applyCellChanges(::AtomsTemplate* parent) {
    // 1) Renderer와 surrounding atom 갱신은 parent facade가 필요하므로 null 입력은 중단한다.
    if (!parent) {
        SPDLOG_ERROR("applyCellChanges called with null parent");
        return;
    }

    // 2) UI가 직접 수정한 matrix를 기준으로 Cartesian -> fractional 변환용 inverse를 갱신한다.
    SPDLOG_DEBUG("Recalculating inverse matrix and fractional coordinates");
    calculateInverseMatrix(cellInfo.matrix, cellInfo.invmatrix);

    // 3) 기존 unit cell actor를 제거한 뒤 새 matrix로 edge actor를 다시 만든다.
    parent->clearUnitCell();
    parent->createUnitCell(cellInfo.matrix);

    // 4) 원본 atom의 현재 좌표와 편집 중 임시 좌표를 새 fractional 기준으로 맞춘다.
    for (auto& atom : createdAtoms) {
        cartesianToFractional(atom.position,      atom.fracPosition,     cellInfo.invmatrix);
        cartesianToFractional(atom.tempPosition,  atom.tempFracPosition, cellInfo.invmatrix);
    }

    // 5) 이미 생성된 surrounding atom도 같은 기준으로 동기화해 UI/renderer 상태 drift를 막는다.
    for (auto& atom : surroundingAtoms) {
        cartesianToFractional(atom.position,      atom.fracPosition,     cellInfo.invmatrix);
        cartesianToFractional(atom.tempPosition,  atom.tempFracPosition, cellInfo.invmatrix);
    }

    // 6) surrounding 표시가 켜져 있으면 translation vector가 바뀌었으므로 전체 이미지를 재생성한다.
    if (parent->isSurroundingsVisible()) {
        SPDLOG_DEBUG("Regenerating surrounding atoms due to cell change");
        parent->hideSurroundingAtoms();
        parent->createSurroundingAtoms();
    }

    SPDLOG_INFO("Cell matrix update completed within batch");
}

void calculateInverseMatrix(const float matrix[3][3], float inverse[3][3]) {
    // 1) 3x3 matrix determinant를 먼저 계산해 inverse 가능 여부를 판단한다.
    float det = matrix[0][0] * (matrix[1][1] * matrix[2][2] - matrix[1][2] * matrix[2][1])
              - matrix[0][1] * (matrix[1][0] * matrix[2][2] - matrix[1][2] * matrix[2][0])
              + matrix[0][2] * (matrix[1][0] * matrix[2][1] - matrix[1][1] * matrix[2][0]);
    
    // 2) Singular 또는 near-singular matrix는 좌표 변환 오류 전파를 줄이기 위해 identity로 fallback한다.
    if (std::abs(det) < 1e-6f) {
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                inverse[i][j] = (i == j) ? 1.0f : 0.0f;
            }
        }
        SPDLOG_WARN("Matrix is singular or near-singular. Inverse calculation failed.");
        return;
    }
    
    float invDet = 1.0f / det;
    
    // 3) Cofactor/adjugate 공식을 determinant로 나누어 inverse matrix를 채운다.
    inverse[0][0] = invDet * (matrix[1][1] * matrix[2][2] - matrix[1][2] * matrix[2][1]);
    inverse[0][1] = invDet * (matrix[0][2] * matrix[2][1] - matrix[0][1] * matrix[2][2]);
    inverse[0][2] = invDet * (matrix[0][1] * matrix[1][2] - matrix[0][2] * matrix[1][1]);
    
    inverse[1][0] = invDet * (matrix[1][2] * matrix[2][0] - matrix[1][0] * matrix[2][2]);
    inverse[1][1] = invDet * (matrix[0][0] * matrix[2][2] - matrix[0][2] * matrix[2][0]);
    inverse[1][2] = invDet * (matrix[0][2] * matrix[1][0] - matrix[0][0] * matrix[1][2]);
    
    inverse[2][0] = invDet * (matrix[1][0] * matrix[2][1] - matrix[1][1] * matrix[2][0]);
    inverse[2][1] = invDet * (matrix[0][1] * matrix[2][0] - matrix[0][0] * matrix[2][1]);
    inverse[2][2] = invDet * (matrix[0][0] * matrix[1][1] - matrix[0][1] * matrix[1][0]);
}

void cartesianToFractional(const float cartesian[3], float fractional[3], const float invmatrix[3][3]) {
    // matrix의 lattice vector 저장 방향에 맞춰 입력 좌표를 inverse matrix column과 곱한다.
    for (int i = 0; i < 3; i++) {
        fractional[i] = 0.0f;
        for (int j = 0; j < 3; j++) {
            fractional[i] += cartesian[j] * invmatrix[j][i];
        }
    }
}

void fractionalToCartesian(const float fractional[3], float cartesian[3], const float matrix[3][3]) {
    // fractional 성분을 각 lattice vector(row)에 대한 가중치로 사용해 Cartesian 좌표를 재구성한다.
    for (int i = 0; i < 3; i++) {
        cartesian[i] = 0.0f;
        for (int j = 0; j < 3; j++) {
            cartesian[i] += fractional[j] * matrix[j][i];
        }
    }
}

} // namespace atoms::domain
