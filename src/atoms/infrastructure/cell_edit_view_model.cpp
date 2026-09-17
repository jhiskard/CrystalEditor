#include "edit/application/cell_edit_view_model.h"

#include "atoms/infrastructure/cell_manager.h"
#include "edit/application/edit_actions.h"

namespace edit::application {

bool CellEditViewModel::IsConnected(AtomsSceneRuntime* atomsSceneRuntime) {
    return atomsSceneRuntime != nullptr;
}

CellMatrixSnapshot CellEditViewModel::GetMatrixSnapshot() {
    CellMatrixSnapshot snapshot;
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            snapshot.matrix[row][col] = cellInfo.matrix[row][col];
        }
    }
    snapshot.hasCell = cellInfo.hasCell;
    snapshot.modified = cellInfo.modified;
    return snapshot;
}

void CellEditViewModel::SetMatrixValue(int row, int col, float value) {
    if (row < 0 || row >= 3 || col < 0 || col >= 3) {
        return;
    }
    cellInfo.matrix[row][col] = value;
    cellInfo.modified = true;
}

void CellEditViewModel::ApplyCellChanges(AtomsSceneRuntime* atomsSceneRuntime) {
    if (atomsSceneRuntime != nullptr) {
        EditActions::ApplyCellChanges(atomsSceneRuntime);
    }
}

} // namespace edit::application
