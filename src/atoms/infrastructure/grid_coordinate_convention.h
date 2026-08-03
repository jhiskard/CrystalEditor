/**
 * @file grid_coordinate_convention.h
 * @brief volumetric grid sample이 cell 내부 어느 위치를 나타내는지 공유하는 enum 선언.
 *
 * @details XSF DATAGRID_3D, CHGCAR, downsampled grid처럼 값 배열은 비슷해 보여도
 * index를 실제 cell 좌표로 해석하는 방식이 다를 수 있다. Parser는 원본 파일의 sample
 * convention을 이 enum으로 기록하고, renderer/UI는 같은 convention을 사용해 origin과
 * spacing을 계산한다.
 */
#pragma once

namespace atoms {
namespace infrastructure {

/**
 * @brief grid index를 cell 내부 위치로 변환하는 규칙.
 *
 * 각 축의 index `i`, 축 방향 grid 개수 `n`, cell vector `vector`, 원점 `origin`에 대해
 * sample position `p(i)`를 계산하는 방식을 구분한다.
 */
enum class GridCoordinateConvention {
    /**
     * @brief 주기적 grid point convention.
     *
     * `p(i) = origin + i / n * vector`로 해석한다. CHGCAR/VASP volumetric grid의 기본
     * convention이며, 마지막 sample은 cell endpoint와 중복되지 않는다.
     */
    PeriodicPoint,

    /**
     * @brief 양 끝점을 포함하는 grid point convention.
     *
     * `p(i) = origin + i / (n - 1) * vector`로 해석한다. downsampled grid 등 endpoint를
     * 명시적으로 포함해야 하는 데이터에 사용한다.
     */
    EndpointPoint,

    /**
     * @brief cell 내부 voxel 중심에 sample이 놓이는 convention.
     *
     * `p(i) = origin + (i + 0.5) / n * vector`로 해석한다. XSF DATAGRID_3D의 기본
     * convention이며, sample이 cell boundary가 아니라 각 grid cell 중심을 대표한다.
     */
    CellCentered
};

} // namespace infrastructure
} // namespace atoms
