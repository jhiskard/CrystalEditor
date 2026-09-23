# `src/edit` 디렉터리 생성 예정 코드파일 예시

작성일: 2026-08-04

## 1. 목적

이 문서는 기능 기반 리팩터링 후 `src/edit` 하위의 `application`, `domain`, `infrastructure` 디렉터리에 어떤 코드파일을 둘 수 있는지 예시를 제시한다. Edit 메뉴의 현재 항목은 Atoms, Bonds, Cell이며, 이 기능들은 UI에서 호출되지만 실제 상태 변경은 edit feature service가 담당하도록 분리한다.

## 2. 목표 구조 예시

```text
src/edit/
  application/
    edit_actions.h
    edit_actions.cpp
    edit_section.h
    atom_edit_service.h
    atom_edit_service.cpp
    bond_edit_service.h
    bond_edit_service.cpp
    cell_edit_service.h
    cell_edit_service.cpp
    edit_command_result.h
    edit_context.h

  domain/
    atom_edit_command.h
    atom_edit_command.cpp
    atom_selection.h
    atom_selection.cpp
    atom_edit_model.h
    bond_edit_command.h
    bond_edit_command.cpp
    bond_edit_model.h
    cell_edit_command.h
    cell_edit_command.cpp
    cell_edit_model.h
    edit_error.h
    edit_transaction.h

  infrastructure/
    atoms_template_edit_gateway.h
    atoms_template_edit_gateway.cpp
    mesh_edit_gateway.h
    mesh_edit_gateway.cpp
    edit_render_invalidator.h
    edit_render_invalidator.cpp
```

## 3. `src/ui`에서 `application` 계층을 호출하는 형태

`src/ui`는 ImGui를 직접 사용하는 계층이고, `src/edit/application`은 실제 Edit use case를 제공하는 계층이다. 따라서 UI는 domain이나 infrastructure를 직접 조작하지 않고, application의 action/service만 호출한다.

기본 호출 흐름:

```text
src/ui/menu/main_menu_bar.cpp
  -> edit::application::EditActions
    -> edit::application::AtomEditService / BondEditService / CellEditService
      -> edit::domain command/model
      -> edit::infrastructure gateway
        -> legacy AtomsTemplate / MeshManager / VtkViewer
```

### 3.1 Edit 메뉴에서 `EditActions` 호출

`src/ui/menu/main_menu_bar.cpp`는 메뉴 항목을 그리고, 클릭 이벤트가 발생하면 `EditActions`에 의도를 전달한다. 이 파일은 ImGui를 include하지만 `AtomsTemplate`, `BondManager`, `CellManager` 같은 concrete 객체는 include하지 않는다.

예상 코드 형태:

```cpp
#include "edit/application/edit_actions.h"

namespace ui::menu {

class MainMenuBar {
public:
    explicit MainMenuBar(edit::application::EditActions& editActions)
        : m_editActions(editActions) {}

    void renderEditMenu() {
        if (ImGui::BeginMenu("  Edit")) {
            if (ImGui::MenuItem("Atoms")) {
                m_editActions.openSection(edit::application::EditSection::Atoms);
            }

            if (ImGui::MenuItem("Bonds")) {
                m_editActions.openSection(edit::application::EditSection::Bonds);
            }

            if (ImGui::MenuItem("Cell")) {
                m_editActions.openSection(edit::application::EditSection::Cell);
            }

            ImGui::EndMenu();
        }
    }

private:
    edit::application::EditActions& m_editActions;
};

}
```

이 구조에서 메뉴는 "어떤 기능을 실행할지"만 결정한다. 창을 열고 focus를 예약하거나 기존 `AtomsTemplate::RequestEditorSection()`으로 연결하는 세부 사항은 `EditActions`가 맡는다.

### 3.2 Atom 편집 panel에서 `AtomEditService` 호출

`src/ui/edit/atom_editor_panel.cpp`는 table, input, button 같은 ImGui widget을 그리고, 사용자가 값을 바꾸면 `AtomEditService`에 command를 전달한다.

예상 코드 형태:

