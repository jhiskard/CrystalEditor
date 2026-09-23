# CMake Build Contract Inventory

작성일: 2026-08-07

## Source Path Contract

`build-wasm-windows.bat`는 로컬 `SRC_DIR`을 컨테이너 내부 `/work/webassembly/src`로 mount한다. 따라서 `CMakeLists.txt`에는 `webassembly/src/...` 경로가 유지된다.

## Build Target Contract

| 조건 | Link option / define |
| --- | --- |
| `WB_USE_PTHREADS=ON` | `-sUSE_PTHREADS=1`, `-sSHARED_MEMORY=1`, `-sMODULARIZE=1`, `-sEXPORT_NAME='createViewer'`, `WB_VSCODE_EXTENSION=0` |
| `WB_USE_PTHREADS=OFF` | `-sUSE_PTHREADS=0`, `callMain`, `_onBrowserResize`, `WB_VSCODE_EXTENSION=1` |

## Phase 0 변경 규칙

- 새 source file을 추가할 경우 `webassembly/src/...` 기준으로 CMake source list에 추가한다.
- `BUILD_TARGET=web`과 `BUILD_TARGET=vscode`의 export/runtime method 계약은 변경하지 않는다.

## Phase 0 Helper Source 등록

다음 파일은 Phase 0에서 추가했고, `CMakeLists.txt`의 executable source list에 `webassembly/src/...` 기준으로 등록했다.

- `webassembly/src/platform/build_profile.h`
- `webassembly/src/platform/host_capabilities.h`
- `webassembly/src/ui/menu/menu_visibility_policy.cpp`
- `webassembly/src/ui/menu/menu_visibility_policy.h`

## Helper 적용 후 Build Contract 확인

| 항목 | 확인 결과 |
| --- | --- |
| `BUILD_TARGET=web` | `WB_USE_PTHREADS=ON`, build 성공, `logs/build_web_after_helpers.log` |
| `BUILD_TARGET=vscode` | `WB_USE_PTHREADS=OFF`, build 성공, `logs/build_vscode_after_helpers.log` |
| web export option | `-sMODULARIZE=1`, `-sEXPORT_NAME='createViewer'` 유지 |
| vscode export option | `_onBrowserResize`, `callMain` 유지 |


## Baseline CMake Source Scan Excerpts

