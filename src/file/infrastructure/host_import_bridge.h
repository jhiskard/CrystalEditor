#pragma once

/**
 * @file host_import_bridge.h
 * @brief Browser 기반 structure import file dialog host adapter를 선언한다.
 *
 * @details Phase 5에서 browser/host file dialog JavaScript는 이 infrastructure 경계가 소유한다.
 * FileLoader는 embind/static compatibility 함수 이름만 유지하고 실제 picker 호출을 위임한다.
 *
 * @warning 선택된 파일은 MemFS root에 같은 파일명으로 올라가고, embind `handleStructureFile(file.name)`
 * 이름을 통해 기존 routing 경로로 들어가야 한다.
 */

namespace file::infrastructure {

/**
 * @brief 구조 파일 선택용 browser file input을 열고 선택 파일을 MemFS와 embind 경로로 전달한다.
 *
 * @post 선택 파일은 `VtkModule.FS.createDataFile('/', file.name, ...)`로 생성되고
 * `VtkModule.handleStructureFile(file.name)`이 호출된다.
 */
void OpenBrowserStructureFileDialog();

/**
 * @brief 일반 mesh 파일 선택 dialog를 열고 `.vtk/.vtu/.unv` MemFS 전달 계약을 실행한다.
 *
 * @param[in] useMainThread true이면 `loadArrayBuffer(file.name, true)`, false이면
 * `processFileInBackground(file.name, true)`로 전달한다.
 */
void OpenBrowserMeshFileDialog(bool useMainThread);

/**
 * @brief File System Access API 기반 streaming mesh file dialog를 연다.
 *
 * @param[in] useMainThread close 후 즉시 main thread load를 호출할지 여부.
 *
 * @post JS chunk는 `_malloc` buffer와 `writeChunk(file.name, offset, ptr, length)`를 거쳐
 * MemFS `FILE*`로 전달되고 기존 close/load callback 이름을 유지한다.
 */
void OpenBrowserMeshStreamingFileDialog(bool useMainThread);

/**
 * @brief legacy XSF 전용 file dialog를 열고 기존 `loadArrayBuffer(file.name, true)` 경로로 전달한다.
 */
void OpenBrowserXsfFileDialog();

/**
 * @brief XSF DATAGRID_3D 전용 file dialog를 열고 `handleXSFGridFile(file.name)` 경로로 전달한다.
 */
void OpenBrowserXsfGridFileDialog();

/**
 * @brief CHGCAR 전용 file dialog를 열고 `loadChgcarFile(file.name)` 경로로 전달한다.
 */
void OpenBrowserChgcarFileDialog();

} // namespace file::infrastructure
