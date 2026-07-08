@echo off
setlocal

if "%SRC_DIR%"=="" set SRC_DIR=src
if "%BUILD_TARGET%"=="" set BUILD_TARGET=vscode

set IMAGE=crystalviewer-wasm-builder:emsdk-4.0.3
set PROJECT_DIR=%cd%
set OUTPUT_BASE_DIR=%PROJECT_DIR%\build-wasm-output
set OUTPUT_DIR=%OUTPUT_BASE_DIR%\%BUILD_TARGET%

echo [INFO] PROJECT_DIR=%PROJECT_DIR%
echo [INFO] SRC_DIR=%SRC_DIR%
echo [INFO] BUILD_TARGET=%BUILD_TARGET%
echo [INFO] IMAGE=%IMAGE%
echo [INFO] OUTPUT_DIR=%OUTPUT_DIR%

if not "%BUILD_TARGET%"=="vscode" if not "%BUILD_TARGET%"=="web" (
    echo [ERROR] Unknown BUILD_TARGET: %BUILD_TARGET%
    echo [ERROR] Allowed values: vscode, web
    exit /b 1
)

if not exist "%PROJECT_DIR%\CMakeLists.txt" (
    echo [ERROR] CMakeLists.txt not found.
    exit /b 1
)

if not exist "%PROJECT_DIR%\Dependency.cmake" (
    echo [ERROR] Dependency.cmake not found.
    exit /b 1
)

if not exist "%PROJECT_DIR%\%SRC_DIR%" (
    echo [ERROR] Source directory not found: %PROJECT_DIR%\%SRC_DIR%
    exit /b 1
)

if not exist "%PROJECT_DIR%\dependencies" (
    echo [ERROR] Dependencies directory not found: %PROJECT_DIR%\dependencies
    exit /b 1
)

if not exist "%PROJECT_DIR%\resources" (
    echo [ERROR] Resources directory not found: %PROJECT_DIR%\resources
    exit /b 1
)

if not exist "%OUTPUT_BASE_DIR%" (
    mkdir "%OUTPUT_BASE_DIR%"
)

if not exist "%OUTPUT_DIR%" (
    mkdir "%OUTPUT_DIR%"
)

docker run --rm ^
  -v "%PROJECT_DIR%\CMakeLists.txt:/work/CMakeLists.txt:ro" ^
  -v "%PROJECT_DIR%\Dependency.cmake:/work/Dependency.cmake:ro" ^
  -v "%PROJECT_DIR%\%SRC_DIR%:/work/webassembly/src:ro" ^
  -v "%PROJECT_DIR%\dependencies:/work/webassembly/dependencies:ro" ^
  -v "%PROJECT_DIR%\resources:/work/webassembly/resources:ro" ^
  -v "%OUTPUT_DIR%:/out" ^
  -w /work ^
  -e GIT_SSL_NO_VERIFY=true ^
  -e BUILD_TARGET=%BUILD_TARGET% ^
  -e SRC_DIR=%SRC_DIR% ^
  %IMAGE% ^
  /bin/bash -lc "set -e; case $BUILD_TARGET in vscode) PTHREADS_OPT=OFF ;; web) PTHREADS_OPT=ON ;; *) echo ERROR: Unknown BUILD_TARGET=$BUILD_TARGET; echo Allowed values: vscode, web; exit 1 ;; esac; echo [INFO] SRC_DIR=$SRC_DIR; echo [INFO] BUILD_TARGET=$BUILD_TARGET; echo [INFO] WB_USE_PTHREADS=$PTHREADS_OPT; rm -rf /tmp/vtk-workbench-build; rm -rf /out/*; emcmake cmake -GNinja -S/work -B/tmp/vtk-workbench-build -DCMAKE_BUILD_TYPE=Release -DWB_USE_PTHREADS=$PTHREADS_OPT -DVTK_DIR=/work/webassembly/dependencies/VTK/Release/lib/cmake/vtk; cmake --build /tmp/vtk-workbench-build; cp /tmp/vtk-workbench-build/VTK-Workbench.wasm /out/; cp /tmp/vtk-workbench-build/VTK-Workbench.js /out/; cp /tmp/vtk-workbench-build/VTK-Workbench.data /out/; echo === /out ===; ls -lh /out"

if errorlevel 1 (
    echo [ERROR] WASM build failed.
    exit /b 1
)

echo [INFO] WASM build completed.
echo [INFO] Output:
echo   build-wasm-output\%BUILD_TARGET%\VTK-Workbench.js
echo   build-wasm-output\%BUILD_TARGET%\VTK-Workbench.wasm
echo   build-wasm-output\%BUILD_TARGET%\VTK-Workbench.data

endlocal