# Web Build Smoke Test Checklist

대상: `BUILD_TARGET=web`
작성일: 2026-08-07

## 빌드 산출물

- [ ] `build-wasm-output/web/VTK-Workbench.js`
- [ ] `build-wasm-output/web/VTK-Workbench.wasm`
- [ ] `build-wasm-output/web/VTK-Workbench.data`

## Bootstrap

- [ ] `/wasm/VTK-Workbench.js`가 `createViewer(config)`를 제공한다.
- [ ] `createViewer(moduleConfig)`가 Promise로 module instance를 반환한다.
- [ ] `window.VtkModule = module` 설정이 가능하다.
- [ ] `module.initIdbfs()` 호출이 가능하다.

## Embind API

- [ ] `initIdbfs`
- [ ] `saveImGuiIniFile`
- [ ] `loadImGuiIniFile`
- [ ] `loadArrayBuffer`
- [ ] `loadChgcarFile`
- [ ] `handleXSFGridFile`
- [ ] `handleStructureFile`
- [ ] `writeChunk`
- [ ] `closeFile`
- [ ] `processFileInBackground`
- [ ] `showProgressPopup`
- [ ] `setProgressPopupText`

## UI/Host Behavior

- [ ] File 메뉴에 `Open Structure File`이 표시된다.
- [ ] 기본 font preset은 Large이다.
- [ ] `About Crystal Viewer` 창에 `Phase 0`, `completed`, `Build target: web`이 표시된다.
- [ ] parent/opener `postMessage` import path가 동작한다.
- [ ] browser download export가 동작한다.
- [ ] `window.vscodeApi` mock 주입 시 `exportFile` postMessage가 browser download보다 우선한다.

## 결과

- 수행일:
- 수행자:
- 결과:
- 이슈:
