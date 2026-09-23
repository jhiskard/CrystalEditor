# main.cpp bootstrap 실행 순서 before Phase 3

작성일: 2026-08-13

기준 파일: `src/main.cpp`

Phase 3는 아래 순서를 코드 변경 없이 문서로 고정한다. 이후 Phase에서 `main.cpp`를 더 작게 나누더라도 before/after 순서는 이 표와 동등해야 한다.

| 순서 | 코드 기준 | 실행 내용 | 보호 이유 |
| ---- | --------- | --------- | --------- |
| 1 | `main()` 시작 | `SPDLOG_DEBUG("Start Vtk-Workbench")`로 bootstrap 시작 로그 기록 | host 초기화 실패 추적 기준 |
| 2 | `App::Instance()` | App singleton 준비 | 전체 UI/render orchestration 준비 |
| 3 | `MeshManager::Instance()` | MeshManager singleton 준비 | App/render 계층이 사용할 mesh 상태 준비 |
| 4 | `glfwInit()` | GLFW 초기화, 실패 시 callback 등록 후 `-1` 반환 | WebGL/GLFW context 생성 전제 |
| 5 | `glfwWindowHint()` | OpenGL context version/profile/MSAA hint 설정 | WebGL2/OpenGL backend 계약 |
| 6 | `emscripten_get_canvas_element_size()` | `#canvas` 초기 크기 조회 | host canvas 크기와 window 크기 동기화 |
| 7 | `glfwCreateWindow()` | canvas 크기로 GLFW window 생성 | WebGL render target 생성 |
| 8 | window 실패 분기 | 실패 시 error log, `glfwTerminate()`, `-1` 반환 | 부분 초기화 상태 정리 |
| 9 | `platform::RegisterVscodeResizeWindow(window)` | VSCode resize bridge에 window pointer 등록 | `_onBrowserResize` callback이 동일 window를 갱신 |
| 10 | `glfwMakeContextCurrent(window)` | OpenGL context current 설정 | 이후 GL/ImGui backend 초기화 전제 |
| 11 | `glGetString(GL_VERSION)` | OpenGL/WebGL context version 로그 | host/runtime 확인 기준 |
| 12 | `IMGUI_CHECKVERSION()` | ImGui version 확인 | ImGui context 생성 전제 |
| 13 | `ImGui::CreateContext()` | ImGui context 생성 | ImGui global state 준비 |
| 14 | `ImGui::GetIO()` | ImGuiIO 참조 획득 | ini/config 설정 대상 |
| 15 | `io.IniFilename = nullptr` | ImGui 자동 ini 저장 비활성화 | App 명시 저장/복원 경로 유지 |
| 16 | `io.ConfigFlags` 설정 | keyboard, docking, viewport 등 config 설정 | 기존 UI layout/viewport 계약 |
| 17 | `FontManager::Instance()` | FontManager singleton 준비 | ImGui context 이후 font 준비 |
| 18 | `app.SetInitColorStyle()` | 초기 color style 적용 | localStorage 기반 기존 설정 유지 |
| 19 | `app.SetInitFontSize()` | build target별 초기 font preset 적용 | web Large, vscode Small 계약 유지 |
| 20 | `app.SetDetailedStyle()` | 상세 ImGui style 적용 | 기존 UI density/style 유지 |
| 21 | `ScaleAllSizes()` | device pixel ratio 기반 style scale 적용 | HiDPI 표시 계약 |
| 22 | `glsl_version` | `#version 300 es` 지정 | WebGL2 renderer backend 계약 |
| 23 | `ImGui_ImplGlfw_InitForOpenGL()` | ImGui GLFW platform backend 초기화 | input/window event bridge |
| 24 | `ImGui_ImplGlfw_InstallEmscriptenCallbacks()` | Emscripten canvas callback 설치 | browser canvas event 처리 |
| 25 | `ImGui_ImplOpenGL3_Init()` | ImGui OpenGL renderer backend 초기화 | draw data rendering 준비 |
| 26 | `app.InitImGuiWindows()` | App이 관리하는 ImGui window singleton 준비 | 기존 window 초기화 순서 유지 |
| 27 | `EMSCRIPTEN_MAINLOOP_BEGIN` | browser event loop에 frame callback 등록 | WASM runtime 제어권 위임 |
| 28 | `glfwPollEvents()` | 매 frame 입력/window event 처리 | UI와 viewer interaction 유지 |
| 29 | iconified 분기 | iconified 상태면 sleep 후 frame skip | 비활성 상태 CPU 사용 억제 |
| 30 | ImGui new frame | OpenGL3, GLFW, ImGui 새 frame 시작 | UI render 전제 |
| 31 | `app.Render()` | DockSpace, menu, viewer/window rendering 위임 | 기능 구현은 App 계층이 소유 |
| 32 | `ImGui::Render()` | ImGui draw command 생성 | backend render 전제 |
| 33 | `ImGui_ImplOpenGL3_RenderDrawData()` | OpenGL draw data render | 화면 표시 |
| 34 | multi-viewport 처리 | platform window update/render 후 context 복원 | docking/viewport 계약 유지 |
| 35 | `glfwSwapBuffers(window)` | back buffer 표시 | frame 완료 |
| 36 | `EMSCRIPTEN_MAINLOOP_END` | `emscripten_set_main_loop()` 등록 | browser runtime main loop 계약 |
| 37 | shutdown | ImGui backend/context, GLFW window/runtime 정리 | 종료 경로 보존 |

## 변경 금지 기준

- singleton 준비 순서를 바꾸지 않는다.
- `RegisterVscodeResizeWindow(window)` 호출 위치를 `glfwCreateWindow()` 직후에서 옮기지 않는다.
- ImGui context 생성 이전에 FontManager/App style 초기화를 당기지 않는다.
- web build에 `callMain` bootstrap을 섞지 않는다.
- vscode build에 `createViewer` bootstrap 전제를 강제하지 않는다.