```cpp
#include "edit/application/atom_edit_service.h"
#include "edit/domain/atom_edit_model.h"

namespace ui::edit {

class AtomEditorPanel {
public:
    explicit AtomEditorPanel(edit::application::AtomEditService& atomService)
        : m_atomService(atomService) {}

    void render() {
        // ImGui input 값은 UI local state로만 보관한다.
        if (ImGui::Button("Apply Position")) {
            edit::domain::AtomPositionEdit edit {};
            edit.atomId = m_selectedAtomId;
            edit.x = m_position[0];
            edit.y = m_position[1];
            edit.z = m_position[2];
            edit.fractional = m_useFractionalCoords;

            const auto result = m_atomService.updatePosition(edit);
            m_lastError = result.message;
        }

        if (!m_lastError.empty()) {
            ImGui::TextWrapped("%s", m_lastError.c_str());
        }
    }

private:
    edit::application::AtomEditService& m_atomService;
    uint32_t m_selectedAtomId = 0;
    double m_position[3] {};
    bool m_useFractionalCoords = false;
    std::string m_lastError;
};

}
```

UI panel은 command 생성과 결과 표시만 담당한다. 좌표 검증, fractional/cartesian 처리, renderer 갱신 요청은 `AtomEditService`와 그 아래 계층으로 내려간다.

### 3.3 Cell 편집 panel에서 조회와 변경을 분리

Cell UI는 현재 cell 상태를 읽어 표시하고, 사용자가 Apply를 누를 때만 변경 command를 보낸다.

예상 코드 형태:

```cpp
void CellInfoPanel::render() {
    const auto model = m_cellService.currentCell();
    copyVectorsToUiState(model.vectors);

    if (ImGui::Button("Apply Cell")) {
        edit::domain::CellVectorEdit edit {};
        copyUiStateToVectors(edit.vectors);
        m_cellService.updateCellVectors(edit);
    }
}
```

조회 model과 변경 command를 분리하면 UI가 내부 domain container를 직접 수정하는 일을 막을 수 있다.

### 3.4 UI composition 예시

`App` 또는 향후 `AppShell`은 UI 객체를 만들 때 application service를 주입한다. UI는 service의 소유자가 아니며, 참조만 사용한다.

예상 구성:

```cpp
struct UiServices {
    edit::application::EditActions* editActions = nullptr;
    edit::application::AtomEditService* atomEditService = nullptr;
    edit::application::BondEditService* bondEditService = nullptr;
    edit::application::CellEditService* cellEditService = nullptr;
};

class AppShell {
public:
    explicit AppShell(UiServices services)
        : m_menu(*services.editActions)
        , m_atomPanel(*services.atomEditService)
        , m_bondPanel(*services.bondEditService)
        , m_cellPanel(*services.cellEditService) {}

private:
    ui::menu::MainMenuBar m_menu;
    ui::edit::AtomEditorPanel m_atomPanel;
    ui::edit::BondEditorPanel m_bondPanel;
    ui::edit::CellInfoPanel m_cellPanel;
};
```

### 3.5 include 경계 규칙

허용:

- `src/ui/edit/*` -> `src/edit/application/*`
- `src/ui/edit/*` -> `src/edit/domain/*` 중 command/model 같은 순수 타입
- `src/ui/menu/*` -> `src/edit/application/edit_actions.h`

금지:

- `src/ui/edit/*` -> `src/edit/infrastructure/*`
- `src/ui/edit/*` -> `src/atoms/atoms_template.h`
- `src/ui/edit/*` -> `src/vtk_viewer.h`
- `src/edit/application/*` -> ImGui include

전환기에는 기존 UI 파일이 아직 singleton을 직접 호출할 수 있다. 다만 파일을 `src/ui/edit`로 이동한 뒤에는 직접 호출을 application service로 점진 교체하고, legacy 호출은 `src/edit/infrastructure` gateway에 모은다.

## 4. `application` 계층

`application`은 UI 메뉴와 panel에서 호출하는 use case 계층이다. ImGui를 include하지 않고, domain command와 infrastructure gateway를 조합해 실제 편집 기능을 실행한다.

### 4.1 `edit_actions.h/cpp`

역할:

- Edit 메뉴에서 호출하는 상위 facade.
- Atoms/Bonds/Cell 메뉴 클릭 시 관련 창을 열고, 해당 편집 section으로 focus를 요청한다.
- 전환기에는 기존 `AtomsTemplate::RequestEditorSection()` 호출을 gateway 뒤로 감춘다.

예상 API:

```cpp
namespace edit::application {

enum class EditSection {
    Atoms,
    Bonds,
    Cell
};

class EditActions {
public:
    void openSection(EditSection section);
};

}
```

