#pragma once

/**
 * @file host_import_bridge.h
 * @brief Browser 기반 structure import file dialog host adapter를 선언한다.
 *
 * @details Phase 1의 첫 import adapter는 통합 structure import picker만 분리한다. mesh, XSF legacy,
 * XSF grid, CHGCAR 전용 picker는 아직 FileLoader에 남겨 전환기 inventory에 기록한다.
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

} // namespace file::infrastructure