10:option(WB_USE_PTHREADS "Build WASM with pthreads enabled" ON)
11:#option(WB_USE_PTHREADS "Build WASM with pthreads enabled" OFF)
16:if (WB_USE_PTHREADS)
71:  webassembly/src/main.cpp
72:  webassembly/src/app.cpp                     webassembly/src/app.h
73:  webassembly/src/vtk_viewer.cpp              webassembly/src/vtk_viewer.h
74:  webassembly/src/mouse_interactor_style.cpp  webassembly/src/mouse_interactor_style.h
75:  webassembly/src/test_window.cpp             webassembly/src/test_window.h
76:  webassembly/src/font_manager.cpp            webassembly/src/font_manager.h
77:  webassembly/src/file_loader.cpp             webassembly/src/file_loader.h
78:  webassembly/src/bind_function.cpp
79:  webassembly/src/lcrs_tree.cpp               webassembly/src/lcrs_tree.h
80:  webassembly/src/mesh.cpp                    webassembly/src/mesh.h
81:  webassembly/src/mesh_manager.cpp            webassembly/src/mesh_manager.h
82:  webassembly/src/model_tree.cpp              webassembly/src/model_tree.h
83:  webassembly/src/custom_ui.cpp               webassembly/src/custom_ui.h
84:  webassembly/src/image.cpp                   webassembly/src/image.h
85:  webassembly/src/texture.cpp                 webassembly/src/texture.h
86:  webassembly/src/toolbar.cpp                 webassembly/src/toolbar.h
87:  webassembly/src/mesh_detail.cpp             webassembly/src/mesh_detail.h
88:  webassembly/src/unv_reader.cpp              webassembly/src/unv_reader.h
89:  webassembly/src/common/string_utils.cpp     webassembly/src/common/string_utils.h
90:  webassembly/src/common/colormap.cpp         webassembly/src/common/colormap.h
91:  webassembly/src/mesh_group.cpp              webassembly/src/mesh_group.h
92:  webassembly/src/mesh_group_detail.cpp       webassembly/src/mesh_group_detail.h
95:  webassembly/src/atoms/atoms_template.cpp 
96:  webassembly/src/atoms/atoms_template.h 
97:  webassembly/src/atoms/infrastructure/batch_update_system.cpp 
98:  webassembly/src/atoms/infrastructure/batch_update_system.h 
99:  webassembly/src/atoms/infrastructure/bond_renderer.cpp
100:  webassembly/src/atoms/infrastructure/bond_renderer.h
101:  webassembly/src/atoms/infrastructure/vtk_renderer.cpp 
102:  webassembly/src/atoms/infrastructure/vtk_renderer.h 
103:  webassembly/src/atoms/infrastructure/file_io_manager.cpp 
104:  webassembly/src/atoms/infrastructure/file_io_manager.h 
105:  webassembly/src/atoms/infrastructure/bz_plot_layer.cpp 
106:  webassembly/src/atoms/infrastructure/bz_plot_layer.h 
107:  webassembly/src/atoms/domain/atom_manager.cpp 
108:  webassembly/src/atoms/domain/atom_manager.h 
109:  webassembly/src/atoms/domain/bond_manager.cpp 
110:  webassembly/src/atoms/domain/bond_manager.h 
111:  webassembly/src/atoms/domain/cell_manager.cpp 
112:  webassembly/src/atoms/domain/cell_manager.h 
113:  webassembly/src/atoms/domain/element_database.cpp 
114:  webassembly/src/atoms/domain/element_database.h 
115:  webassembly/src/atoms/domain/surrounding_atom_manager.cpp
116:  webassembly/src/atoms/domain/surrounding_atom_manager.h
117:  webassembly/src/atoms/domain/bz_plot.cpp 
118:  webassembly/src/atoms/domain/bz_plot.h 
119:  webassembly/src/atoms/domain/special_points.h 
120:  webassembly/src/atoms/domain/crystal_system.cpp
121:  webassembly/src/atoms/domain/crystal_system.h
122:  webassembly/src/atoms/domain/crystal_structure.cpp
123:  webassembly/src/atoms/domain/crystal_structure.h
124:  webassembly/src/atoms/domain/color.h 
125:  webassembly/src/atoms/ui/periodic_table_ui.cpp 
126:  webassembly/src/atoms/ui/periodic_table_ui.h 
127:  webassembly/src/atoms/ui/bravais_lattice_ui.cpp 
128:  webassembly/src/atoms/ui/bravais_lattice_ui.h 
129:  webassembly/src/atoms/ui/atom_editor_ui.cpp 
130:  webassembly/src/atoms/ui/atom_editor_ui.h 
131:  webassembly/src/atoms/ui/bond_ui.cpp
132:  webassembly/src/atoms/ui/bond_ui.h
133:  webassembly/src/atoms/ui/cell_info_ui.cpp 
134:  webassembly/src/atoms/ui/cell_info_ui.h 
135:  webassembly/src/atoms/ui/bz_plot_ui.cpp 
136:  webassembly/src/atoms/ui/bz_plot_ui.h 
137:  # webassembly/src/atoms/ui/atoms_template_main_window_ui.cpp 
138:  # webassembly/src/atoms/ui/atoms_template_main_window_ui.h 
139:  webassembly/src/atoms/ui/ui_color_utils.h
141:  webassembly/src/atoms/ui/charge_density_ui.cpp
142:  webassembly/src/atoms/infrastructure/chgcar_parser.cpp
143:  webassembly/src/atoms/infrastructure/charge_density_renderer.cpp
144:  webassembly/src/atoms/domain/charge_density.cpp
147:  webassembly/src/atoms/infrastructure/vasp_structure_parser.cpp
148:  webassembly/src/atoms/infrastructure/poscar_parser.cpp
150:  webassembly/src/atoms/infrastructure/fdf_structure_parser.cpp
151:  webassembly/src/atoms/infrastructure/fdf_structure_parser.h
152:  webassembly/src/atoms/infrastructure/bz_plot_layer.cpp 
153:  webassembly/src/atoms/infrastructure/bz_plot_layer.h 
154:  webassembly/src/atoms/infrastructure/magnetization_arrow_renderer.cpp
155:  webassembly/src/atoms/infrastructure/magnetization_arrow_renderer.h
194:if (WB_USE_PTHREADS)
209:  # "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/webassembly/src/imgui.ini@/defaults/imgui.ini"
219:if (WB_USE_PTHREADS)
225:    "SHELL:-sEXPORTED_FUNCTIONS=['_main','_malloc','_free']" # old version before vscode    
226:    "SHELL:-sEXPORTED_RUNTIME_METHODS=['FS','WORKERFS']" # old version before vscode
227:    "SHELL:-sMODULARIZE=1" # SHOULD keep @ multiple threads build
228:    "SHELL:-sEXPORT_NAME='createViewer'"  # SHOULD keep @ multiple threads build
233:    "SHELL:-sEXPORTED_FUNCTIONS=_main,_malloc,_free,_onBrowserResize" #for vscode    
234:    "SHELL:-sEXPORTED_RUNTIME_METHODS=FS,WORKERFS,callMain" # for vscode
247:if (WB_USE_PTHREADS)
250:      WB_USE_PTHREADS=1
251:      WB_VSCODE_EXTENSION=0
256:      WB_USE_PTHREADS=0
257:      WB_VSCODE_EXTENSION=1
