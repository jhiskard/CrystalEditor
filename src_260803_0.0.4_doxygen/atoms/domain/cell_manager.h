/**
 * @file cell_manager.h
 * @brief Atoms domain의 unit cell 상태와 Cartesian/Fractional 좌표 변환 API를 선언한다.
 *
 * @details CellInfo는 현재 lattice matrix, inverse matrix, 편집/존재 flag를 보관한다.
 * cell matrix는 CellInfoUI, structure parser, AtomsTemplate의 unit cell 생성 흐름에서 공유되며,
 * 좌표 변환 함수는 atom 생성, atom 편집, surrounding atom 생성, BZ plot 계산에서 공통으로 사용된다.
 *
 * @note CellInfo와 관련 전역 변수는 기존 호출부 호환성을 위해 전역 namespace에 남아 있고,
 * 조작 함수만 atoms::domain namespace에 둔다.
 * @warning cell matrix 저장 방식이나 좌표 변환 규칙을 바꾸면 AtomsTemplate::createUnitCell(),
 * AtomEditorUI, PeriodicTableUI, SurroundingAtomManager, BZPlotController, file I/O parser 경로를
 * 함께 확인해야 한다.
 */
#pragma once

#include <vector>
#include <vtkSmartPointer.h>
#include <vtkActor.h>

class AtomsTemplate;

/**
 * @brief 현재 unit cell의 lattice matrix와 파생 inverse matrix 상태를 보관한다.
 *
 * @details matrix는 세 lattice vector를 3x3 row-major 배열로 저장한다. invmatrix는
 * Cartesian 좌표를 fractional 좌표로 되돌릴 때 사용하는 inverse matrix이며, matrix가
 * 갱신될 때 calculateInverseMatrix()로 다시 계산해야 한다.
 *
 * @note modified는 CellInfoUI 편집 적용 여부를 추적한다. hasCell은 유효한 unit cell actor와
 * cell matrix가 있는지 나타내며, setCellMatrix()가 아니라 AtomsTemplate의 create/clear
 * unit cell 경로에서 주로 갱신된다.
 */
struct CellInfo {
    float matrix[3][3];    ///< Unit cell lattice vector 3x3 matrix.
    float invmatrix[3][3]; ///< Cartesian -> fractional 변환용 inverse matrix.
    bool modified;         ///< UI 또는 loader가 matrix 변경을 적용 대기 중이면 true.
    bool hasCell;          ///< 현재 scene에 유효한 unit cell이 정의되어 있으면 true.
    
    /**
     * @brief identity matrix와 no-cell 상태로 초기화한다.
     *
     * @post matrix와 invmatrix는 모두 identity이고, modified/hasCell은 false이다.
     */
    CellInfo() {
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                matrix[i][j] = (i == j) ? 1.0f : 0.0f;
                invmatrix[i][j] = (i == j) ? 1.0f : 0.0f;
            }
        }
        modified = false;
        hasCell = false;
    }
};

extern CellInfo cellInfo; ///< atoms 기능이 공유하는 현재 unit cell domain 상태.
extern std::vector<vtkSmartPointer<vtkActor>> cellEdgeActors; ///< legacy unit cell edge actor 목록.
extern bool cellVisible; ///< 현재 unit cell 표시 여부.

namespace atoms::domain {
/**
 * @brief unit cell 표시 flag를 갱신한다.
 *
 * @param[in] visible true이면 unit cell을 표시 대상으로 취급한다.
 * @post cellVisible 값만 변경하며 renderer actor visibility 변경은 호출부가 담당한다.
 */
void setCellVisible(bool visible);

/**
 * @brief unit cell 표시 flag를 반환한다.
 *
 * @return cellVisible의 현재 값.
 */
bool isCellVisible();

/**
 * @brief 현재 유효한 unit cell이 정의되어 있는지 반환한다.
 *
 * @return cellInfo.hasCell 값.
 */
bool hasUnitCell();

/**
 * @brief 전역 cell matrix를 교체하고 inverse matrix를 즉시 재계산한다.
 *
 * @param[in] matrix 새 lattice vector 3x3 matrix.
 * @post cellInfo.matrix와 cellInfo.invmatrix가 갱신된다.
 *
 * @note 이 함수는 hasCell, modified, unit cell actor를 직접 변경하지 않는다. 화면 반영은
 * AtomsTemplate::createUnitCell() 또는 applyCellChanges() 경로에서 수행한다.
 */
void setCellMatrix(const float matrix[3][3]);

/**
 * @brief 현재 cell matrix를 호출자가 제공한 배열로 복사한다.
 *
 * @param[out] out cellInfo.matrix 값을 받을 3x3 배열.
 */
void getCellMatrix(float out[3][3]);

/**
 * @brief 현재 inverse cell matrix를 호출자가 제공한 배열로 복사한다.
 *
 * @param[out] out cellInfo.invmatrix 값을 받을 3x3 배열.
 */
void getCellInverse(float out[3][3]);

/**
 * @brief cell matrix 편집 적용 대기 flag를 설정한다.
 *
 * @param[in] modified true이면 edit 종료 시 applyCellChanges()가 필요한 상태이다.
 */
void setCellModified(bool modified);

/**
 * @brief cell matrix 편집 적용 대기 여부를 반환한다.
 *
 * @return cellInfo.modified 값.
 */
bool isCellModified();

/**
 * @brief 수정된 cell matrix를 inverse matrix, atom fractional 좌표, unit cell renderer에 반영한다.
 *
 * @param[in,out] parent unit cell actor와 surrounding atom 재생성을 위임할 AtomsTemplate facade.
 *
 * @details CellInfoUI가 edit mode 종료 시 호출하는 적용 경로이다. inverse matrix를 재계산하고
 * 기존 unit cell actor를 제거한 뒤 새 matrix로 다시 생성한다. 이후 createdAtoms와
 * surroundingAtoms의 현재/임시 fractional 좌표를 새 inverse matrix 기준으로 동기화한다.
 *
 * @pre parent는 유효해야 한다.
 * @post parent가 batch guard를 통해 호출한 경우 renderer 갱신이 batch에 포함된다.
 * @warning parent가 nullptr이면 로그만 남기고 아무 상태도 변경하지 않는다.
 */
void applyCellChanges(::AtomsTemplate* parent);

/**
 * @brief 3x3 cell matrix의 inverse matrix를 계산한다.
 *
 * @param[in] matrix inverse를 계산할 3x3 matrix.
 * @param[out] inverse 계산된 inverse matrix를 받을 3x3 배열.
 *
 * @post determinant가 0에 가까우면 inverse를 identity로 되돌리고 warning 로그를 남긴다.
 */
void calculateInverseMatrix(const float matrix[3][3], float inverse[3][3]);

/**
 * @brief Cartesian 좌표를 현재 cell inverse 기준 fractional 좌표로 변환한다.
 *
 * @param[in] cartesian 변환할 Cartesian 좌표.
 * @param[out] fractional 변환 결과 fractional 좌표.
 * @param[in] invmatrix Cartesian -> fractional 변환에 사용할 inverse matrix.
 */
void cartesianToFractional(const float cartesian[3], float fractional[3], const float invmatrix[3][3]);

/**
 * @brief Fractional 좌표를 cell matrix 기준 Cartesian 좌표로 변환한다.
 *
 * @param[in] fractional 변환할 fractional 좌표.
 * @param[out] cartesian 변환 결과 Cartesian 좌표.
 * @param[in] matrix fractional -> Cartesian 변환에 사용할 cell matrix.
 */
void fractionalToCartesian(const float fractional[3], float cartesian[3], const float matrix[3][3]);
} // namespace atoms::domain
