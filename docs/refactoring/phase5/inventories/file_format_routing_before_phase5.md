# File Format Routing Before Phase 5

작성일: 2026-08-21

## 판별 우선순위

| 순서 | 조건 | 결과 |
| --- | --- | --- |
| 1 | file content에 `DATAGRID_3D` 포함 | `XsfGrid` |
| 2 | extension `.xsf` | `Xsf` |
| 3 | extension `.cif` | `Cif` |
| 4 | extension `.mol` | `Mol` |
| 5 | extension `.fdf` | `Fdf` |
| 6 | VASP structure parse 후 다음 non-empty line이 양의 integer 3개 | `Chgcar` |
| 7 | XSF token에 `PRIMVEC`과 `PRIMCOORD` 또는 `ATOMS` 포함 | `Xsf` |
| 8 | FDF structure detector 성공 | `Fdf` |
| 9 | filename이 `POSCAR`/`CONTCAR` 또는 포함, 또는 VASP POSCAR detector 성공 | `Poscar` |
| 10 | 나머지 | `Unknown` |

## Parser Routing

- `XsfGrid` -> `processXSFGridFileInBackground`
- `Chgcar` -> `processChgcarFileInBackground`
- `Xsf` -> `processXSFFileInBackground`
- `Poscar` -> `processPOSCARFileInBackground`
- `Cif` -> `processCIFFileInBackground`
- `Mol` -> `processMOLFileInBackground`
- `Fdf` -> `processFDFFileInBackground`
- `Unknown` -> `Import Structure Failed` popup

## Unknown Error Message

`Unsupported structure file format. Expected XSF, XSF DATAGRID_3D, CHGCAR, POSCAR, CONTCAR, CIF, MOL, or FDF.`

