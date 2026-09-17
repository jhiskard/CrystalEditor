#pragma once

class AtomsSceneRuntime;

namespace edit::application {

struct CellMatrixSnapshot {
    float matrix[3][3] {
        { 1.0f, 0.0f, 0.0f },
        { 0.0f, 1.0f, 0.0f },
        { 0.0f, 0.0f, 1.0f }
    };
    bool hasCell { false };
    bool modified { false };
};

class CellEditViewModel {
public:
    static bool IsConnected(AtomsSceneRuntime* atomsSceneRuntime);
    static CellMatrixSnapshot GetMatrixSnapshot();
    static void SetMatrixValue(int row, int col, float value);
    static void ApplyCellChanges(AtomsSceneRuntime* atomsSceneRuntime);
};

} // namespace edit::application
