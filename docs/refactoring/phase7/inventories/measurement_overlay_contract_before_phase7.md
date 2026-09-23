# Measurement Overlay Contract Before Phase 7

작성일: 2026-08-24

## 보존할 overlay label

- `Distance Mode`
- `Angle Mode`
- `Dihedral Mode`
- `Geometric Center Mode`
- `Center of Mass Mode`
- `Exit`
- `Selected: %zu`
- `Apply`
- `Clear`
- `Preference (Expand)`
- `Preference (Collapse)`
- `Style`

## 보존할 Preference style control label

- Distance: `Line Color`, `Line Width (px)`, `Value Label Size`, `Reset Style`
- Angle: `Line(1,2) Color`, `Line Width (px)`, `Arc Radius Scale`, `Value Label Size`, `Reset Style`
- Dihedral: `Base Line Color`, `Base Line Width (px)`, `Helper Plane 1 Color`, `Helper Plane 1 Opacity`, `Helper Plane 2 Color`, `Helper Plane 2 Opacity`, `Value Label Size`, `Reset Style`
- Center 계열: `Center + Color`, `Center + Size`, `Selected + Color`, `Selected + Size`, `Coordinate Text Size`, `Reset Style`

## Phase 7 전 위치

Mode overlay는 `src/atoms/atoms_template.cpp:4555-4671`, style control은 `src/atoms/atoms_template.cpp:4968-5172`에 남아 있다.

