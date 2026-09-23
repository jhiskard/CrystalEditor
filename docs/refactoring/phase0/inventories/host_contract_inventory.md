# Host Contract Inventory

작성일: 2026-08-07

## Build Target Matrix

| 항목 | `BUILD_TARGET=web` | `BUILD_TARGET=vscode` |
| --- | --- | --- |
| script option | `PTHREADS_OPT=ON` | `PTHREADS_OPT=OFF` |
| CMake define | `WB_USE_PTHREADS=1`, `WB_VSCODE_EXTENSION=0` | `WB_USE_PTHREADS=0`, `WB_VSCODE_EXTENSION=1` |
| Emscripten pthread | `-sUSE_PTHREADS=1`, `-sSHARED_MEMORY=1`, `-pthread` | `-sUSE_PTHREADS=0` |
| JS bootstrap | `createViewer(config)` | non-modular + `callMain` |
| resize bridge | host/canvas resize flow | `_onBrowserResize(w,h)` |
| File import menu | visible | hidden |
| default font preset | Large | Small |

## Source Contracts

- `CMakeLists.txt`: `WB_USE_PTHREADS`에 따라 `WB_VSCODE_EXTENSION` 값을 결정한다.
- `src/main.cpp`: `WB_VSCODE_EXTENSION=1`일 때 `onBrowserResize`를 `EMSCRIPTEN_KEEPALIVE`로 export한다.
- `src/platform/build_profile.h`: `WB_VSCODE_EXTENSION`에 따른 build profile과 default font preset 결정을 감싼다.
- `src/ui/menu/menu_visibility_policy.*`: `WB_VSCODE_EXTENSION`에 따른 File import menu visibility 결정을 감싼다.
- `src/app.cpp`: default font preset과 File import menu visibility를 helper 호출 결과에 따라 적용한다.
- `src/file_loader.cpp`: `download_text_file`은 runtime에서 `window.vscodeApi.postMessage`를 먼저 사용하고, 없으면 browser download fallback을 사용한다.
- `src/file_loader.cpp`: `post_xsf_to_api`는 `/api/integrate-xsf`와 parent/opener `postMessage` bridge를 사용한다.
- `app/workbench/page.tsx`: web build의 `createViewer(config)`, `window.VtkModule`, MemFS import path를 사용한다.

## 보존 규칙

- `BUILD_TARGET=web`의 `createViewer` bootstrap을 유지한다.
- `BUILD_TARGET=vscode`의 `_onBrowserResize` export를 유지한다.
- embind API 이름을 변경하지 않는다.
- web build의 File import menu 표시와 Large font 기본값을 유지한다.
- vscode build의 File import menu 숨김과 Small font 기본값을 유지한다.

## Phase 0 Helper 적용 후 보존 확인

| 항목 | 확인 결과 |
| --- | --- |
| `BUILD_TARGET=web` build | 성공, `logs/build_web_after_helpers.log` |
| `BUILD_TARGET=vscode` build | 성공, `logs/build_vscode_after_helpers.log` |
| web JS bootstrap | `VTK-Workbench.js`에 `createViewer` 문자열 존재 |
| vscode JS bootstrap | `VTK-Workbench.js`에 `callMain` 문자열 존재 |
| vscode resize bridge | `VTK-Workbench.js`에 `onBrowserResize` 문자열 존재 |
| web default font | `platform::DefaultFontSizePresetValue()`가 `2` 반환 |
| vscode default font | `platform::DefaultFontSizePresetValue()`가 `0` 반환 |
| web File import menu | `MenuVisibilityPolicy`가 표시 조건 `true` 반환 |
| vscode File import menu | `MenuVisibilityPolicy`가 표시 조건 `false` 반환 |

후속 Phase에서는 `src/app.cpp`에서 기능 코드를 옮기더라도 위 계약을 먼저 깨뜨리지 않는 것을 regression 기준으로 삼는다.


## Baseline Source Scan Excerpts

