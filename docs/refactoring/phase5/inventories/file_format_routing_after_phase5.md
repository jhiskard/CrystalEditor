# File Format Routing After Phase 5

작성일: 2026-08-21

## 최종 위치

- routing enum: `src/file/domain/structure_file_kind.h`
- detector: `src/file/application/file_format_registry.*`
- dispatch coordinator: `src/file/application/structure_import_coordinator.*`
- parser concrete 실행: legacy `FileLoader::process*InBackground` 유지

## 판별 우선순위

| 순서 | 조건 | 결과 |
| --- | --- | --- |
| 1 | file content에 `DATAGRID_3D` 포함 | `StructureFileKind::XsfGrid` |
| 2 | extension `.xsf` | `StructureFileKind::Xsf` |
| 3 | extension `.cif` | `StructureFileKind::Cif` |
| 4 | extension `.mol` | `StructureFileKind::Mol` |
| 5 | extension `.fdf` | `StructureFileKind::Fdf` |
| 6 | VASP structure parse 후 grid shape line 판별 | `StructureFileKind::Chgcar` |
| 7 | XSF `PRIMVEC` + `PRIMCOORD`/`ATOMS` token 판별 | `StructureFileKind::Xsf` |
| 8 | FDF structure detector | `StructureFileKind::Fdf` |
| 9 | `POSCAR`/`CONTCAR` filename 관례 또는 VASP POSCAR detector | `StructureFileKind::Poscar` |
| 10 | 나머지 | `StructureFileKind::Unknown` |

## Parser Dispatch

dispatch 결과는 Phase 4와 동일하다.

- `XsfGrid` -> XSF grid parser
- `Chgcar` -> CHGCAR parser
- `Xsf` -> XSF parser
- `Poscar` -> POSCAR/CONTCAR parser
- `Cif` -> CIF parser
- `Mol` -> MOL parser
- `Fdf` -> FDF parser
- `Unknown` -> `Import Structure Failed` popup

## 보호 사항

`DATAGRID_3D`가 `.xsf` 확장자보다 먼저 판정되는 순서를 유지한다. unknown error message도 Phase 4 문구를 유지한다.

