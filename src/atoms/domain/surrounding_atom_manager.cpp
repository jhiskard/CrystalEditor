/**
 * @file surrounding_atom_manager.cpp
 * @brief Boundary 주변 original atom에서 periodic image atom/bond를 생성하고 제거하는 흐름을 구현한다.
 */
#include "surrounding_atom_manager.h"

#include "../atoms_template.h"
#include "atom_manager.h"
#include "bond_manager.h"
#include "cell_manager.h"
#include "element_database.h"
#include "../infrastructure/batch_update_system.h"
#include "../../config/log_config.h"

#include <algorithm>

namespace atoms::domain {

SurroundingAtomManager::SurroundingAtomManager(::AtomsTemplate* parent)
    : m_parent(parent) {}

void SurroundingAtomManager::createSurroundingAtoms() {
    if (!m_parent) {
        return;
    }

    SPDLOG_INFO("Creating surrounding atoms with unified rendering system...");

    // 1. 이미 boundary 표시가 켜져 있으면 기존 surrounding atom/bond 상태를 먼저 제거한다.
    if (m_parent->isSurroundingsVisible()) {
        for (auto& [symbol, group] : atomGroups) {
            auto& transforms = group.transforms;
            auto& colors = group.colors;
            auto& atomIds = group.atomIds;
            auto& atomTypes = group.atomTypes;
            auto& originalIndices = group.originalIndices;

            for (int i = static_cast<int>(atomTypes.size()) - 1; i >= 0; --i) {
                if (atomTypes[i] == atoms::domain::AtomType::SURROUNDING) {
                    transforms.erase(transforms.begin() + i);
                    colors.erase(colors.begin() + i);
                    atomIds.erase(atomIds.begin() + i);
                    atomTypes.erase(atomTypes.begin() + i);
                    originalIndices.erase(originalIndices.begin() + i);
                }
            }
        }

        surroundingAtoms.clear();
        surroundingBonds.clear();
        SPDLOG_DEBUG("Cleared existing surrounding atoms");
    }

    // 2. Original atom과 unit cell이 없으면 periodic image를 계산할 기준이 없다.
    if (createdAtoms.empty() || !atoms::domain::isCellVisible()) {
        SPDLOG_WARN("Cannot create surrounding atoms: no atoms or no cell defined");
        return;
    }

    // 3. 대량 atom/bond group 변경이 한 번에 renderer로 반영되도록 batch scope를 연다.
    atoms::infrastructure::BatchUpdateSystem::BatchGuard guard(
        m_parent ? m_parent->batchSystem() : nullptr);

    try {
        // 4. Fractional 좌표가 cell boundary에서 threshold 이내인 original atom만 처리한다.
        const float threshold = 0.1f;
        int surroundingAtomsCreated = 0;
        int originalAtomsProcessed = 0;

        SPDLOG_DEBUG("Scanning original atoms for boundary proximity (threshold: {:.1f}%)", threshold * 100);

        for (const auto& originalAtom : createdAtoms) {
            if (originalAtom.atomType != atoms::domain::AtomType::ORIGINAL) {
                continue;
            }

            if (originalAtom.id == 0) {
                SPDLOG_WARN("Original atom {} has no ID - skipping surrounding generation",
                           originalAtom.symbol);
                continue;
            }

            // 5. 편집 중인 atom은 임시 위치를 기준으로 주변 atom을 생성한다.
            originalAtomsProcessed++;

            float fracCoords[3];
            float currentPosition[3];

            if (originalAtom.modified) {
                currentPosition[0] = originalAtom.tempPosition[0];
                currentPosition[1] = originalAtom.tempPosition[1];
                currentPosition[2] = originalAtom.tempPosition[2];
            } else {
                currentPosition[0] = originalAtom.position[0];
                currentPosition[1] = originalAtom.position[1];
                currentPosition[2] = originalAtom.position[2];
            }

            atoms::domain::cartesianToFractional(currentPosition, fracCoords, cellInfo.invmatrix);

            // 6. Fractional 좌표가 낮은/높은 cell face 근처인지 판정한다.
            bool nearLowBoundary = (fracCoords[0] <= threshold) ||
                                  (fracCoords[1] <= threshold) ||
                                  (fracCoords[2] <= threshold);
            bool nearHighBoundary = (fracCoords[0] >= (1.0f - threshold)) ||
                                   (fracCoords[1] >= (1.0f - threshold)) ||
                                   (fracCoords[2] >= (1.0f - threshold));

            if (!nearLowBoundary && !nearHighBoundary) {
                SPDLOG_DEBUG("Atom {} at fractional ({:.3f}, {:.3f}, {:.3f}) is NOT near boundary - skipping",
                           originalAtom.symbol, fracCoords[0], fracCoords[1], fracCoords[2]);
                continue;
            }

            SPDLOG_DEBUG("Atom {} at fractional ({:.3f}, {:.3f}, {:.3f}) is near boundary - creating surrounding atoms",
                        originalAtom.symbol, fracCoords[0], fracCoords[1], fracCoords[2]);

            std::vector<std::array<float, 3>> translationVectors;

            // 7. 각 축에서 어느 방향의 periodic image가 필요한지 결정한다.
            bool needsA_positive = (fracCoords[0] <= threshold);
            bool needsA_negative = (fracCoords[0] >= (1.0f - threshold));
            bool needsB_positive = (fracCoords[1] <= threshold);
            bool needsB_negative = (fracCoords[1] >= (1.0f - threshold));
            bool needsC_positive = (fracCoords[2] <= threshold);
            bool needsC_negative = (fracCoords[2] >= (1.0f - threshold));

            // 8. Face 방향 periodic image translation을 추가한다.
            if (needsA_positive) {
                translationVectors.push_back({cellInfo.matrix[0][0], cellInfo.matrix[0][1], cellInfo.matrix[0][2]});
            }
            if (needsA_negative) {
                translationVectors.push_back({-cellInfo.matrix[0][0], -cellInfo.matrix[0][1], -cellInfo.matrix[0][2]});
            }
            if (needsB_positive) {
                translationVectors.push_back({cellInfo.matrix[1][0], cellInfo.matrix[1][1], cellInfo.matrix[1][2]});
            }
            if (needsB_negative) {
                translationVectors.push_back({-cellInfo.matrix[1][0], -cellInfo.matrix[1][1], -cellInfo.matrix[1][2]});
            }
            if (needsC_positive) {
                translationVectors.push_back({cellInfo.matrix[2][0], cellInfo.matrix[2][1], cellInfo.matrix[2][2]});
            }
            if (needsC_negative) {
                translationVectors.push_back({-cellInfo.matrix[2][0], -cellInfo.matrix[2][1], -cellInfo.matrix[2][2]});
            }

            // 9. 두 face가 만나는 edge 방향 periodic image translation을 추가한다.
            if (needsA_positive && needsB_positive) {
                translationVectors.push_back({cellInfo.matrix[0][0] + cellInfo.matrix[1][0],
                                            cellInfo.matrix[0][1] + cellInfo.matrix[1][1],
                                            cellInfo.matrix[0][2] + cellInfo.matrix[1][2]});
            }
            if (needsA_positive && needsB_negative) {
                translationVectors.push_back({cellInfo.matrix[0][0] - cellInfo.matrix[1][0],
                                            cellInfo.matrix[0][1] - cellInfo.matrix[1][1],
                                            cellInfo.matrix[0][2] - cellInfo.matrix[1][2]});
            }
            if (needsA_negative && needsB_positive) {
                translationVectors.push_back({-cellInfo.matrix[0][0] + cellInfo.matrix[1][0],
                                            -cellInfo.matrix[0][1] + cellInfo.matrix[1][1],
                                            -cellInfo.matrix[0][2] + cellInfo.matrix[1][2]});
            }
            if (needsA_negative && needsB_negative) {
                translationVectors.push_back({-cellInfo.matrix[0][0] - cellInfo.matrix[1][0],
                                            -cellInfo.matrix[0][1] - cellInfo.matrix[1][1],
                                            -cellInfo.matrix[0][2] - cellInfo.matrix[1][2]});
            }

            if (needsB_positive && needsC_positive) {
                translationVectors.push_back({cellInfo.matrix[1][0] + cellInfo.matrix[2][0],
                                            cellInfo.matrix[1][1] + cellInfo.matrix[2][1],
                                            cellInfo.matrix[1][2] + cellInfo.matrix[2][2]});
            }
            if (needsB_positive && needsC_negative) {
                translationVectors.push_back({cellInfo.matrix[1][0] - cellInfo.matrix[2][0],
                                            cellInfo.matrix[1][1] - cellInfo.matrix[2][1],
                                            cellInfo.matrix[1][2] - cellInfo.matrix[2][2]});
            }
            if (needsB_negative && needsC_positive) {
                translationVectors.push_back({-cellInfo.matrix[1][0] + cellInfo.matrix[2][0],
                                            -cellInfo.matrix[1][1] + cellInfo.matrix[2][1],
                                            -cellInfo.matrix[1][2] + cellInfo.matrix[2][2]});
            }
            if (needsB_negative && needsC_negative) {
                translationVectors.push_back({-cellInfo.matrix[1][0] - cellInfo.matrix[2][0],
                                            -cellInfo.matrix[1][1] - cellInfo.matrix[2][1],
                                            -cellInfo.matrix[1][2] - cellInfo.matrix[2][2]});
            }

            if (needsA_positive && needsC_positive) {
                translationVectors.push_back({cellInfo.matrix[0][0] + cellInfo.matrix[2][0],
                                            cellInfo.matrix[0][1] + cellInfo.matrix[2][1],
                                            cellInfo.matrix[0][2] + cellInfo.matrix[2][2]});
            }
            if (needsA_positive && needsC_negative) {
                translationVectors.push_back({cellInfo.matrix[0][0] - cellInfo.matrix[2][0],
                                            cellInfo.matrix[0][1] - cellInfo.matrix[2][1],
                                            cellInfo.matrix[0][2] - cellInfo.matrix[2][2]});
            }
            if (needsA_negative && needsC_positive) {
                translationVectors.push_back({-cellInfo.matrix[0][0] + cellInfo.matrix[2][0],
                                            -cellInfo.matrix[0][1] + cellInfo.matrix[2][1],
                                            -cellInfo.matrix[0][2] + cellInfo.matrix[2][2]});
            }
            if (needsA_negative && needsC_negative) {
                translationVectors.push_back({-cellInfo.matrix[0][0] - cellInfo.matrix[2][0],
                                            -cellInfo.matrix[0][1] - cellInfo.matrix[2][1],
                                            -cellInfo.matrix[0][2] - cellInfo.matrix[2][2]});
            }

            // 10. 세 face가 만나는 corner 방향 periodic image translation을 추가한다.
            if (needsA_positive && needsB_positive && needsC_positive) {
                translationVectors.push_back({cellInfo.matrix[0][0] + cellInfo.matrix[1][0] + cellInfo.matrix[2][0],
                                            cellInfo.matrix[0][1] + cellInfo.matrix[1][1] + cellInfo.matrix[2][1],
                                            cellInfo.matrix[0][2] + cellInfo.matrix[1][2] + cellInfo.matrix[2][2]});
            }
            if (needsA_positive && needsB_positive && needsC_negative) {
                translationVectors.push_back({cellInfo.matrix[0][0] + cellInfo.matrix[1][0] - cellInfo.matrix[2][0],
                                            cellInfo.matrix[0][1] + cellInfo.matrix[1][1] - cellInfo.matrix[2][1],
                                            cellInfo.matrix[0][2] + cellInfo.matrix[1][2] - cellInfo.matrix[2][2]});
            }
            if (needsA_positive && needsB_negative && needsC_positive) {
                translationVectors.push_back({cellInfo.matrix[0][0] - cellInfo.matrix[1][0] + cellInfo.matrix[2][0],
                                            cellInfo.matrix[0][1] - cellInfo.matrix[1][1] + cellInfo.matrix[2][1],
                                            cellInfo.matrix[0][2] - cellInfo.matrix[1][2] + cellInfo.matrix[2][2]});
            }
            if (needsA_positive && needsB_negative && needsC_negative) {
                translationVectors.push_back({cellInfo.matrix[0][0] - cellInfo.matrix[1][0] - cellInfo.matrix[2][0],
                                            cellInfo.matrix[0][1] - cellInfo.matrix[1][1] - cellInfo.matrix[2][1],
                                            cellInfo.matrix[0][2] - cellInfo.matrix[1][2] - cellInfo.matrix[2][2]});
            }
            if (needsA_negative && needsB_positive && needsC_positive) {
                translationVectors.push_back({-cellInfo.matrix[0][0] + cellInfo.matrix[1][0] + cellInfo.matrix[2][0],
                                            -cellInfo.matrix[0][1] + cellInfo.matrix[1][1] + cellInfo.matrix[2][1],
                                            -cellInfo.matrix[0][2] + cellInfo.matrix[1][2] + cellInfo.matrix[2][2]});
            }
            if (needsA_negative && needsB_positive && needsC_negative) {
                translationVectors.push_back({-cellInfo.matrix[0][0] + cellInfo.matrix[1][0] - cellInfo.matrix[2][0],
                                            -cellInfo.matrix[0][1] + cellInfo.matrix[1][1] - cellInfo.matrix[2][1],
                                            -cellInfo.matrix[0][2] + cellInfo.matrix[1][2] - cellInfo.matrix[2][2]});
            }
            if (needsA_negative && needsB_negative && needsC_positive) {
                translationVectors.push_back({-cellInfo.matrix[0][0] - cellInfo.matrix[1][0] + cellInfo.matrix[2][0],
                                            -cellInfo.matrix[0][1] - cellInfo.matrix[1][1] + cellInfo.matrix[2][1],
                                            -cellInfo.matrix[0][2] - cellInfo.matrix[1][2] + cellInfo.matrix[2][2]});
            }
            if (needsA_negative && needsB_negative && needsC_negative) {
                translationVectors.push_back({-cellInfo.matrix[0][0] - cellInfo.matrix[1][0] - cellInfo.matrix[2][0],
                                            -cellInfo.matrix[0][1] - cellInfo.matrix[1][1] - cellInfo.matrix[2][1],
                                            -cellInfo.matrix[0][2] - cellInfo.matrix[1][2] - cellInfo.matrix[2][2]});
            }

            const auto& elementDB = atoms::domain::ElementDatabase::getInstance();

            // 11. 각 translation마다 원본 atom의 표시 속성을 복사한 surrounding atom을 생성한다.
            for (const auto& translation : translationVectors) {
                float surroundingPosition[3];
                surroundingPosition[0] = currentPosition[0] + translation[0];
                surroundingPosition[1] = currentPosition[1] + translation[1];
                surroundingPosition[2] = currentPosition[2] + translation[2];

                std::string symbol = originalAtom.modified ? originalAtom.tempSymbol : originalAtom.symbol;
                atoms::domain::Color4f color = elementDB.getDefaultColor(symbol);
                float radius = originalAtom.modified ? originalAtom.tempRadius : originalAtom.radius;
                radius = std::max(radius, 0.001f);

                m_parent->createAtomSphere(symbol.c_str(), color, radius, surroundingPosition, atoms::domain::AtomType::SURROUNDING);

                // createAtomSphere가 surroundingAtoms에 추가한 마지막 atom에 원본 추적 정보를 기록한다.
                if (!surroundingAtoms.empty()) {
                    surroundingAtoms.back().originalAtomId = originalAtom.id;
                    surroundingAtoms.back().bondRadius = std::max(originalAtom.bondRadius, 0.001f);
                    surroundingAtomsCreated++;

                    SPDLOG_DEBUG("Created surrounding atom {} (ID: {}) derived from original atom ID: {}",
                               symbol, surroundingAtoms.back().id, originalAtom.id);
                }
            }

            if (!translationVectors.empty()) {
                SPDLOG_DEBUG("Original atom {} (ID: {}) generated {} surrounding atoms",
                           originalAtom.symbol, originalAtom.id, translationVectors.size());
            }
        }

        // 12. Atom 생성이 끝난 뒤 표시 flag를 켜고 기존 surrounding bond를 정리한다.
        m_parent->setSurroundingsVisible(true);

        SPDLOG_INFO("Created {} surrounding atoms from {} boundary atoms (processed {}/{} original atoms)",
                    surroundingAtomsCreated,
                    surroundingAtomsCreated > 0 ? "some" : "none",
                    originalAtomsProcessed, createdAtoms.size());

        SPDLOG_DEBUG("Creating bonds for surrounding atoms...");

        // 기존 surrounding bond instance가 남아 있으면 group에서 제거하고 batch update를 예약한다.
        if (!surroundingBonds.empty()) {
            SPDLOG_DEBUG("Clearing {} existing surrounding bonds", surroundingBonds.size());
            for (const auto& bond : surroundingBonds) {
                if (bond.isInstanced && bond.instanceIndex != SIZE_MAX) {
                    if (atoms::domain::removeBondFromGroup(bond.bondGroupKey, bond.instanceIndex)) {
                        if (auto* batch = m_parent->batchSystem()) {
                            batch->scheduleBondGroupUpdate(bond.bondGroupKey);
                        }
                    }
                }
            }
            surroundingBonds.clear();
        }

        SPDLOG_DEBUG("Creating bonds between original and surrounding atoms...");

        // 13. Original-surrounding 조합을 포함해 bond graph를 다시 생성한다.
        m_parent->createBondsForAtoms({}, true, true, false);

        SPDLOG_INFO("Created surrounding bonds (all instanced)");

    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error during createSurroundingAtoms: {}", e.what());

        // 실패 중 생성된 surrounding atom/bond는 제거해 다음 생성 시 중복 상태를 방지한다.
        for (const auto& atom : surroundingAtoms) {
            if (atom.id != 0) {
                removeAtomFromGroup(atom.symbol, atom.id);
            }
        }
        surroundingAtoms.clear();
        surroundingBonds.clear();
        m_parent->setSurroundingsVisible(false);

        throw;
    }

    SPDLOG_INFO("Completed createSurroundingAtoms with boundary filtering and bond generation");
}

void SurroundingAtomManager::hideSurroundingAtoms() {
    if (!m_parent) {
        return;
    }

    SPDLOG_INFO("Hiding surrounding atoms with unified rendering system...");

    // Surrounding atom/bond 제거도 대량 group 변경이므로 batch scope에서 수행한다.
    atoms::infrastructure::BatchUpdateSystem::BatchGuard guard(
        m_parent ? m_parent->batchSystem() : nullptr);

    try {
        // 1. Original/surrounding bond가 섞인 group을 모두 비우고 bond ID를 초기화한다.
        SPDLOG_DEBUG("Clearing all bonds (original + surrounding) within batch...");

        int originalBondsCount = createdBonds.size();
        int surroundingBondsCount = surroundingBonds.size();

        clearAllBondGroups();
        createdBonds.clear();
        surroundingBonds.clear();
        m_parent->resetBondIdCounter(1);

        SPDLOG_INFO("Cleared all bonds: {} original + {} surrounding (all were instanced)",
                   originalBondsCount, surroundingBondsCount);

        SPDLOG_DEBUG("Removing surrounding atoms with unified rendering...");

        // 2. Surrounding atom instance를 atom group에서 제거하고 관련 group update를 예약한다.
        int atomsRemoved = 0;
        for (const auto& atom : surroundingAtoms) {
            if (atom.id != 0) {
                if (atoms::domain::removeAtomFromGroup(atom.symbol, atom.id)) {
                    if (auto* batch = m_parent->batchSystem()) {
                        batch->scheduleAtomGroupUpdate(atom.symbol);
                    }
                }
                atomsRemoved++;
            }
        }

        surroundingAtoms.clear();
        m_parent->setSurroundingsVisible(false);

        SPDLOG_INFO("Removed {} surrounding atoms (all were instanced)", atomsRemoved);

        SPDLOG_DEBUG("Recreating original bonds within batch...");

        // 3. Boundary 표시가 꺼진 상태의 original atom bond graph만 다시 만든다.
        m_parent->createBondsForAtoms({}, true, false, false);

        SPDLOG_INFO("Recreated bonds for original atoms only (all instanced)");

    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error during hideSurroundingAtoms: {}", e.what());

        // Cleanup 실패 후에도 표시 flag와 container는 비워 재진입 시 stale 상태를 줄인다.
        surroundingAtoms.clear();
        surroundingBonds.clear();
        m_parent->setSurroundingsVisible(false);

        throw;
    }

    SPDLOG_INFO("Completed hideSurroundingAtoms (all unified instanced)");
}

bool SurroundingAtomManager::isVisible() const {
    return m_parent ? m_parent->isSurroundingsVisible() : false;
}

void SurroundingAtomManager::setVisible(bool visible) {
    if (!m_parent) {
        return;
    }
    m_parent->setSurroundingsVisible(visible);
}

} // namespace atoms::domain