CMakeLists.txt:10:option(WB_USE_PTHREADS "Build WASM with pthreads enabled" ON)
CMakeLists.txt:11:#option(WB_USE_PTHREADS "Build WASM with pthreads enabled" OFF)
CMakeLists.txt:16:if (WB_USE_PTHREADS)
CMakeLists.txt:194:if (WB_USE_PTHREADS)
CMakeLists.txt:219:if (WB_USE_PTHREADS)
CMakeLists.txt:228:    "SHELL:-sEXPORT_NAME='createViewer'"  # SHOULD keep @ multiple threads build
CMakeLists.txt:233:    "SHELL:-sEXPORTED_FUNCTIONS=_main,_malloc,_free,_onBrowserResize" #for vscode    
CMakeLists.txt:234:    "SHELL:-sEXPORTED_RUNTIME_METHODS=FS,WORKERFS,callMain" # for vscode
CMakeLists.txt:247:if (WB_USE_PTHREADS)
CMakeLists.txt:250:      WB_USE_PTHREADS=1
CMakeLists.txt:251:      WB_VSCODE_EXTENSION=0
CMakeLists.txt:256:      WB_USE_PTHREADS=0
CMakeLists.txt:257:      WB_VSCODE_EXTENSION=1
types\vtk.d.ts:18:  const createViewer: (config: VtkModuleConfig) => Promise<VtkModuleInstance>;
app\workbench\page.tsx:406:    createViewer(moduleConfig).then((module) => {
src\file_loader.cpp:73:EM_JS(void, download_text_file,
src\file_loader.cpp:180:EM_JS(void, post_xsf_to_api,
src\file_loader.cpp:3108:    download_text_file(fileName.c_str(),
src\file_loader.cpp:3145:    post_xsf_to_api(fileName.c_str(),
src\file_loader.h:237:     * @post 유효한 structure가 하나이면 WebAssembly build에서 download_text_file()로 전달하고,
src\file_loader.h:245:     * @post WebAssembly build에서는 post_xsf_to_api()를 호출하고, 단일 structure 조건을 만족하지
src\main.cpp:38:#if defined(WB_VSCODE_EXTENSION) && WB_VSCODE_EXTENSION
src\main.cpp:47:    EMSCRIPTEN_KEEPALIVE
src\main.cpp:48:    void onBrowserResize(int w, int h) {
src\main.cpp:51:            console.log("onBrowserResize called:", $0, $1);
src\main.cpp:149:    #if defined(WB_VSCODE_EXTENSION) && WB_VSCODE_EXTENSION
src\app.cpp:470:#if defined(WB_VSCODE_EXTENSION) && WB_VSCODE_EXTENSION
src\app.cpp:714:        #if !defined(WB_VSCODE_EXTENSION) || !WB_VSCODE_EXTENSION
src\app.cpp:750:        //#if !defined(WB_VSCODE_EXTENSION) || !WB_VSCODE_EXTENSION
build-wasm-linux.sh:5:BUILD_TARGET="${BUILD_TARGET:-vscode}"
build-wasm-linux.sh:10:OUTPUT_DIR="${OUTPUT_BASE_DIR}/${BUILD_TARGET}"
build-wasm-linux.sh:14:echo "[INFO] BUILD_TARGET=${BUILD_TARGET}"
build-wasm-linux.sh:18:if [ "${BUILD_TARGET}" != "vscode" ] && [ "${BUILD_TARGET}" != "web" ]; then
build-wasm-linux.sh:19:  echo "[ERROR] Unknown BUILD_TARGET: ${BUILD_TARGET}"
build-wasm-linux.sh:60:  -e BUILD_TARGET="${BUILD_TARGET}" \
build-wasm-linux.sh:66:    if [ "$BUILD_TARGET" = "vscode" ]; then
build-wasm-linux.sh:68:    elif [ "$BUILD_TARGET" = "web" ]; then
build-wasm-linux.sh:71:      echo "ERROR: Unknown BUILD_TARGET=$BUILD_TARGET"
build-wasm-linux.sh:77:    echo "[INFO] BUILD_TARGET=$BUILD_TARGET"
build-wasm-linux.sh:78:    echo "[INFO] WB_USE_PTHREADS=$PTHREADS_OPT"
build-wasm-linux.sh:87:      -DWB_USE_PTHREADS=$PTHREADS_OPT \
build-wasm-linux.sh:102:echo "  build-wasm-output/${BUILD_TARGET}/VTK-Workbench.js"
build-wasm-linux.sh:103:echo "  build-wasm-output/${BUILD_TARGET}/VTK-Workbench.wasm"
build-wasm-linux.sh:104:echo "  build-wasm-output/${BUILD_TARGET}/VTK-Workbench.data"
build-wasm-windows.bat:5:if "%BUILD_TARGET%"=="" set BUILD_TARGET=web
build-wasm-windows.bat:10:set OUTPUT_DIR=%OUTPUT_BASE_DIR%\%BUILD_TARGET%
build-wasm-windows.bat:14:echo [INFO] BUILD_TARGET=%BUILD_TARGET%
build-wasm-windows.bat:18:if not "%BUILD_TARGET%"=="vscode" if not "%BUILD_TARGET%"=="web" (
build-wasm-windows.bat:19:    echo [ERROR] Unknown BUILD_TARGET: %BUILD_TARGET%
build-wasm-windows.bat:66:  -e BUILD_TARGET=%BUILD_TARGET% ^
build-wasm-windows.bat:69:  /bin/bash -lc "set -e; case $BUILD_TARGET in vscode) PTHREADS_OPT=OFF ;; web) PTHREADS_OPT=ON ;; *) echo ERROR: Unknown BUILD_TARGET=$BUILD_TARGET; echo Allowed values: vscode, web; exit 1 ;; esac; echo [INFO] SRC_DIR=$SRC_DIR; echo [INFO] BUILD_TARGET=$BUILD_TARGET; echo [INFO] WB_USE_PTHREADS=$PTHREADS_OPT; rm -rf /tmp/vtk-workbench-build; rm -rf /out/*; emcmake cmake -GNinja -S/work -B/tmp/vtk-workbench-build -DCMAKE_BUILD_TYPE=Release -DWB_USE_PTHREADS=$PTHREADS_OPT -DVTK_DIR=/work/webassembly/dependencies/VTK/Release/lib/cmake/vtk; cmake --build /tmp/vtk-workbench-build; cp /tmp/vtk-workbench-build/VTK-Workbench.wasm /out/; cp /tmp/vtk-workbench-build/VTK-Workbench.js /out/; cp /tmp/vtk-workbench-build/VTK-Workbench.data /out/; echo === /out ===; ls -lh /out"
build-wasm-windows.bat:78:echo   build-wasm-output\%BUILD_TARGET%\VTK-Workbench.js
build-wasm-windows.bat:79:echo   build-wasm-output\%BUILD_TARGET%\VTK-Workbench.wasm
build-wasm-windows.bat:80:echo   build-wasm-output\%BUILD_TARGET%\VTK-Workbench.data
