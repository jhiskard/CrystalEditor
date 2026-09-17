#pragma once

class AtomsSceneRuntime;

namespace edit::application {

struct BondPerformanceSnapshot {
    float lastUpdateTime { 0.0f };
    float averageUpdateTime { 0.0f };
    int updateCount { 0 };
};

class BondEditViewModel {
public:
    static bool IsConnected(AtomsSceneRuntime* atomsSceneRuntime);
    static bool IsBatchMode(AtomsSceneRuntime* atomsSceneRuntime);

    static void CreateAllBonds(AtomsSceneRuntime* atomsSceneRuntime);
    static void ClearAllBonds(AtomsSceneRuntime* atomsSceneRuntime);

    static float GetBondThickness(AtomsSceneRuntime* atomsSceneRuntime);
    static void SetBondThickness(AtomsSceneRuntime* atomsSceneRuntime, float thickness);

    static float GetBondOpacity(AtomsSceneRuntime* atomsSceneRuntime);
    static void SetBondOpacity(AtomsSceneRuntime* atomsSceneRuntime, float opacity);

    static float GetBondScalingFactor(AtomsSceneRuntime* atomsSceneRuntime);
    static void SetBondScalingFactorAndRebuild(AtomsSceneRuntime* atomsSceneRuntime, float scalingFactor);

    static float GetBondToleranceFactor(AtomsSceneRuntime* atomsSceneRuntime);
    static void SetBondToleranceFactorAndRebuild(AtomsSceneRuntime* atomsSceneRuntime, float toleranceFactor);

    static BondPerformanceSnapshot GetPerformanceStats(AtomsSceneRuntime* atomsSceneRuntime);
};

} // namespace edit::application
