# File Export Contract Before Phase 5

작성일: 2026-08-21

## Export Menu

- `Export XSF`, `Export CIF`, `Export MOL` label을 유지한다.
- export는 현재 scene에 단일 structure가 있을 때만 수행한다.
- 단일 structure 조건 실패 시 `Export Warning` popup을 표시한다.
- 기본 warning text는 `Export is available only when exactly one structure is loaded.`이다.

## Formatter Contract

- XSF: `CRYSTAL`, `PRIMVEC`, `PRIMCOORD` 형식을 유지한다.
- CIF: minimal `P 1` cell/atom loop 형식을 유지한다.
- MOL: MDL MOL V2000 text 형식을 유지한다.
- file name은 loaded file name에서 마지막 확장자만 제거하고 `.xsf`, `.cif`, `.mol`을 붙인다.
- loaded file name이 비어 있으면 `structure`를 사용한다.

## Host Export Contract

- VSCode/WebView에서는 `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`를 우선 사용한다.
- VSCode postMessage 실패 또는 일반 browser 환경에서는 Blob download fallback을 사용한다.
- host export bridge function name `download_text_file`은 보존한다.

## Integrate Contract

- `IntegrateXSF()`는 단일 structure에서 XSF text를 만들고 `/api/integrate-xsf`로 POST한다.
- request는 `Content-Type: text/plain; charset=utf-8`, `X-File-Name` header, body XSF text 계약을 유지한다.
- Integrate XSF 메뉴는 Phase 4 기준 노출되어 있지 않으며 Phase 5에서 새로 노출하지 않는다.