### 4.2 `atom_edit_service.h/cpp`

역할:

- atom 추가, 삭제, 선택, 좌표/원소/색상/반지름 변경 같은 atom 편집 use case를 제공한다.
- UI의 atom editor panel은 이 service만 호출한다.

예상 API:

```cpp
namespace edit::application {

class AtomEditService {
public:
    EditCommandResult selectAtom(uint32_t atomId);
    EditCommandResult clearSelection();
    EditCommandResult updatePosition(const domain::AtomPositionEdit& edit);
    EditCommandResult updateElement(const domain::AtomElementEdit& edit);
    EditCommandResult removeSelectedAtoms();
};

}
```

### 4.3 `bond_edit_service.h/cpp`

역할:

- bond 생성, 삭제, visibility 변경, bond style 변경 use case를 제공한다.
- 기존 `BondUI`가 직접 `AtomsTemplate`/`BondManager`에 접근하던 흐름을 흡수한다.

예상 API:

```cpp
namespace edit::application {

class BondEditService {
public:
    EditCommandResult createBond(const domain::BondCreateCommand& command);
    EditCommandResult removeBond(uint32_t bondId);
    EditCommandResult setBondVisible(uint32_t bondId, bool visible);
    EditCommandResult updateBondStyle(const domain::BondStyleEdit& edit);
};

}
```

### 4.4 `cell_edit_service.h/cpp`

역할:

- lattice vector, cell visibility, fractional/cartesian 변환 관련 use case를 제공한다.
- UI panel은 cell state를 조회하고 변경 command만 전달한다.

예상 API:

```cpp
namespace edit::application {

class CellEditService {
public:
    domain::CellEditModel currentCell() const;
    EditCommandResult updateCellVectors(const domain::CellVectorEdit& edit);
    EditCommandResult setCellVisible(bool visible);
    EditCommandResult applyCellTransform(const domain::CellTransformCommand& command);
};

}
```

### 4.5 `edit_context.h`

역할:

- edit use case가 필요로 하는 gateway와 공통 service 묶음.
- 거대한 singleton 직접 참조 대신 작은 interface를 주입하기 위한 context.

예상 구성:

```cpp
namespace edit::application {

struct EditContext {
    IAtomEditGateway* atomGateway = nullptr;
    IBondEditGateway* bondGateway = nullptr;
    ICellEditGateway* cellGateway = nullptr;
    IEditRenderInvalidator* renderInvalidator = nullptr;
};

}
```

## 5. `domain` 계층

`domain`은 Edit 기능의 순수 모델과 command를 둔다. ImGui, VTK, Emscripten, App, AtomsTemplate을 include하지 않는다.

### 5.1 `atom_selection.h/cpp`

역할:

- 선택된 atom id 목록, 단일/다중 선택, toggle, clear 같은 selection 규칙을 관리한다.

예상 API:

```cpp
namespace edit::domain {

class AtomSelection {
public:
    void select(uint32_t atomId);
    void toggle(uint32_t atomId);
    void clear();
    bool contains(uint32_t atomId) const;
    const std::vector<uint32_t>& selectedIds() const;
};

}
```

### 5.2 `atom_edit_model.h`

역할:

- UI와 service 사이에서 주고받는 atom 편집 데이터 구조.

예상 타입:

```cpp
namespace edit::domain {

struct AtomPositionEdit {
    uint32_t atomId = 0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    bool fractional = false;
};

struct AtomElementEdit {
    uint32_t atomId = 0;
    std::string symbol;
};

}
```

### 5.3 `bond_edit_model.h`

역할:

- bond 생성/편집에 필요한 순수 데이터 구조를 둔다.

예상 타입:

```cpp
namespace edit::domain {

struct BondCreateCommand {
    uint32_t atomIdA = 0;
    uint32_t atomIdB = 0;
};

struct BondStyleEdit {
    uint32_t bondId = 0;
    double radius = 0.05;
    bool visible = true;
};

}
```

### 5.4 `cell_edit_model.h`

역할:

- cell vector와 표시 상태를 표현하는 순수 모델.

예상 타입:

```cpp
namespace edit::domain {

struct CellEditModel {
    double vectors[3][3] {};
    bool visible = true;
};

struct CellVectorEdit {
    double vectors[3][3] {};
};

}
```

