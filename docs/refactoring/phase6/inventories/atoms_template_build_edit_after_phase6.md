# AtomsTemplate Build/Edit 사후 inventory after Phase 6

작성일: 2026-08-21

## Public compatibility facade

| 위치 | API | Phase 6 평가 |
| --- | --- | --- |
| `src/atoms/atoms_template.h:591-594` | `RequestBuilderSection()`, `RequestEditorSection()` | App 직접 호출은 제거했지만 legacy gateway가 호출하는 compatibility API로 유지했다. |
| `src/atoms/atoms_template.h:620-635` | Build/Edit window render wrapper | App 직접 호출은 제거했지만 legacy gateway와 기존 collapsed `Render()` 계약 보존용 wrapper로 유지했다. |
| `src/atoms/atoms_template.cpp:1769-1794` | section request 구현 | 기존 flag/focus 의미를 바꾸지 않고 gateway target으로 유지했다. |
| `src/atoms/atoms_template.cpp:2114-2219` | split window render wrapper | wrapper 내부 content renderer를 `ui/build`, `ui/edit`로 위임한다. |

## UI ownership과 friend

| 위치 | 내용 | Phase 6 평가 |
| --- | --- | --- |
| `src/atoms/atoms_template.cpp:1451-1452` | Build/Edit UI instance 생성 제거 | constructor는 `BZPlotUI`, `ChargeDensityUI`만 직접 생성하고 Build/Edit UI 소유권은 wrapper로 이동했다. |
| `src/atoms/atoms_template.h:1670` | `m_bzPlotUI` | BZ Plot은 Utilities/legacy scope라 유지했다. |
| `src/atoms/ui/atoms_template_main_window_ui.cpp:34-54` | collapsed Build/Edit content | 기존 `Render(bool* openBuilder, bool* openEditor)` path도 `BuildWindows`/`EditWindows`를 통해 렌더링한다. |
| `src/atoms/atoms_template.h:1678-1684` | Build/Edit gateway/UI friend | private legacy apply/render helper 접근을 compatibility friend로 한정해 유지했다. |

## 제거된 direct ownership

다음 `AtomsTemplate` member ownership은 제거했다.

- `m_periodicTableUI`
- `m_bravaisLatticeUI`
- `m_atomEditorUI`
- `m_bondUI`
- `m_cellInfoUI`

## 남은 legacy 책임

- `src/atoms/atoms_template.cpp:3032` 이후 Bravais lattice 실제 적용, `:3460` 이후 atom sphere 생성, `:3611` 이후 atom/cell apply 구현은 아직 legacy scene/renderer owner인 `AtomsTemplate`에 남아 있다.
- Phase 6 목적은 기능 추가가 아니라 호출 책임 분리이므로 legacy implementation body는 직접 재작성하지 않았다.

