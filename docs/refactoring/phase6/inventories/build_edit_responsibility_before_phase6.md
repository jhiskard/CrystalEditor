# Build/Edit 책임 기준선 inventory before Phase 6

작성일: 2026-08-21

## 기준 평가

Phase 5 완료 상태에서는 File 기능 책임이 분리되었지만 Build/Edit 기능은 아직 `AtomsTemplate`와 `App`에 직접 연결되어 있다.

## Build 책임 위치

| 책임 | 현재 위치 | 기준선 평가 |
| --- | --- | --- |
| Build menu `Add atoms` 진입 | `src/app.cpp:431` | App callback이 `AtomsTemplate::Instance().RequestBuilderSection()`을 직접 호출한다. |
| Build menu `Bravais Lattice Templates` 진입 | `src/app.cpp:436-437` | App callback이 legacy builder section request를 직접 호출한다. |
| Periodic Table window render | `src/app.cpp:582`, `src/atoms/atoms_template.cpp:2141-2158` | App이 `AtomsTemplate` render wrapper를 직접 호출하고 wrapper가 `atoms::ui::PeriodicTableUI`를 렌더링한다. |
| Crystal Templates window render | `src/app.cpp:585`, `src/atoms/atoms_template.cpp:2122-2139` | App이 `AtomsTemplate` render wrapper를 직접 호출하고 wrapper가 `atoms::ui::BravaisLatticeUI`를 렌더링한다. |
| atom 생성 | `src/atoms/ui/periodic_table_ui.cpp:390`, `:408`, `src/atoms/atoms_template.cpp:3460` | UI가 parent `AtomsTemplate::createAtomSphere()`에 직접 위임한다. |
| Bravais lattice 적용 | `src/atoms/ui/bravais_lattice_ui.cpp:467`, `:503`, `:517`, `src/atoms/atoms_template.cpp:3032` | UI가 parent `AtomsTemplate::setBravaisLattice()`에 직접 위임한다. |

## Edit 책임 위치

| 책임 | 현재 위치 | 기준선 평가 |
| --- | --- | --- |
| Edit menu `Atoms` 진입 | `src/app.cpp:416` | App callback이 `AtomsTemplate::Instance().RequestEditorSection()`을 직접 호출한다. |
| Edit menu `Bonds` 진입 | `src/app.cpp:421` | App callback이 legacy editor section request를 직접 호출한다. |
| Edit menu `Cell` 진입 | `src/app.cpp:426` | App callback이 legacy editor section request를 직접 호출한다. |
| Created Atoms window render | `src/app.cpp:591`, `src/atoms/atoms_template.cpp:2179-2196` | App이 `AtomsTemplate` render wrapper를 직접 호출하고 wrapper가 `atoms::ui::AtomEditorUI`를 렌더링한다. |
| Bonds Management window render | `src/app.cpp:594`, `src/atoms/atoms_template.cpp:2198-2215` | App이 `AtomsTemplate` render wrapper를 직접 호출하고 wrapper가 `atoms::ui::BondUI`를 렌더링한다. |
| Cell Information window render | `src/app.cpp:597`, `src/atoms/atoms_template.cpp:2217-2234` | App이 `AtomsTemplate` render wrapper를 직접 호출하고 wrapper가 `atoms::ui::CellInfoUI`를 렌더링한다. |
| atom 편집 적용 | `src/atoms/ui/atom_editor_ui.cpp:89`, `:817`, `:865`, `src/atoms/atoms_template.cpp:3611` | UI가 parent `AtomsTemplate::applyAtomChanges()`에 직접 위임한다. |
| bond 편집/생성/삭제 | `src/atoms/ui/bond_ui.cpp:55-74`, `:90-203` | UI가 parent bond API와 batch guard를 직접 호출한다. |
| cell 편집 적용 | `src/atoms/ui/cell_info_ui.cpp:36`, `src/atoms/atoms_template.cpp:3632` | UI가 parent `AtomsTemplate::applyCellChanges()`에 직접 위임한다. |

## Phase 6 분리 방향

- 메뉴 진입은 `build/application/BuildActions`, `edit/application/EditActions` facade를 통해 호출한다.
- legacy `AtomsTemplate` 호출은 `build/infrastructure`, `edit/infrastructure` gateway로 모은다.
- Build UI 파일은 `src/ui/build`, Edit UI 파일은 `src/ui/edit`로 이동한다.
- 위험한 parent direct access는 service/gateway 호출로 작게 감싸고, 남는 direct ownership/friend 의존은 결과서에 전환기 잔여부로 기록한다.