### 5.5 `edit_transaction.h`

역할:

- 여러 edit command를 하나의 작업 단위로 묶기 위한 transaction 모델.
- 향후 undo/redo 또는 batch update로 확장할 수 있다.

## 6. `infrastructure` 계층

`infrastructure`는 현재 코드베이스의 concrete 객체와 새 edit application 계층을 연결한다. 전환기에는 기존 `AtomsTemplate`, `MeshManager`, `VtkViewer` singleton 호출이 이 계층에 남는다.

### 6.1 `atoms_template_edit_gateway.h/cpp`

역할:

- `AtomEditService`, `BondEditService`, `CellEditService`가 기존 `AtomsTemplate` 기능을 사용할 수 있게 하는 adapter.
- 전환기에는 기존 public API 또는 필요한 최소 wrapper를 호출한다.

예상 API:

```cpp
namespace edit::infrastructure {

class AtomsTemplateEditGateway final
    : public application::IAtomEditGateway,
      public application::IBondEditGateway,
      public application::ICellEditGateway {
public:
    application::EditCommandResult updateAtomPosition(
        const domain::AtomPositionEdit& edit) override;

    application::EditCommandResult createBond(
        const domain::BondCreateCommand& command) override;

    application::EditCommandResult updateCellVectors(
        const domain::CellVectorEdit& edit) override;
};

}
```

### 6.2 `mesh_edit_gateway.h/cpp`

역할:

- edit 기능이 ModelTree나 MeshManager 상태와 동기화해야 할 때 사용하는 adapter.
- 예: structure id, selected mesh id, visibility sync.

### 6.3 `edit_render_invalidator.h/cpp`

역할:

- edit 작업 후 viewer redraw가 필요할 때 호출하는 작은 adapter.
- 내부적으로는 전환기에 `VtkViewer::Instance().RequestRender()`를 호출한다.

예상 API:

```cpp
namespace edit::infrastructure {

class EditRenderInvalidator final : public application::IEditRenderInvalidator {
public:
    void requestRender() override;
};

}
```

## 7. 전체 연결 흐름 요약

UI 파일은 `src/edit`이 아니라 `src/ui/edit` 아래에 둔다.

```text
src/ui/edit/
  atom_editor_panel.h
  atom_editor_panel.cpp
  bond_editor_panel.h
  bond_editor_panel.cpp
  cell_info_panel.h
  cell_info_panel.cpp
```

연결 방식:

- `src/ui/menu/main_menu_bar.cpp`는 `edit::application::EditActions::openSection(EditSection::Atoms)`를 호출한다.
- `src/ui/edit/atom_editor_panel.cpp`는 ImGui table/input을 그리고 `AtomEditService`에 command를 전달한다.
- `AtomEditService`는 domain command를 검증하고 `AtomsTemplateEditGateway`를 통해 현재 legacy 구현에 반영한다.
- 작업 성공 후 `IEditRenderInvalidator::requestRender()`를 호출한다.

## 8. 초기 리팩터링 순서 제안

1. `src/edit/application/edit_section.h`와 `edit_actions.h/cpp`를 먼저 만든다.
2. `EditActions`는 초기에는 기존 `AtomsTemplate::RequestEditorSection()`과 window focus 흐름을 감싼다.
3. `src/ui/menu/main_menu_bar.cpp`가 생긴 뒤 Edit 메뉴에서 `EditActions`를 호출하도록 바꾼다.
4. `AtomEditorUI`, `BondUI`, `CellInfoUI`를 각각 `src/ui/edit`로 이동한다.
5. 이동 후 UI 내부의 직접 singleton 호출을 `AtomEditService`, `BondEditService`, `CellEditService`로 점진 교체한다.
6. service 내부 legacy 호출은 `src/edit/infrastructure/*gateway*`에 모은다.

## 9. 경계 확인 기준

완료 기준:

- `src/edit/domain`은 ImGui, VTK, Emscripten, App, AtomsTemplate을 include하지 않는다.
- `src/edit/application`은 ImGui를 include하지 않는다.
- 기존 singleton 직접 호출은 `src/edit/infrastructure` 또는 transitional facade에만 남는다.
- Edit 메뉴는 `EditActions`만 호출한다.
- UI panel은 `src/ui/edit` 아래에 있고, `src/edit`에는 UI toolkit 코드가 없다.
