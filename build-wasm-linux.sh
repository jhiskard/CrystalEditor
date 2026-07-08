#!/usr/bin/env bash
set -euo pipefail

SRC_DIR="${SRC_DIR:-src_260706_0.0.4}"
BUILD_TARGET="${BUILD_TARGET:-vscode}"

IMAGE="crystalviewer-wasm-builder:emsdk-4.0.3"
PROJECT_DIR="$(pwd)"
OUTPUT_BASE_DIR="${PROJECT_DIR}/build-wasm-output"
OUTPUT_DIR="${OUTPUT_BASE_DIR}/${BUILD_TARGET}"

echo "[INFO] PROJECT_DIR=${PROJECT_DIR}"
echo "[INFO] SRC_DIR=${SRC_DIR}"
echo "[INFO] BUILD_TARGET=${BUILD_TARGET}"
echo "[INFO] IMAGE=${IMAGE}"
echo "[INFO] OUTPUT_DIR=${OUTPUT_DIR}"

if [ "${BUILD_TARGET}" != "vscode" ] && [ "${BUILD_TARGET}" != "web" ]; then
  echo "[ERROR] Unknown BUILD_TARGET: ${BUILD_TARGET}"
  echo "[ERROR] Allowed values: vscode, web"
  exit 1
fi

if [ ! -f "${PROJECT_DIR}/CMakeLists.txt" ]; then
  echo "[ERROR] CMakeLists.txt not found."
  exit 1
fi

if [ ! -f "${PROJECT_DIR}/Dependency.cmake" ]; then
  echo "[ERROR] Dependency.cmake not found."
  exit 1
fi

if [ ! -d "${PROJECT_DIR}/${SRC_DIR}" ]; then
  echo "[ERROR] Source directory not found: ${PROJECT_DIR}/${SRC_DIR}"
  exit 1
fi

if [ ! -d "${PROJECT_DIR}/dependencies" ]; then
  echo "[ERROR] Dependencies directory not found: ${PROJECT_DIR}/dependencies"
  exit 1
fi

if [ ! -d "${PROJECT_DIR}/resources" ]; then
  echo "[ERROR] Resources directory not found: ${PROJECT_DIR}/resources"
  exit 1
fi

mkdir -p "${OUTPUT_DIR}"

docker run --rm \
  -v "${PROJECT_DIR}/CMakeLists.txt:/work/CMakeLists.txt:ro" \
  -v "${PROJECT_DIR}/Dependency.cmake:/work/Dependency.cmake:ro" \
  -v "${PROJECT_DIR}/${SRC_DIR}:/work/webassembly/src:ro" \
  -v "${PROJECT_DIR}/dependencies:/work/webassembly/dependencies:ro" \
  -v "${PROJECT_DIR}/resources:/work/webassembly/resources:ro" \
  -v "${OUTPUT_DIR}:/out" \
  -w /work \
  -e GIT_SSL_NO_VERIFY=true \
  -e BUILD_TARGET="${BUILD_TARGET}" \
  -e SRC_DIR="${SRC_DIR}" \
  "${IMAGE}" \
  /bin/bash -lc '
    set -e

    if [ "$BUILD_TARGET" = "vscode" ]; then
      PTHREADS_OPT=OFF
    elif [ "$BUILD_TARGET" = "web" ]; then
      PTHREADS_OPT=ON
    else
      echo "ERROR: Unknown BUILD_TARGET=$BUILD_TARGET"
      echo "Allowed values: vscode, web"
      exit 1
    fi

    echo "[INFO] SRC_DIR=$SRC_DIR"
    echo "[INFO] BUILD_TARGET=$BUILD_TARGET"
    echo "[INFO] WB_USE_PTHREADS=$PTHREADS_OPT"

    rm -rf /tmp/vtk-workbench-build
    rm -rf /out/*

    emcmake cmake -GNinja \
      -S/work \
      -B/tmp/vtk-workbench-build \
      -DCMAKE_BUILD_TYPE=Release \
      -DWB_USE_PTHREADS=$PTHREADS_OPT \
      -DVTK_DIR=/work/webassembly/dependencies/VTK/Release/lib/cmake/vtk

    cmake --build /tmp/vtk-workbench-build

    cp /tmp/vtk-workbench-build/VTK-Workbench.wasm /out/
    cp /tmp/vtk-workbench-build/VTK-Workbench.js /out/
    cp /tmp/vtk-workbench-build/VTK-Workbench.data /out/

    echo "=== /out ==="
    ls -lh /out
  '

echo "[INFO] WASM build completed."
echo "[INFO] Output:"
echo "  build-wasm-output/${BUILD_TARGET}/VTK-Workbench.js"
echo "  build-wasm-output/${BUILD_TARGET}/VTK-Workbench.wasm"
echo "  build-wasm-output/${BUILD_TARGET}/VTK-Workbench.data"