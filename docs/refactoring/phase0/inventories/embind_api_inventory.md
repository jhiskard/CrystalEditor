# Embind API Inventory

작성일: 2026-08-07
원본: `src/bind_function.cpp`

## 보존 대상 API

- `initIdbfs`
- `saveImGuiIniFile`
- `loadImGuiIniFile`
- `loadArrayBuffer`
- `loadChgcarFile`
- `handleXSFGridFile`
- `handleStructureFile`
- `writeChunk`
- `closeFile`
- `processFileInBackground`
- `showProgressPopup`
- `setProgressPopupText`

## 리팩터링 규칙

- 구현체는 새 service/facade로 이동할 수 있다.
- JavaScript에서 호출하는 embind 이름은 변경하지 않는다.
- `app/workbench/page.tsx`, 외부 VSCode/WebView host, 기존 TypeScript type 정의와 호환되어야 한다.

## Phase 0 Helper 적용 후 확인

- `src/bind_function.cpp`는 Phase 0 helper 적용 과정에서 수정하지 않았다.
- web/vscode build가 모두 성공했으므로 현재 embind 등록 이름은 build 관점에서 보존되었다.
- 후속 Phase에서 `FileLoader`, `App`, `MeshManager` 구현을 이동하더라도 아래 `emscripten::function(...)` 등록 이름은 외부 계약으로 유지한다.


## Baseline Source Scan Excerpts

src\bind_function.cpp:10:    emscripten::function("initIdbfs", &App::InitIdbfs);
src\bind_function.cpp:11:    emscripten::function("saveImGuiIniFile", &App::SaveImGuiIniFile);
src\bind_function.cpp:12:    emscripten::function("loadImGuiIniFile", &App::LoadImGuiIniFile);
src\bind_function.cpp:13:    emscripten::function("loadArrayBuffer", &FileLoader::LoadArrayBuffer);
src\bind_function.cpp:15:    emscripten::function("loadChgcarFile", &FileLoader::LoadChgcarFile);
src\bind_function.cpp:17:    emscripten::function("handleXSFGridFile", &FileLoader::HandleXSFGridFile);
src\bind_function.cpp:18:    emscripten::function("handleStructureFile", &FileLoader::HandleStructureFile);
src\bind_function.cpp:20:    emscripten::function("printMeshTree", &MeshManager::PrintMeshTree);
src\bind_function.cpp:22:    emscripten::function("writeChunk", &FileLoader::WriteChunk);
src\bind_function.cpp:23:    emscripten::function("closeFile", &FileLoader::CloseFile);
src\bind_function.cpp:24:    emscripten::function("processFileInBackground", &FileLoader::ProcessFileInBackground);
src\bind_function.cpp:25:    emscripten::function("showProgressPopup", &App::ShowProgressPopup);
src\bind_function.cpp:26:    emscripten::function("setProgressPopupText", &App::SetProgressPopupText);
types\vtk.d.ts:11:  initIdbfs: () => void;
app\workbench\page.tsx:19:  handleStructureFile?: (name: string) => void;
app\workbench\page.tsx:20:  writeChunk?: (name: string, offset: number, ptr: number, length: number) => void;
app\workbench\page.tsx:26:  initIdbfs: () => void;
app\workbench\page.tsx:29:  showProgressPopup?: (show: boolean) => void;
app\workbench\page.tsx:30:  setProgressPopupText?: (title: string, text: string) => void;
app\workbench\page.tsx:89:    if (!vm.writeChunk || !vm._malloc || !vm._free || !vm.HEAPU8) {
app\workbench\page.tsx:102:      vm.writeChunk(safeName, offset, ptr, chunk.length);
app\workbench\page.tsx:107:      vm.setProgressPopupText?.("Loading structure file", `File(${safeName}) is loading... ${percent}%`);
app\workbench\page.tsx:162:    vm.setProgressPopupText?.("Loading structure file", `File(${safeName}) is loading, please wait...`);
app\workbench\page.tsx:163:    vm.showProgressPopup?.(true);
app\workbench\page.tsx:166:    if (bytes.length >= streamThreshold && vm.writeChunk && vm._malloc && vm._free && vm.HEAPU8) {
app\workbench\page.tsx:172:    if (typeof vm.handleStructureFile === "function") {
app\workbench\page.tsx:173:      vm.handleStructureFile(safeName);
app\workbench\page.tsx:413:      module.initIdbfs();
