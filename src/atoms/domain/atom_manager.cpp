/**
 * @file atom_manager.cpp
 * @brief AtomInfo 전역 container와 symbol별 atom group 조작을 구현한다.
 *
 * @details AtomsTemplate에서 생성한 atom은 createdAtoms/surroundingAtoms에 저장되고,
 * renderer update 입력은 atomGroups의 transform/color/id 병렬 배열에 저장된다.
 * AtomEditorUI의 temp 편집값 적용 시에는 AtomInfo, atomGroups, surrounding atom, bond
 * 재생성 여부를 함께 동기화한다.
 */
#include "atom_manager.h"
#include "../atoms_template.h"
#include "bond_manager.h"
#include "element_database.h"
#include "cell_manager.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace atoms {
namespace domain {

// atoms 기능 전체가 공유하는 atom domain state.
std::vector<atoms::domain::AtomInfo> createdAtoms;
std::vector<atoms::domain::AtomInfo> surroundingAtoms;
std::map<std::string, atoms::domain::AtomGroupInfo> atomGroups;

static bool surroundingsVisible = false; ///< atom_manager 내부 legacy 주변 atom 표시 flag.
static uint32_t nextAtomId = 1; ///< ORIGINAL/SURROUNDING atom이 공유하는 monotonic id counter.

bool isSurroundingsVisible() {
    return surroundingsVisible;
}

void setSurroundingsVisible(bool visible) {
    surroundingsVisible = visible;
}

uint32_t generateUniqueAtomId() {
    return nextAtomId++;
}

void applyAtomChanges(::AtomsTemplate* parent,
                      float bondScalingFactor,
                      const ElementDatabase& elementDB) {
    (void)bondScalingFactor;
    if (!parent) {
        SPDLOG_ERROR("applyAtomChanges called with null parent");
        return;
    }

    std::vector<size_t> modifiedAtomIndices;
    int changesApplied = 0;
    bool hasModifications = false;

    // 1) AtomEditorUI가 modified로 표시한 original atom index를 먼저 수집한다.
    for (size_t i = 0; i < createdAtoms.size(); ++i) {
        if (createdAtoms[i].modified) {
            hasModifications = true;
            modifiedAtomIndices.push_back(i);
        }
    }

    if (!hasModifications) {
        SPDLOG_DEBUG("No modified atoms found - skipping applyAtomChanges");
        return;
    }

    // 2) 적용 중 필요한 판정 기준과 bond 재생성 필요 여부를 초기화한다.
    SPDLOG_INFO("Applying atom changes for {} modified atoms", modifiedAtomIndices.size());

    constexpr float kMinAtomRadius = 0.001f;
    constexpr float kPositionEpsilon = 1e-6f;
    constexpr float kRadiusEpsilon = 1e-6f;
    bool hasBondAffectingChanges = false;

    for (size_t idx : modifiedAtomIndices) {
        atoms::domain::AtomInfo& atom = createdAtoms[idx];

        // 3) temp 편집값과 현재 확정값을 비교해 변경 종류를 나눈다.
        bool symbolChanged = (atom.symbol != atom.tempSymbol);
        bool positionChanged =
            std::fabs(atom.position[0] - atom.tempPosition[0]) > kPositionEpsilon ||
            std::fabs(atom.position[1] - atom.tempPosition[1]) > kPositionEpsilon ||
            std::fabs(atom.position[2] - atom.tempPosition[2]) > kPositionEpsilon;
        bool radiusChanged =
            std::fabs(atom.radius - atom.tempRadius) > kRadiusEpsilon;

        if (symbolChanged) {
            // 4-A) symbol 변경은 기존 symbol group에서 제거하고 새 symbol group에 다시 등록한다.
            hasBondAffectingChanges = true;
            SPDLOG_DEBUG("Symbol changed for atom {}: {} -> {}", idx + 1, atom.symbol, atom.tempSymbol);

            std::string oldSymbol = atom.symbol;
            if (atom.id != 0) {
                removeAtomFromGroup(oldSymbol, atom.id);
                if (auto* batch = parent->batchSystem()) {
                    batch->scheduleAtomGroupUpdate(oldSymbol);
                }
            }

            atom.symbol = atom.tempSymbol;
            atom.position[0] = atom.tempPosition[0];
            atom.position[1] = atom.tempPosition[1];
            atom.position[2] = atom.tempPosition[2];
            atom.fracPosition[0] = atom.tempFracPosition[0];
            atom.fracPosition[1] = atom.tempFracPosition[1];
            atom.fracPosition[2] = atom.tempFracPosition[2];

            // 4-B) symbol과 radius를 같이 바꿨으면 수동 radius를 유지하고, 아니면 새 원소 기본값을 따른다.
            if (radiusChanged) {
                const float clampedRadius = std::max(atom.tempRadius, kMinAtomRadius);
                atom.radius = clampedRadius;
                atom.tempRadius = clampedRadius;
            } else {
                float newRadius = elementDB.getDefaultRadius(atom.symbol);
                atom.radius = std::max(newRadius, kMinAtomRadius);
                atom.tempRadius = atom.radius;
            }
            atom.bondRadius = std::max(elementDB.getDefaultRadius(atom.symbol), kMinAtomRadius);

            atom.color = elementDB.getDefaultColor(atom.symbol);

            // 4-C) 새 symbol group과 renderer pipeline을 준비한다.
            initializeAtomGroup(atom.symbol, atom.radius);
            parent->initializeUnifiedAtomGroupVTK(atom.symbol, atom.radius);

            // 4-D) 현재 atom 위치/반지름으로 instancing transform을 다시 만든다.
            float adjustedRadius = atom.radius * 0.5f;
            vtkSmartPointer<vtkTransform> transform = vtkSmartPointer<vtkTransform>::New();
            transform->Identity();
            transform->Translate(atom.position[0], atom.position[1], atom.position[2]);

            float scaleFactor = adjustedRadius / 0.5f;
            transform->Scale(scaleFactor, scaleFactor, scaleFactor);

            atoms::domain::addAtomToGroup(atom.symbol, transform, atom.color, atom.id, atom.atomType, idx);
            if (auto* batch = parent->batchSystem()) {
                batch->scheduleAtomGroupUpdate(atom.symbol);
            }

            SPDLOG_DEBUG("Migrated atom {} from group {} to group {} (ID: {})",
                        idx + 1, oldSymbol, atom.symbol, atom.id);

        } else if (positionChanged || radiusChanged) {
            // 5-A) symbol이 같으면 기존 group instance transform만 갱신한다.
            SPDLOG_DEBUG("Position/radius changed for atom {}: updating transform", idx + 1);
            if (positionChanged) {
                hasBondAffectingChanges = true;
            }

            // 5-B) 확정 좌표/반지름과 fractional 좌표를 temp 값으로 교체한다.
            float oldPosition[3] = {atom.position[0], atom.position[1], atom.position[2]};
            atom.position[0] = atom.tempPosition[0];
            atom.position[1] = atom.tempPosition[1];
            atom.position[2] = atom.tempPosition[2];
            atom.fracPosition[0] = atom.tempFracPosition[0];
            atom.fracPosition[1] = atom.tempFracPosition[1];
            atom.fracPosition[2] = atom.tempFracPosition[2];
            atom.radius = std::max(atom.tempRadius, kMinAtomRadius);
            atom.tempRadius = atom.radius;

            float positionDelta[3] = {
                atom.position[0] - oldPosition[0],
                atom.position[1] - oldPosition[1],
                atom.position[2] - oldPosition[2]
            };

            bool hasPositionChange =
                (positionDelta[0] != 0.0f || positionDelta[1] != 0.0f || positionDelta[2] != 0.0f);

            // 5-C) atom id로 group instance를 찾아 transform translation/scale을 갱신한다.
            if (atom.id != 0 && atomGroups.find(atom.symbol) != atomGroups.end()) {
                auto& group = atomGroups[atom.symbol];
                auto it = std::find(group.atomIds.begin(), group.atomIds.end(), atom.id);
                if (it != group.atomIds.end()) {
                    size_t instanceIndex = std::distance(group.atomIds.begin(), it);
                    if (instanceIndex < group.transforms.size()) {
                        vtkSmartPointer<vtkTransform> existingTransform = group.transforms[instanceIndex];
                        if (existingTransform) {
                            existingTransform->Identity();
                            existingTransform->Translate(atom.position[0], atom.position[1], atom.position[2]);

                            float adjustedRadius = atom.radius * 0.5f;
                            float scaleFactor = adjustedRadius / 0.5f;
                            existingTransform->Scale(scaleFactor, scaleFactor, scaleFactor);

                            if (auto* batch = parent->batchSystem()) {
                                batch->scheduleAtomGroupUpdate(atom.symbol);
                            }

                            SPDLOG_DEBUG("Updated existing transform for atom {} (ID: {}, instance: {})",
                                       idx + 1, atom.id, instanceIndex);
                        }
                    }
                }
            }

            // 5-D) 주변 atom 표시 중이면 원본 atom에서 파생된 SURROUNDING atom도 같은 delta로 갱신한다.
            if (parent->isSurroundingsVisible() && atom.id != 0 && (hasPositionChange || radiusChanged)) {
                SPDLOG_DEBUG("Updating SURROUNDING atoms derived from original atom {} (ID: {}, positionChanged: {}, radiusChanged: {})",
                           idx + 1, atom.id, hasPositionChange, radiusChanged);

                int updatedSurroundingAtoms = 0;
                std::set<std::string> updatedSurroundingGroups;

                for (size_t j = 0; j < surroundingAtoms.size(); j++) {
                    atoms::domain::AtomInfo& surroundingAtom = surroundingAtoms[j];

                    if (surroundingAtom.originalAtomId == atom.id) {
                        // 5-E) 위치 변경은 periodic image의 Cartesian/Fractional/temp 좌표를 함께 이동시킨다.
                        float oldSurroundingPosition[3] = {
                            surroundingAtom.position[0],
                            surroundingAtom.position[1],
                            surroundingAtom.position[2]
                        };
                        const float oldSurroundingRadius = surroundingAtom.radius;

                        if (hasPositionChange) {
                            surroundingAtom.position[0] += positionDelta[0];
                            surroundingAtom.position[1] += positionDelta[1];
                            surroundingAtom.position[2] += positionDelta[2];

                            atoms::domain::cartesianToFractional(
                                surroundingAtom.position,
                                surroundingAtom.fracPosition,
                                cellInfo.invmatrix);

                            surroundingAtom.tempPosition[0] = surroundingAtom.position[0];
                            surroundingAtom.tempPosition[1] = surroundingAtom.position[1];
                            surroundingAtom.tempPosition[2] = surroundingAtom.position[2];
                            surroundingAtom.tempFracPosition[0] = surroundingAtom.fracPosition[0];
                            surroundingAtom.tempFracPosition[1] = surroundingAtom.fracPosition[1];
                            surroundingAtom.tempFracPosition[2] = surroundingAtom.fracPosition[2];
                        }

                        // 5-F) 표시 반지름 변경은 surrounding atom에도 동일하게 반영한다.
                        if (radiusChanged) {
                            surroundingAtom.radius = atom.radius;
                            surroundingAtom.tempRadius = surroundingAtom.radius;
                        }

                        // 5-G) surrounding atom의 group transform을 갱신하고 symbol별 update 대상에 기록한다.
                        if (surroundingAtom.id != 0 && atomGroups.find(surroundingAtom.symbol) != atomGroups.end()) {
                            auto& surroundingGroup = atomGroups[surroundingAtom.symbol];
                            auto surr_it = std::find(surroundingGroup.atomIds.begin(),
                                                     surroundingGroup.atomIds.end(),
                                                     surroundingAtom.id);
                            if (surr_it != surroundingGroup.atomIds.end()) {
                                size_t surroundingInstanceIndex = std::distance(surroundingGroup.atomIds.begin(), surr_it);
                                if (surroundingInstanceIndex < surroundingGroup.transforms.size()) {
                                    vtkSmartPointer<vtkTransform> surroundingTransform =
                                        surroundingGroup.transforms[surroundingInstanceIndex];

                                    if (surroundingTransform) {
                                        surroundingTransform->Identity();
                                        surroundingTransform->Translate(surroundingAtom.position[0],
                                                                       surroundingAtom.position[1],
                                                                       surroundingAtom.position[2]);

                                        float surroundingAdjustedRadius = surroundingAtom.radius * 0.5f;
                                        float surroundingScaleFactor = surroundingAdjustedRadius / 0.5f;
                                        surroundingTransform->Scale(surroundingScaleFactor,
                                                                  surroundingScaleFactor,
                                                                  surroundingScaleFactor);

                                        updatedSurroundingGroups.insert(surroundingAtom.symbol);
                                    }
                                }
                            }
                        }

                        updatedSurroundingAtoms++;

                        if (hasPositionChange && radiusChanged) {
                            SPDLOG_DEBUG("Updated SURROUNDING atom {} (ID: {}) derived from original atom {} - position: ({:.3f}, {:.3f}, {:.3f}) -> ({:.3f}, {:.3f}, {:.3f}), radius: {:.3f} -> {:.3f}",
                                       j + 1, surroundingAtom.id, atom.id,
                                       oldSurroundingPosition[0], oldSurroundingPosition[1], oldSurroundingPosition[2],
                                       surroundingAtom.position[0], surroundingAtom.position[1], surroundingAtom.position[2],
                                       oldSurroundingRadius, surroundingAtom.radius);
                        } else if (hasPositionChange) {
                            SPDLOG_DEBUG("Updated SURROUNDING atom {} (ID: {}) derived from original atom {} - position: ({:.3f}, {:.3f}, {:.3f}) -> ({:.3f}, {:.3f}, {:.3f})",
                                       j + 1, surroundingAtom.id, atom.id,
                                       oldSurroundingPosition[0], oldSurroundingPosition[1], oldSurroundingPosition[2],
                                       surroundingAtom.position[0], surroundingAtom.position[1], surroundingAtom.position[2]);
                        } else if (radiusChanged) {
                            SPDLOG_DEBUG("Updated SURROUNDING atom {} (ID: {}) derived from original atom {} - radius: {:.3f} -> {:.3f}",
                                       j + 1, surroundingAtom.id, atom.id,
                                       oldSurroundingRadius, surroundingAtom.radius);
                        }
                    }
                }

                // 5-H) 수정된 surrounding group만 batch update 대상으로 예약한다.
                for (const std::string& groupSymbol : updatedSurroundingGroups) {
                    if (auto* batch = parent->batchSystem()) {
                        batch->scheduleAtomGroupUpdate(groupSymbol);
                    }
                }

                if (updatedSurroundingAtoms > 0) {
                    SPDLOG_INFO("Updated {} SURROUNDING atoms derived from original atom {} (ID: {})",
                               updatedSurroundingAtoms, idx + 1, atom.id);
                }
            }

        } else {
            SPDLOG_DEBUG("No actual changes detected for atom {} despite modified flag", idx + 1);
        }

        // 6) 적용이 끝난 atom은 temp 값을 확정 값과 동기화하고 modified flag를 내린다.
        atom.tempSymbol = atom.symbol;
        atom.tempPosition[0] = atom.position[0];
        atom.tempPosition[1] = atom.position[1];
        atom.tempPosition[2] = atom.position[2];
        atom.tempFracPosition[0] = atom.fracPosition[0];
        atom.tempFracPosition[1] = atom.fracPosition[1];
        atom.tempFracPosition[2] = atom.fracPosition[2];
        atom.tempRadius = atom.radius;

        atom.modified = false;
        changesApplied++;

        SPDLOG_DEBUG("Applied changes to atom {}: symbol={}, position=({:.4f}, {:.4f}, {:.4f}), radius={:.3f}",
                    idx + 1, atom.symbol, atom.position[0], atom.position[1], atom.position[2], atom.radius);
    }

    SPDLOG_INFO("Applied changes to {} atoms", changesApplied);

    // 7) 표시 radius만 바뀐 경우 bondRadius는 유지되므로 bond 재생성을 생략한다.
    if (!hasBondAffectingChanges) {
        SPDLOG_INFO("Skipping bond regeneration: only visual radius changes were applied");
        return;
    }

    SPDLOG_INFO("Regenerating ALL bonds due to bond-affecting atom modifications...");

    bool wasSurroundingsVisible = parent->isSurroundingsVisible();
    if (wasSurroundingsVisible) {
        // 8) bond를 깨끗하게 재생성하기 위해 surrounding atom/bond를 임시 제거한다.
        SPDLOG_DEBUG("Temporarily disabling surrounding atoms for clean bond regeneration");
        parent->hideSurroundingAtoms();
    }

    // 9) original atom 기준 bond를 full rebuild한다.
    SPDLOG_DEBUG("Creating all bonds from scratch");
    parent->createAllBonds();
    SPDLOG_DEBUG("All bonds recreated successfully");

    if (wasSurroundingsVisible) {
        // 10) 기존에 주변 atom 표시 중이었다면 새 atom/bond 상태 기준으로 다시 생성한다.
        SPDLOG_DEBUG("Re-enabling surrounding atoms with updated bonds");
        parent->createSurroundingAtoms();
    }

    SPDLOG_INFO("Completed full bond regeneration for {} modified atoms", changesApplied);
}

void initializeAtomGroup(const std::string& symbol, float radius) {
    auto it = atomGroups.find(symbol);
    if (it == atomGroups.end()) {
        // 새 symbol group은 renderer update가 들어오기 전 instance 배열을 받을 준비만 한다.
        AtomGroupInfo group;
        group.element    = symbol;
        group.baseRadius = radius;

        atomGroups.emplace(symbol, std::move(group));
        SPDLOG_INFO("Initialized new atom group: {} (radius = {})", symbol, radius);
    } else {
        // 이미 존재하는 group은 기준 반지름만 갱신한다. 기존 instance 배열은 유지한다.
        it->second.baseRadius = radius;
        SPDLOG_INFO("Updated atom group radius: {} (radius = {})", symbol, radius);
    }
}

bool hasAtomGroup(const std::string& symbol) {
    return atomGroups.find(symbol) != atomGroups.end();
}

AtomGroupInfo* findAtomGroup(const std::string& symbol) {
    auto it = atomGroups.find(symbol);
    if (it == atomGroups.end()) {
        return nullptr;
    }
    return &it->second;
}

void addAtomToGroup(const std::string& symbol,
                    vtkSmartPointer<vtkTransform> transform,
                    // const ImVec4& color,
                    const Color4f& color, 
                    uint32_t atomId,
                    AtomType atomType,
                    size_t originalIndex) 
{
    auto it = atomGroups.find(symbol);
    if (it == atomGroups.end()) {
        SPDLOG_ERROR("addAtomToGroup: atom group '{}' not found", symbol);
        return;
    }

    auto& group = it->second;
    // AtomGroupInfo의 병렬 배열은 같은 index가 하나의 atom instance를 나타낸다.
    group.transforms.push_back(transform);
    group.colors.push_back(color);
    group.atomIds.push_back(atomId);
    group.atomTypes.push_back(atomType);
    group.originalIndices.push_back(originalIndex);
}

bool removeAtomFromGroup(const std::string& symbol, uint32_t atomId) {
    auto it = atomGroups.find(symbol);
    if (it == atomGroups.end()) {
        SPDLOG_WARN("removeAtomFromGroup: atom group '{}' not found", symbol);
        return false;
    }

    auto& group = it->second;
    const auto& ids = group.atomIds;

    auto pos = std::find(ids.begin(), ids.end(), atomId);
    if (pos == ids.end()) {
        SPDLOG_WARN("removeAtomFromGroup: atom {} not found in group '{}'", atomId, symbol);
        return false;
    }

    size_t index = static_cast<size_t>(std::distance(ids.begin(), pos));

    // 같은 index의 transform/color/id/type/source-index를 함께 제거해 병렬 배열 정합성을 유지한다.
    group.transforms.erase(group.transforms.begin() + index);
    group.colors.erase(group.colors.begin() + index);
    group.atomIds.erase(group.atomIds.begin() + index);
    group.atomTypes.erase(group.atomTypes.begin() + index);
    group.originalIndices.erase(group.originalIndices.begin() + index);

    return true;
}

void clearAllAtomGroups() {
    for (auto& [symbol, group] : atomGroups) {
        group.transforms.clear();
        group.colors.clear();
        group.atomIds.clear();
        group.atomTypes.clear();
        group.originalIndices.clear();
    }
    atomGroups.clear();

    SPDLOG_INFO("AtomManager: cleared all atom groups");
}

const std::map<std::string, AtomGroupInfo>& getAtomGroups() {
    return atomGroups;
}

bool getAtomPositionAndRadius(
    const atoms::domain::AtomInfo& atom, double position[3], double& radius
) {
    try {
        // 1) bond 계산에는 표시 radius가 아니라 bondRadius를 사용하고 최소값을 보장한다.
        const double bondRadius = static_cast<double>(
            std::max(atom.bondRadius, 0.001f));

        // 2) 편집 중인 atom은 아직 apply 전이라도 temp 위치로 bond preview를 계산한다.
        if (atom.modified) {
            position[0] = static_cast<double>(atom.tempPosition[0]);
            position[1] = static_cast<double>(atom.tempPosition[1]);
            position[2] = static_cast<double>(atom.tempPosition[2]);
            radius = bondRadius;
            return true;
        }
        
        // 3) 일반 상태에서는 확정 Cartesian 좌표와 bondRadius를 반환한다.
        position[0] = static_cast<double>(atom.position[0]);
        position[1] = static_cast<double>(atom.position[1]);
        position[2] = static_cast<double>(atom.position[2]);
        radius = bondRadius;
        
        return true;
        
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error getting atom position/radius: {}", e.what());
        return false;
    }
}

} // atoms
} // domain 
