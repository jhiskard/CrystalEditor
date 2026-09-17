#pragma once

#include "atoms/domain/color.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class AtomsSceneRuntime;

namespace edit::application {

enum class AtomEditorAtomType {
    Original,
    Surrounding
};

struct AtomEditorAtomRow {
    std::uint32_t id { 0 };
    std::string symbol;
    atoms::domain::Color4f color;
    float radius { 0.0f };
    std::array<float, 3> position { 0.0f, 0.0f, 0.0f };
    std::array<float, 3> fracPosition { 0.0f, 0.0f, 0.0f };
    std::string tempSymbol;
    std::array<float, 3> tempPosition { 0.0f, 0.0f, 0.0f };
    std::array<float, 3> tempFracPosition { 0.0f, 0.0f, 0.0f };
    float tempRadius { 0.0f };
    bool modified { false };
    bool selected { false };
    AtomEditorAtomType atomType { AtomEditorAtomType::Original };
    bool editable { false };
    bool isInstanced { false };
    std::size_t instanceIndex { 0 };
    std::uint32_t originalAtomId { 0 };
    bool hasOriginalTracking { false };
    std::size_t originalDisplayIndex { 0 };
};

struct AtomEditorSnapshot {
    std::size_t createdAtomCount { 0 };
    std::size_t createdBondCount { 0 };
    bool boundaryAtomsVisible { false };
    bool batchMode { false };
    std::vector<AtomEditorAtomRow> rows;
};

struct AtomElementSelectionStats {
    std::string symbol;
    int total { 0 };
    int selected { 0 };
};

struct AtomSelectionSummary {
    std::vector<std::size_t> displayIndices;
    std::vector<AtomElementSelectionStats> elementCounts;
};

class AtomEditViewModel {
public:
    static AtomEditorSnapshot GetSnapshot(AtomsSceneRuntime* atomsSceneRuntime);
    static AtomSelectionSummary GetSelectionSummary();
    static std::vector<AtomElementSelectionStats> GetElementSelectionStats();
    static int GetModifiedOriginalAtomCount();
    static bool HasDeletedAtomsForRestore();

    static void SetBoundaryAtomsEnabled(AtomsSceneRuntime* atomsSceneRuntime, bool enabled);
    static void ApplyChanges(AtomsSceneRuntime* atomsSceneRuntime);

    static void SetAtomSelected(AtomsSceneRuntime* atomsSceneRuntime, std::uint32_t atomId, bool selected);
    static void SetAtomTempSymbol(std::uint32_t atomId, const std::string& symbol);
    static void SetAtomTempCoordinate(std::uint32_t atomId, bool useFractionalCoords, int component, float value);
    static void SetAtomTempRadius(std::uint32_t atomId, float radius);

    static void SelectAll(AtomsSceneRuntime* atomsSceneRuntime);
    static void SelectNone(AtomsSceneRuntime* atomsSceneRuntime);
    static void InvertSelection(AtomsSceneRuntime* atomsSceneRuntime);
    static void SetElementSelected(AtomsSceneRuntime* atomsSceneRuntime, const std::string& symbol, bool selected);

    static bool TranslateSelectedAndApply(
        AtomsSceneRuntime* atomsSceneRuntime,
        bool useFractionalCoords,
        const float delta[3]);

    static bool SetSelectedRadiusAndApply(AtomsSceneRuntime* atomsSceneRuntime, float radius);
    static bool DeleteSelected(AtomsSceneRuntime* atomsSceneRuntime);
    static bool RestoreDeleted(AtomsSceneRuntime* atomsSceneRuntime);
};

} // namespace edit::application
