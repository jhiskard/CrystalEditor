# Phase 12 최종 source tree inventory

작성일: 2026-09-21

상태: 자동 검증 PASS, 최종 구조 blocker resolved, 수동 smoke PASS, Phase 12 completed.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_r_final_blocker_close/`

## Root 활성 source

`src` root 활성 C/C++ 파일:

- `src/main.cpp`
- `src/bind_function.cpp`

판정: PASS. 두 파일은 Phase 12 host contract 예외다.

근거 로그:

- `root_active_source_scan.log`

## 제거 대상 path

다음 path는 모두 존재하지 않는다.

- `src/atoms/atoms_template.cpp`
- `src/atoms/atoms_template.h`
- `src/atoms/ui`
- `src/build/infrastructure`
- `src/edit/infrastructure`
- `src/windows/infrastructure`
- `src/utilities/domain`
- `src/utilities/infrastructure`
- `src/viewer/domain`
- `src/ui/common`
- `src/icon`
- `src/ui/mesh`
- `src/atoms/application`

판정: PASS.

근거 로그:

- `final_path_existence_scan.log`
- `atoms_application_path_scan.log`

## CMake source list

- old root/non-target CMake scan: PASS, match 없음.
- CMake source/header existence scan: PASS.
- P12-R에서 `src/atoms/application` 잔류 header를 `src/common`으로 이동했고, CMake source list도 새 경로로 갱신했다.

근거 로그:

- `cmake_old_root_non_target_scan.log`
- `cmake_source_list_scan.log`
- `cmake_source_existence.log`

## Active source directory 구조

현재 active source는 목표 구조의 주요 target directory 아래에 있다.

- `src/atoms/domain`
- `src/atoms/infrastructure`
- `src/build/application`
- `src/build/domain`
- `src/common`
- `src/config`
- `src/data/application`
- `src/data/domain`
- `src/data/infrastructure`
- `src/edit/application`
- `src/edit/domain`
- `src/enum`
- `src/file/application`
- `src/file/domain`
- `src/file/infrastructure`
- `src/macro`
- `src/measurement/application`
- `src/measurement/domain`
- `src/measurement/infrastructure`
- `src/mesh/application`
- `src/mesh/domain`
- `src/mesh/infrastructure`
- `src/platform`
- `src/settings/application`
- `src/ui/*`
- `src/utilities/application`
- `src/utilities/brillouin_zone`
- `src/viewer/application`
- `src/viewer/infrastructure`
- `src/windows/application`
- `src/windows/domain`

## Boundary blocker

P12-L에서 확인된 다음 blocker는 P12-M부터 P12-R까지의 추가 패키지로 제거되었다.

- UI가 infrastructure concrete를 직접 include하지 않아야 한다.
- application/domain은 VTK, Emscripten, legacy singleton 직접 호출을 갖지 않아야 한다.
- `src/atoms/application` 같은 계획 외 application facade 경로가 남지 않아야 한다.

자동 검증 결과:

- UI infrastructure residual scan: PASS, no match.
- application/domain singleton refined scan: PASS, no match.
- application/domain VTK/Emscripten refined scan: PASS, no match.
- application/domain ImGui refined scan: PASS, no match.
- `src/atoms/application` path scan: PASS, no match.

근거 로그:

- `ui_infrastructure_residual_scan.log`
- `application_domain_singleton_scan.log`
- `application_domain_vtk_emscripten_scan.log`
- `application_domain_imgui_scan.log`
- `atoms_application_path_scan.log`

Blocker 판정:

- `P12-BLOCKER-FINAL-BOUNDARY-001`: RESOLVED by automated scans, build validation, and manual smoke.

기대 잔류:

- 코드/소스 경계 기준 잔류 없음.
- 수동 smoke에서 특이사항 없음이 확인되어 Phase 12 completed 상태로 전환했다.
