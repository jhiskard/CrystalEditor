/**
 * @file build_windows.cpp
 * @brief Build feature UI instance ownership과 content rendering을 구현한다.
 */
#include "build_windows.h"

#include "bravais_lattice_ui.h"
#include "periodic_table_ui.h"

#include <memory>

namespace ui::build {
namespace {

/**
 * @brief Periodic Table UI instance를 ui/build 경계에서 지연 생성한다.
 */
PeriodicTableUI& PeriodicTable(AtomsSceneRuntime& atomsSceneRuntime) {
    static std::unique_ptr<PeriodicTableUI> ui;
    if (!ui) {
        ui = std::make_unique<PeriodicTableUI>(&atomsSceneRuntime);
    }
    return *ui;
}

/**
 * @brief Bravais lattice UI instance를 ui/build 경계에서 지연 생성한다.
 */
BravaisLatticeUI& BravaisLattice(AtomsSceneRuntime& atomsSceneRuntime) {
    static std::unique_ptr<BravaisLatticeUI> ui;
    if (!ui) {
        ui = std::make_unique<BravaisLatticeUI>(&atomsSceneRuntime);
    }
    return *ui;
}

} // namespace

void BuildWindows::RenderPeriodicTableContent(AtomsSceneRuntime& atomsSceneRuntime) {
    PeriodicTable(atomsSceneRuntime).render();
}

void BuildWindows::RenderCrystalTemplatesContent(AtomsSceneRuntime& atomsSceneRuntime) {
    BravaisLattice(atomsSceneRuntime).render();
}

} // namespace ui::build

