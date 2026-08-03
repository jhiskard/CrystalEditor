/**
 * @file bond_manager.cpp
 * @brief BondInfo 전역 container와 2-color bond group 조작을 구현한다.
 *
 * @details bond 생성은 atom pair 후보를 거리 기준으로 판정하고, 각 bond를 두 segment
 * transform으로 나누어 BondGroupInfo에 저장한다. renderer 갱신은 AtomsTemplate을 통해
 * BondRenderer 또는 legacy VTKRenderer로 위임된다.
 */
#include "bond_manager.h"
#include "../atoms_template.h"
#include "../../vtk_viewer.h"
#include <algorithm>
#include <cmath>
#include <cfloat>
#include <unordered_map>
#include <set>


namespace atoms {
namespace domain {

// atoms 기능 전체가 공유하는 bond domain state.
std::vector<atoms::domain::BondInfo> createdBonds;
std::vector<atoms::domain::BondInfo> surroundingBonds;
std::map<std::string, atoms::domain::BondGroupInfo> bondGroups;

namespace {
/**
 * @brief bond group renderer pipeline을 생성한다.
 *
 * @details BondRenderer가 있으면 해당 facade를 우선 사용하고, 없으면 AtomsTemplate의
 * legacy VTKRenderer bridge로 fallback한다.
 */
void initializeBondGroupRenderer(AtomsTemplate* parent, const std::string& bondTypeKey, float radius) {
    if (!parent) {
        return;
    }
    if (auto* renderer = parent->bondRenderer()) {
        renderer->initializeBondGroup(bondTypeKey, radius);
        return;
    }
    parent->initializeBondGroupVTK(bondTypeKey, radius);
}

/**
 * @brief bond group renderer update를 batch 상태에 맞춰 예약하거나 즉시 실행한다.
 */
void updateBondGroupRenderer(AtomsTemplate* parent, const std::string& bondTypeKey) {
    if (!parent) {
        return;
    }
    // 1) BatchUpdateSystem이 batch mode이면 renderer update를 queue에 넣고 반환한다.
    if (auto* batch = parent->batchSystem()) {
        if (batch->isBatchMode()) {
            batch->scheduleBondGroupUpdate(bondTypeKey);
            return;
        }
    }
    // 2) parent batch 상태 fallback도 같은 queue 경로로 처리한다.
    if (parent->isBatchMode()) {
        if (auto* batch = parent->batchSystem()) {
            batch->scheduleBondGroupUpdate(bondTypeKey);
        }
        return;
    }

    auto it = bondGroups.find(bondTypeKey);
    if (it == bondGroups.end()) {
        return;
    }
    // 3) batch가 아니면 renderer에 즉시 반영하고 viewer render를 요청한다.
    if (auto* renderer = parent->bondRenderer()) {
        renderer->updateBondGroup(bondTypeKey, it->second);
        VtkViewer::Instance().RequestRender();
        return;
    }
    parent->updateBondGroupVTK(bondTypeKey);
    VtkViewer::Instance().RequestRender();
}

/**
 * @brief 모든 bond group renderer pipeline을 정리한다.
 */
void clearAllBondGroupsRenderer(AtomsTemplate* parent) {
    if (!parent) {
        return;
    }
    if (auto* renderer = parent->bondRenderer()) {
        renderer->clearAllBondGroups();
        return;
    }
    parent->clearAllBondGroupsVTK();
}
} // namespace

bool hasBondGroup(const std::string& key) {
    return bondGroups.find(key) != bondGroups.end();
}

BondGroupInfo* findBondGroup(const std::string& key) {
    auto it = bondGroups.find(key);
    return (it == bondGroups.end()) ? nullptr : &it->second;
}

void initializeBondGroup(const std::string& key, float baseRadius) {
    auto it = bondGroups.find(key);
    if (it == bondGroups.end()) {
        // 새 bond type group은 renderer update가 들어오기 전 2-color instance 배열을 받을 준비만 한다.
        BondGroupInfo info;
        info.key = key;
        info.baseRadius = baseRadius;
        bondGroups.emplace(key, std::move(info));
        SPDLOG_DEBUG("Domain: Initialized bond group '{}' (radius={})", key, baseRadius);
    } else {
        // 이미 존재하는 group은 기준 반지름만 갱신하고 기존 instance 배열은 유지한다.
        it->second.baseRadius = baseRadius;
        SPDLOG_DEBUG("Domain: Updated bond group '{}' (radius={})", key, baseRadius);
    }
}

void clearAllBondGroups() {
    bondGroups.clear();
    SPDLOG_DEBUG("Domain: Cleared all bond groups");
}

const std::map<std::string, BondGroupInfo>& getBondGroups() {
    return bondGroups;
}

std::string generateBondTypeKey(const std::string& element1, const std::string& element2) {
    // element order에 관계없이 같은 bond type key가 나오도록 정렬한다.
    if (element1 <= element2) {
        return element1 + "-" + element2;
    }
    return element2 + "-" + element1;
}

float calculateBondRadius(const atoms::domain::AtomInfo& atom1, const atoms::domain::AtomInfo& atom2) {
    // bond cylinder는 두 endpoint bondRadius 중 작은 값을 기준으로 얇게 표시한다.
    float radius1 = std::max(atom1.bondRadius, 0.001f);
    float radius2 = std::max(atom2.bondRadius, 0.001f);

    return std::min(radius1, radius2) * 0.25f;
}

int findAtomIndex(const atoms::domain::AtomInfo& atom, const std::vector<atoms::domain::AtomInfo>& atomList) {
    // 1) 현재 경로에서는 atom id가 가장 안정적인 식별자이다.
    if (atom.id != 0) {
        for (size_t i = 0; i < atomList.size(); ++i) {
            if (atomList[i].id == atom.id) {
                SPDLOG_DEBUG("Found atom by ID {} at index {}", atom.id, i);
                return static_cast<int>(i);
            }
        }
        SPDLOG_DEBUG("Atom ID {} not found in atom list", atom.id);
    }

    // 2) legacy 호출에서는 참조 identity가 유일한 단서일 수 있어 pointer 비교로 fallback한다.
    for (size_t i = 0; i < atomList.size(); ++i) {
        if (&atomList[i] == &atom) {
            SPDLOG_DEBUG("Found atom by pointer at index {}", i);
            return static_cast<int>(i);
        }
    }

    SPDLOG_DEBUG("Atom not found in list (ID: {}, symbol: {})", atom.id, atom.symbol);
    return -1;
}

atoms::domain::AtomInfo* findAtomById(uint32_t atomId, std::vector<atoms::domain::AtomInfo>& atomList) {
    if (atomId == 0) {
        SPDLOG_DEBUG("Invalid atom ID (0) provided to findAtomById");
        return nullptr;
    }

    for (auto& atom : atomList) {
        if (atom.id == atomId) {
            SPDLOG_DEBUG("Found atom with ID {} in atom list", atomId);
            return &atom;
        }
    }

    SPDLOG_DEBUG("Atom with ID {} not found in atom list of size {}", atomId, atomList.size());
    return nullptr;
}

std::pair<vtkSmartPointer<vtkTransform>, vtkSmartPointer<vtkTransform>>
calculateBondTransforms2Color(
    const atoms::domain::AtomInfo& atom1, const atoms::domain::AtomInfo& atom2
) {
    // 1) modified atom은 temp position을 사용해 edit preview와 bond 생성 기준을 맞춘다.
    double position1[3], position2[3];
    double radius1 = static_cast<double>(std::max(atom1.bondRadius, 0.001f));
    double radius2 = static_cast<double>(std::max(atom2.bondRadius, 0.001f));

    if (atom1.modified) {
        position1[0] = atom1.tempPosition[0];
        position1[1] = atom1.tempPosition[1];
        position1[2] = atom1.tempPosition[2];
    } else {
        position1[0] = atom1.position[0];
        position1[1] = atom1.position[1];
        position1[2] = atom1.position[2];
    }

    if (atom2.modified) {
        position2[0] = atom2.tempPosition[0];
        position2[1] = atom2.tempPosition[1];
        position2[2] = atom2.tempPosition[2];
    } else {
        position2[0] = atom2.position[0];
        position2[1] = atom2.position[1];
        position2[2] = atom2.position[2];
    }

    // 2) endpoint vector와 bond 길이를 계산하고 degenerate bond를 거른다.
    double dx = position2[0] - position1[0];
    double dy = position2[1] - position1[1];
    double dz = position2[2] - position1[2];
    double height = std::sqrt(dx*dx + dy*dy + dz*dz);

    if (height < 1e-6) {
        SPDLOG_WARN("Bond length too small: {:.6f}", height);
        return std::make_pair(nullptr, nullptr);
    }

    // 3) bondRadius 비율로 두 색상 segment가 만나는 내부 분할점을 잡는다.
    double ratio = (radius1/(radius1+radius2));
    double centerX = (position1[0] + ratio*dx);
    double centerY = (position1[1] + ratio*dy);
    double centerZ = (position1[2] + ratio*dz);

    double direction[3] = {dx/height, dy/height, dz/height};
    double halfHeight = height / 2.0;

    double centerAC_X = (position1[0] + centerX) / 2.0;
    double centerAC_Y = (position1[1] + centerY) / 2.0;
    double centerAC_Z = (position1[2] + centerZ) / 2.0;

    double centerCB_X = (centerX + position2[0]) / 2.0;
    double centerCB_Y = (centerY + position2[1]) / 2.0;
    double centerCB_Z = (centerZ + position2[2]) / 2.0;

    // 4) cylinder local Y축을 bond direction에 맞추기 위한 orthonormal basis를 만든다.
    double v1[3] = {0.0, 0.0, 0.0};
    double v2[3] = {0.0, 0.0, 0.0};
    double v3[3] = {direction[0], direction[1], direction[2]};

    const double referenceAxes[3][3] = {
        {1.0, 0.0, 0.0},
        {0.0, 1.0, 0.0},
        {0.0, 0.0, 1.0}
    };
    int axisOrder[3] = {0, 1, 2};
    std::sort(axisOrder, axisOrder + 3, [&](int lhs, int rhs) {
        const double lhsDot = std::abs(
            v3[0] * referenceAxes[lhs][0] +
            v3[1] * referenceAxes[lhs][1] +
            v3[2] * referenceAxes[lhs][2]);
        const double rhsDot = std::abs(
            v3[0] * referenceAxes[rhs][0] +
            v3[1] * referenceAxes[rhs][1] +
            v3[2] * referenceAxes[rhs][2]);
        return lhsDot < rhsDot;
    });

    bool hasBasis = false;
    constexpr double kBasisEpsilon = 1e-8;
    for (int orderIndex = 0; orderIndex < 3 && !hasBasis; ++orderIndex) {
        const double* reference = referenceAxes[axisOrder[orderIndex]];

        v2[0] = v3[1] * reference[2] - v3[2] * reference[1];
        v2[1] = v3[2] * reference[0] - v3[0] * reference[2];
        v2[2] = v3[0] * reference[1] - v3[1] * reference[0];

        double v2Len = std::sqrt(v2[0]*v2[0] + v2[1]*v2[1] + v2[2]*v2[2]);
        if (v2Len <= kBasisEpsilon) {
            continue;
        }

        v2[0] /= v2Len;
        v2[1] /= v2Len;
        v2[2] /= v2Len;

        v1[0] = v2[1]*v3[2] - v2[2]*v3[1];
        v1[1] = v2[2]*v3[0] - v2[0]*v3[2];
        v1[2] = v2[0]*v3[1] - v2[1]*v3[0];

        double v1Len = std::sqrt(v1[0]*v1[0] + v1[1]*v1[1] + v1[2]*v1[2]);
        if (v1Len <= kBasisEpsilon) {
            continue;
        }

        v1[0] /= v1Len;
        v1[1] /= v1Len;
        v1[2] /= v1Len;
        hasBasis = true;
    }

    if (!hasBasis) {
        SPDLOG_WARN("Failed to build bond transform basis between {} and {}", atom1.symbol, atom2.symbol);
        return std::make_pair(nullptr, nullptr);
    }

    // 5) 첫 번째 color segment transform을 midpoint(position1-center)에 배치한다.
    vtkSmartPointer<vtkTransform> transform1 = vtkSmartPointer<vtkTransform>::New();
    vtkSmartPointer<vtkMatrix4x4> matrix1 = vtkSmartPointer<vtkMatrix4x4>::New();

    matrix1->SetElement(0, 0, v2[0]);
    matrix1->SetElement(1, 0, v2[1]);
    matrix1->SetElement(2, 0, v2[2]);

    matrix1->SetElement(0, 1, v3[0]);
    matrix1->SetElement(1, 1, v3[1]);
    matrix1->SetElement(2, 1, v3[2]);

    matrix1->SetElement(0, 2, v1[0]);
    matrix1->SetElement(1, 2, v1[1]);
    matrix1->SetElement(2, 2, v1[2]);

    matrix1->SetElement(0, 3, centerAC_X);
    matrix1->SetElement(1, 3, centerAC_Y);
    matrix1->SetElement(2, 3, centerAC_Z);

    transform1->SetMatrix(matrix1);
    transform1->Scale(1.0, halfHeight, 1.0);

    // 6) 두 번째 color segment transform을 midpoint(center-position2)에 배치한다.
    vtkSmartPointer<vtkTransform> transform2 = vtkSmartPointer<vtkTransform>::New();
    vtkSmartPointer<vtkMatrix4x4> matrix2 = vtkSmartPointer<vtkMatrix4x4>::New();

    matrix2->SetElement(0, 0, v2[0]);
    matrix2->SetElement(1, 0, v2[1]);
    matrix2->SetElement(2, 0, v2[2]);

    matrix2->SetElement(0, 1, v3[0]);
    matrix2->SetElement(1, 1, v3[1]);
    matrix2->SetElement(2, 1, v3[2]);

    matrix2->SetElement(0, 2, v1[0]);
    matrix2->SetElement(1, 2, v1[1]);
    matrix2->SetElement(2, 2, v1[2]);

    matrix2->SetElement(0, 3, centerCB_X);
    matrix2->SetElement(1, 3, centerCB_Y);
    matrix2->SetElement(2, 3, centerCB_Z);

    transform2->SetMatrix(matrix2);
    transform2->Scale(1.0, halfHeight, 1.0);

    SPDLOG_DEBUG("Calculated 2-color bond transforms: length={:.3f}, centers=({:.3f},{:.3f},{:.3f})-({:.3f},{:.3f},{:.3f})",
                height, centerAC_X, centerAC_Y, centerAC_Z, centerCB_X, centerCB_Y, centerCB_Z);

    return std::make_pair(transform1, transform2);
}

void addBondToGroup2Color(
    const std::string& bondTypeKey,
    vtkSmartPointer<vtkTransform> transform1,
    vtkSmartPointer<vtkTransform> transform2,
    const atoms::domain::Color4f& color1,
    const atoms::domain::Color4f& color2,
    uint32_t bondId
) {
    if (bondGroups.find(bondTypeKey) == bondGroups.end()) {
        SPDLOG_ERROR("Bond group not found for key: {}", bondTypeKey);
        return;
    }

    auto& group = bondGroups[bondTypeKey];

    // BondGroupInfo의 병렬 배열은 같은 index가 하나의 2-color bond instance를 나타낸다.
    group.transforms1.push_back(transform1);
    group.transforms2.push_back(transform2);

    group.colors1.push_back(color1);
    group.colors2.push_back(color2);

    group.bondIds.push_back(bondId);

    SPDLOG_DEBUG("Added 2-color bond instance to group: {} (total: {})",
                bondTypeKey, group.transforms1.size());
}

bool removeBondFromGroup(const std::string& bondTypeKey, size_t instanceIndex) {
    if (bondGroups.find(bondTypeKey) == bondGroups.end()) {
        SPDLOG_DEBUG("Bond group not found for key: {}", bondTypeKey);
        return false;
    }

    auto& group = bondGroups[bondTypeKey];

    if (instanceIndex >= group.transforms1.size()) {
        SPDLOG_WARN("Instance index {} out of range for bond group: {} (size: {})",
                   instanceIndex, bondTypeKey, group.transforms1.size());
        return false;
    }

    // 같은 index의 두 transform, 두 color, bond id를 함께 제거해 병렬 배열 정합성을 유지한다.
    group.transforms1.erase(group.transforms1.begin() + instanceIndex);
    group.transforms2.erase(group.transforms2.begin() + instanceIndex);
    group.colors1.erase(group.colors1.begin() + instanceIndex);
    group.colors2.erase(group.colors2.begin() + instanceIndex);
    group.bondIds.erase(group.bondIds.begin() + instanceIndex);
    return true;
}

void createBond(
    AtomsTemplate* parent,
    const atoms::domain::AtomInfo& atom1,
    const atoms::domain::AtomInfo& atom2,
    atoms::domain::BondType bondType,
    float bondScalingFactor,
    const atoms::domain::ElementDatabase& elementDB
) {
    (void)bondScalingFactor;
    (void)elementDB;
    if (!parent) {
        SPDLOG_ERROR("createBond called with null parent");
        return;
    }

    // 1) 원소쌍 key와 renderer cylinder radius를 계산하고 group/pipeline을 보장한다.
    std::string bondTypeKey = atoms::domain::generateBondTypeKey(atom1.symbol, atom2.symbol);
    float bondRadius = atoms::domain::calculateBondRadius(atom1, atom2);

    atoms::domain::initializeBondGroup(bondTypeKey, bondRadius);
    initializeBondGroupRenderer(parent, bondTypeKey, bondRadius);

    // 2) 하나의 bond를 endpoint별 색상 segment 두 개로 나누는 transform을 계산한다.
    auto transforms = atoms::domain::calculateBondTransforms2Color(atom1, atom2);
    if (!transforms.first || !transforms.second) {
        SPDLOG_ERROR("Failed to calculate 2-color bond transforms between {} and {}", 
                    atom1.symbol, atom2.symbol);
        return;
    }

    uint32_t bondId = parent->generateUniqueBondId();

    // 3) surrounding bond는 원본 atom보다 어둡게 표시한다.
    atoms::domain::Color4f adjustedColor1 = atom1.color;
    atoms::domain::Color4f adjustedColor2 = atom2.color;

    if (bondType == atoms::domain::BondType::SURROUNDING) {
        float colorMultiplier = 200.0f / 255.0f;
        adjustedColor1.r *= colorMultiplier;
        adjustedColor1.g *= colorMultiplier;
        adjustedColor1.b *= colorMultiplier;
        adjustedColor2.r *= colorMultiplier;
        adjustedColor2.g *= colorMultiplier;
        adjustedColor2.b *= colorMultiplier;
    }

    atoms::domain::addBondToGroup2Color(
        bondTypeKey, transforms.first, transforms.second, 
        adjustedColor1, adjustedColor2, bondId);

    // 4) BondInfo에는 id 기반 endpoint와 legacy index 기반 endpoint를 함께 저장한다.
    atoms::domain::BondInfo bondInfo;
    bondInfo.id = bondId;
    bondInfo.isInstanced = true;
    bondInfo.bondGroupKey = bondTypeKey;
    bondInfo.bondType = bondType;
    bondInfo.structureId = atom1.structureId;
    bondInfo.atom1Id = atom1.id;
    bondInfo.atom2Id = atom2.id;

    if (bondType == atoms::domain::BondType::ORIGINAL) {
        // original bond는 createdAtoms index를 우선 사용하고 surrounding endpoint는 음수 index로 fallback한다.
        bondInfo.atom1Index = findAtomIndex(atom1, createdAtoms);
        bondInfo.atom2Index = findAtomIndex(atom2, createdAtoms);

        if (bondInfo.atom1Index == -1) {
            int surroundingIndex = findAtomIndex(atom1, surroundingAtoms);
            if (surroundingIndex != -1) {
                bondInfo.atom1Index = -(surroundingIndex + 1);
            }
        }

        if (bondInfo.atom2Index == -1) {
            int surroundingIndex = findAtomIndex(atom2, surroundingAtoms);
            if (surroundingIndex != -1) {
                bondInfo.atom2Index = -(surroundingIndex + 1);
            }
        }
    } else {
        // surrounding bond는 surroundingAtoms index를 우선 사용하고 original endpoint는 createdAtoms index로 fallback한다.
        bondInfo.atom1Index = findAtomIndex(atom1, surroundingAtoms);
        bondInfo.atom2Index = findAtomIndex(atom2, surroundingAtoms);

        if (bondInfo.atom1Index == -1) {
            int originalIndex = findAtomIndex(atom1, createdAtoms);
            if (originalIndex != -1) {
                bondInfo.atom1Index = originalIndex;
            }
        }

        if (bondInfo.atom2Index == -1) {
            int originalIndex = findAtomIndex(atom2, createdAtoms);
            if (originalIndex != -1) {
                bondInfo.atom2Index = originalIndex;
            }
        }
    }

    if (bondGroups.find(bondTypeKey) != bondGroups.end()) {
        bondInfo.instanceIndex = bondGroups[bondTypeKey].transforms1.size() - 1;
    }

    // 5) bond type에 맞는 domain container에 저장한 뒤 renderer update를 예약/실행한다.
    if (bondType == atoms::domain::BondType::ORIGINAL) {
        createdBonds.push_back(bondInfo);
    } else {
        surroundingBonds.push_back(bondInfo);
    }

    updateBondGroupRenderer(parent, bondTypeKey);

    SPDLOG_DEBUG("Created bond {} between {} and {} in group {} (CPU instancing only)", 
                bondId, atom1.symbol, atom2.symbol, bondTypeKey);
}

void createBondsForAtoms(
    AtomsTemplate* parent,
    const std::vector<uint32_t>& atomIds,
    bool includeOriginal,
    bool includeSurrounding,
    bool clearExisting,
    float bondScalingFactor,
    const atoms::domain::ElementDatabase& elementDB
) {
    if (!parent) {
        SPDLOG_ERROR("createBondsForAtoms called with null parent");
        return;
    }

    SPDLOG_INFO("Creating bonds with optimized spatial grid + unified batch system (ID-based)...");
    SPDLOG_INFO("  Original: {}, Surrounding: {}, Clear existing: {}, Target IDs: {}", 
                includeOriginal, includeSurrounding, clearExisting, atomIds.size());

    // 1) full rebuild 요청이면 domain bond state와 renderer group을 먼저 정리한다.
    if (clearExisting) {
        SPDLOG_DEBUG("Clearing existing bonds in batch mode");
        if (includeOriginal) {
            clearAllBondGroups();
            clearAllBondGroupsRenderer(parent);
            createdBonds.clear();
        }

        if (includeSurrounding && !surroundingBonds.empty()) {
            surroundingBonds.clear();
        }
    }

    // 2) 처리 대상 atom pointer와 original/surrounding flag를 하나의 목록으로 만든다.
    std::vector<std::pair<const atoms::domain::AtomInfo*, bool>> atomsToProcess;

    if (includeOriginal) {
        if (atomIds.empty()) {
            for (const auto& atom : createdAtoms) {
                atomsToProcess.push_back({&atom, true});
            }
        } else {
            for (uint32_t atomId : atomIds) {
                atoms::domain::AtomInfo* atom = findAtomById(atomId, createdAtoms);
                if (atom) {
                    atomsToProcess.push_back({atom, true});
                    SPDLOG_DEBUG("Added original atom with ID {} to processing list", atomId);
                } else {
                    SPDLOG_WARN("Original atom with ID {} not found, skipping", atomId);
                }
            }
        }
    }

    if (includeSurrounding && parent->isSurroundingsVisible()) {
        for (const auto& atom : surroundingAtoms) {
            atomsToProcess.push_back({&atom, false});
        }
    }

    if (atomsToProcess.empty()) {
        SPDLOG_WARN("No atoms to process for bond creation");
        return;
    }

    // 3) symbol pair key 조합을 미리 계산해 로그/확장용 cache 상태를 만든다.
    SPDLOG_DEBUG("🎯 Pre-computing bond type keys for caching optimization");

    std::set<std::string> uniqueElements;
    for (const auto& [atom, isOriginal] : atomsToProcess) {
        (void)isOriginal;
        std::string symbolToUse = atom->modified ? atom->tempSymbol : atom->symbol;
        uniqueElements.insert(symbolToUse);
    }

    std::unordered_map<std::string, std::string> bondTypeKeyCache;
    for (const std::string& element1 : uniqueElements) {
        for (const std::string& element2 : uniqueElements) {
            std::string pairKey = element1 + ":" + element2;
            bondTypeKeyCache[pairKey] = atoms::domain::generateBondTypeKey(element1, element2);
        }
    }

    SPDLOG_DEBUG("Pre-computed {} bond type key combinations for {} unique elements", 
                bondTypeKeyCache.size(), uniqueElements.size());

    // 4) spatial grid cell size에 사용할 최대 bond 후보 거리를 추정한다.
    float maxBondDistance = 0.0f;
    for (const auto& [atom, isOriginal] : atomsToProcess) {
        (void)isOriginal;
        float radius = std::max(atom->bondRadius, 0.001f);
        float estimatedMaxDistance = radius * 2.0f * bondScalingFactor;
        maxBondDistance = std::max(maxBondDistance, estimatedMaxDistance);
    }
    maxBondDistance *= 1.2f;

    SPDLOG_DEBUG("Max bond distance calculated: {:.3f}", maxBondDistance);

    float minPos[3] = {FLT_MAX, FLT_MAX, FLT_MAX};
    float maxPos[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};

    // 5) 처리 대상 atom의 bounding box를 계산한다. modified atom은 temp position을 사용한다.
    for (const auto& [atom, isOriginal] : atomsToProcess) {
        (void)isOriginal;
        double position[3];
        double radius;

        if (!getAtomPositionAndRadius(*atom, position, radius)) {
            continue;
        }

        for (int i = 0; i < 3; i++) {
            float pos = static_cast<float>(position[i]);
            minPos[i] = std::min(minPos[i], pos);
            maxPos[i] = std::max(maxPos[i], pos);
        }
    }

    for (int i = 0; i < 3; i++) {
        minPos[i] -= maxBondDistance;
        maxPos[i] += maxBondDistance;
    }

    float gridSize[3];
    int gridDimensions[3];

    // 6) 최대 bond 후보 거리 기준으로 grid dimension을 정한다.
    for (int i = 0; i < 3; i++) {
        gridSize[i] = maxPos[i] - minPos[i];
        gridDimensions[i] = std::max(1, static_cast<int>(std::ceil(gridSize[i] / maxBondDistance)));
    }

    int totalCells = gridDimensions[0] * gridDimensions[1] * gridDimensions[2];

    SPDLOG_DEBUG("Spatial grid: {}x{}x{} = {} cells, cell size: {:.3f}", 
                gridDimensions[0], gridDimensions[1], gridDimensions[2], 
                totalCells, maxBondDistance);

    std::unordered_map<int, std::vector<size_t>> spatialGrid;

    // 7) atom index를 spatial grid cell에 배치한다.
    for (size_t atomIdx = 0; atomIdx < atomsToProcess.size(); atomIdx++) {
        const auto& [atom, isOriginal] = atomsToProcess[atomIdx];
        (void)isOriginal;

        double position[3];
        double radius;

        if (!getAtomPositionAndRadius(*atom, position, radius)) {
            continue;
        }

        int cellX = static_cast<int>((position[0] - minPos[0]) / maxBondDistance);
        int cellY = static_cast<int>((position[1] - minPos[1]) / maxBondDistance);
        int cellZ = static_cast<int>((position[2] - minPos[2]) / maxBondDistance);

        cellX = std::max(0, std::min(cellX, gridDimensions[0] - 1));
        cellY = std::max(0, std::min(cellY, gridDimensions[1] - 1));
        cellZ = std::max(0, std::min(cellZ, gridDimensions[2] - 1));

        int cellIndex = cellZ * (gridDimensions[0] * gridDimensions[1]) + 
                       cellY * gridDimensions[0] + cellX;

        spatialGrid[cellIndex].push_back(atomIdx);
    }

    int newBondsCreated = 0;
    int totalPairsChecked = 0;
    int totalPairsSkipped = 0;

    const int neighborOffsets[27][3] = {
        {-1,-1,-1}, {-1,-1,0}, {-1,-1,1},
        {-1, 0,-1}, {-1, 0,0}, {-1, 0,1},
        {-1, 1,-1}, {-1, 1,0}, {-1, 1,1},
        { 0,-1,-1}, { 0,-1,0}, { 0,-1,1},
        { 0, 0,-1}, { 0, 0,0}, { 0, 0,1},
        { 0, 1,-1}, { 0, 1,0}, { 0, 1,1},
        { 1,-1,-1}, { 1,-1,0}, { 1,-1,1},
        { 1, 0,-1}, { 1, 0,0}, { 1, 0,1},
        { 1, 1,-1}, { 1, 1,0}, { 1, 1,1}
    };

    SPDLOG_DEBUG("🚀 Starting batch bond creation loop (updates deferred)");

    // 8) 각 cell과 26개 neighbor cell만 검사해 O(N^2) 전체 pair 검사를 줄인다.
    for (const auto& [cellIndex, atomIndicesInCell] : spatialGrid) {
        if (atomIndicesInCell.empty()) continue;

        int cellZ = cellIndex / (gridDimensions[0] * gridDimensions[1]);
        int cellY = (cellIndex % (gridDimensions[0] * gridDimensions[1])) / gridDimensions[0];
        int cellX = cellIndex % gridDimensions[0];

        for (int neighborIdx = 0; neighborIdx < 27; neighborIdx++) {
            int neighborX = cellX + neighborOffsets[neighborIdx][0];
            int neighborY = cellY + neighborOffsets[neighborIdx][1];
            int neighborZ = cellZ + neighborOffsets[neighborIdx][2];

            if (neighborX < 0 || neighborX >= gridDimensions[0] ||
                neighborY < 0 || neighborY >= gridDimensions[1] ||
                neighborZ < 0 || neighborZ >= gridDimensions[2]) {
                continue;
            }

            int neighborCellIndex = neighborZ * (gridDimensions[0] * gridDimensions[1]) + 
                                   neighborY * gridDimensions[0] + neighborX;

            auto neighborIt = spatialGrid.find(neighborCellIndex);
            if (neighborIt == spatialGrid.end()) {
                continue;
            }

            const auto& neighborAtomIndices = neighborIt->second;

            for (size_t i : atomIndicesInCell) {
                for (size_t j : neighborAtomIndices) {
                    if (i >= j) {
                        totalPairsSkipped++;
                        continue;
                    }

                    const atoms::domain::AtomInfo* atom1 = atomsToProcess[i].first;
                    const atoms::domain::AtomInfo* atom2 = atomsToProcess[j].first;
                    bool atom1IsOriginal = atomsToProcess[i].second;
                    bool atom2IsOriginal = atomsToProcess[j].second;
                    const bool isOriginalOriginal = atom1IsOriginal && atom2IsOriginal;
                    const bool isSurroundingSurrounding = !atom1IsOriginal && !atom2IsOriginal;

                    totalPairsChecked++;

                    // 9-A) 주변-주변 결합은 원본 atom 기반 주변 표시 정책상 만들지 않는다.
                    if (isSurroundingSurrounding) {
                        continue;
                    }

                    // 9-B) 주변 atom 증분 생성 시 기존 original-original bond 중복 생성을 막는다.
                    if (!clearExisting && includeOriginal && includeSurrounding && isOriginalOriginal) {
                        continue;
                    }

                    // 9-C) atomIds가 지정된 original-only 경로에서는 선택된 id pair만 허용한다.
                    if (!atomIds.empty() && isOriginalOriginal) {
                        uint32_t id1 = atom1->id;
                        uint32_t id2 = atom2->id;

                        bool id1Selected = std::find(atomIds.begin(), atomIds.end(), id1) != atomIds.end();
                        bool id2Selected = std::find(atomIds.begin(), atomIds.end(), id2) != atomIds.end();

                        if (!id1Selected || !id2Selected) {
                            continue;
                        }

                        SPDLOG_DEBUG("Both atoms (ID: {}, ID: {}) are in selected list, creating bond", id1, id2);
                    }

                    // 10) 거리 판정을 통과한 pair만 BondInfo와 2-color group instance로 만든다.
                    if (atoms::domain::shouldCreateBond(*atom1, *atom2, elementDB, bondScalingFactor)) {
                        atoms::domain::BondType bondType = isOriginalOriginal ?
                        atoms::domain::BondType::ORIGINAL : 
                        atoms::domain::BondType::SURROUNDING;

                        createBond(parent, *atom1, *atom2, bondType, bondScalingFactor, elementDB);
                        newBondsCreated++;

                        if (newBondsCreated % 100 == 0) {
                            SPDLOG_DEBUG("Created {} bonds so far...", newBondsCreated);
                        }
                    }
                }
            }
        }
    }

    // 11) spatial grid가 실제로 줄인 candidate pair 수와 생성 결과를 로그로 남긴다.
    size_t totalAtoms = atomsToProcess.size();
    size_t naivePairCount = totalAtoms * (totalAtoms - 1) / 2;
    float reductionPercentage = totalAtoms > 1 ? 
        100.0f * (1.0f - static_cast<float>(totalPairsChecked) / naivePairCount) : 0.0f;

    SPDLOG_INFO("🚀 Optimized spatial grid + batch mode results (ID-based):");
    SPDLOG_INFO("  Target atom IDs: {} (empty = all atoms)", atomIds.size());
    SPDLOG_INFO("  Total atoms processed: {}", totalAtoms);
    SPDLOG_INFO("  Grid cells used: {}/{}", spatialGrid.size(), totalCells);
    SPDLOG_INFO("  Pre-computed bond type keys: {}", bondTypeKeyCache.size());
    SPDLOG_INFO("  Pairs checked: {} (vs {} naive approach)", totalPairsChecked, naivePairCount);
    SPDLOG_INFO("  Pairs skipped (optimization): {}", totalPairsSkipped);
    SPDLOG_INFO("  Spatial computational reduction: {:.1f}%", reductionPercentage);
    SPDLOG_INFO("  Bonds created: {} (all instanced, batch mode: {})", 
               newBondsCreated, parent->isBatchMode() ? "active" : "individual");
}

void clearAllBonds(AtomsTemplate* parent) {
    SPDLOG_INFO("Clearing all bonds with unified batch system...");
    
    try {
        // 1) 로그용 기존 bond 수를 보존한다.
        int originalBondsCount = createdBonds.size();
        int surroundingBondsCount = surroundingBonds.size();

        // 2) renderer group을 먼저 비우고 domain group/state를 정리한다.
        SPDLOG_INFO("Clearing bond groups within batch...");
        clearAllBondGroups();
        clearAllBondGroupsRenderer(parent);

        createdBonds.clear();
        surroundingBonds.clear();

        SPDLOG_INFO("Cleared {} original bonds and {} surrounding bonds within batch", 
                    originalBondsCount, surroundingBondsCount);

    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error during clearAllBonds: {}", e.what());
        // 예외가 발생해도 domain bond container는 빈 상태로 맞춰 둔다.
        createdBonds.clear();
        surroundingBonds.clear();
        throw;
    }

    SPDLOG_INFO("Completed clearAllBonds within batch - rendering deferred to batch end");
}

void addBondsToGroups(
    AtomsTemplate* parent,
    int atomIndex,
    float bondScalingFactor,
    const atoms::domain::ElementDatabase& elementDB
) {
    if (!parent) {
        SPDLOG_ERROR("addBondsToGroups called with null parent");
        return;
    }

    if (atomIndex < 0 || atomIndex >= static_cast<int>(createdAtoms.size())) {
        SPDLOG_WARN("Invalid atom index for bond addition: {}", atomIndex);
        return;
    }

    const atoms::domain::AtomInfo& targetAtom = createdAtoms[atomIndex];
    int newBondsCreated = 0;

    SPDLOG_DEBUG("Adding bonds for atom {} with unified data structure", atomIndex);

    try {
        // 1) target original atom과 다른 created atom 사이의 bond를 검사한다.
        for (size_t i = 0; i < createdAtoms.size(); i++) {
            if (i == static_cast<size_t>(atomIndex)) continue;

            const atoms::domain::AtomInfo& otherAtom = createdAtoms[i];

            if (atoms::domain::shouldCreateBond(targetAtom, otherAtom, elementDB, bondScalingFactor)) {
                createBond(parent, targetAtom, otherAtom, atoms::domain::BondType::ORIGINAL, bondScalingFactor, elementDB);
                newBondsCreated++;
            }
        }

        // 2) 주변 atom 표시 중이면 target original atom과 surrounding atom 사이도 검사한다.
        if (parent->isSurroundingsVisible()) {
            for (const auto& surroundingAtom : surroundingAtoms) {
                if (atoms::domain::shouldCreateBond(targetAtom, surroundingAtom, elementDB, bondScalingFactor)) {
                    createBond(parent, targetAtom, surroundingAtom, atoms::domain::BondType::SURROUNDING, bondScalingFactor, elementDB);
                    newBondsCreated++;
                }
            }
        }

        SPDLOG_DEBUG("Added {} new bonds for atom {} with unified indexing (batch mode: {})", 
                    newBondsCreated, atomIndex, 
                    parent->isBatchMode() ? "scheduled" : "immediate");

    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error adding bonds for atom {}: {}", atomIndex, e.what());
        throw;
    }
}

void updateAllBondGroupThickness(AtomsTemplate* parent, float thickness) {
    if (!parent) {
        SPDLOG_ERROR("updateAllBondGroupThickness called with null parent");
        return;
    }

    // 1) renderer property를 즉시 갱신한다.
    auto* renderer = parent->vtkRenderer();
    if (renderer) {
        renderer->updateAllBondGroupThickness(thickness);
    }

    // 2) 모든 bond group을 batch update 대상으로 예약해 instancing buffer와 표시 상태를 맞춘다.
    if (auto* batch = parent->batchSystem()) {
        for (const auto& [bondTypeKey, group] : bondGroups) {
            (void)group;
            batch->scheduleBondGroupUpdate(bondTypeKey);
        }
    }
}

void updateAllBondGroupOpacity(AtomsTemplate* parent, float opacity) {
    if (!parent) {
        SPDLOG_ERROR("updateAllBondGroupOpacity called with null parent");
        return;
    }

    // 1) renderer property를 즉시 갱신한다.
    auto* renderer = parent->vtkRenderer();
    if (renderer) {
        renderer->updateAllBondGroupOpacity(opacity);
    }

    // 2) 모든 bond group을 batch update 대상으로 예약해 instancing buffer와 표시 상태를 맞춘다.
    if (auto* batch = parent->batchSystem()) {
        for (const auto& [bondTypeKey, group] : bondGroups) {
            (void)group;
            batch->scheduleBondGroupUpdate(bondTypeKey);
        }
    }
}

bool shouldCreateBond(
    const AtomInfo& atom1,
    const AtomInfo& atom2,
    const ElementDatabase& elementDB,
    float bondScalingFactor
) {
    (void)elementDB;
    double position1[3], position2[3];
    double radius1, radius2;

    // 1) atom_manager helper를 통해 modified atom의 temp position까지 반영한다.
    if (!getAtomPositionAndRadius(atom1, position1, radius1)) {
        SPDLOG_DEBUG("Failed to get position/radius for atom1");
        return false;
    }

    if (!getAtomPositionAndRadius(atom2, position2, radius2)) {
        SPDLOG_DEBUG("Failed to get position/radius for atom2");
        return false;
    }

    if (&atom1 == &atom2) {
        return false;
    }

    // 2) 두 atom 사이의 Cartesian distance를 계산하고 zero-length pair를 제외한다.
    double dx = position2[0] - position1[0];
    double dy = position2[1] - position1[1];
    double dz = position2[2] - position1[2];
    double distance = std::sqrt(dx*dx + dy*dy + dz*dz);

    if (distance < 1e-6) {
        SPDLOG_DEBUG("Atoms are at the same position, skipping bond creation");
        return false;
    }

    // 3) 두 atom의 bondRadius 합에 UI scaling factor와 내부 보정값을 적용한다.
    double bondDistance = radius1 + radius2;
    double scaledBondDistance = bondDistance * bondScalingFactor * 0.8;

    // 4) 너무 가깝거나 너무 먼 pair는 bond로 만들지 않는다.
    double minBondDistance = 0.1;
    double maxBondDistance = scaledBondDistance * 1.5;

    bool shouldBond = (distance >= minBondDistance && distance <= maxBondDistance);

    if (shouldBond) {
        SPDLOG_DEBUG("Bond created: {} - {} (distance: {:.3f}, threshold: {:.3f})",
                     atom1.symbol, atom2.symbol, distance, scaledBondDistance);
    } else {
        SPDLOG_DEBUG("Bond rejected: {} - {} (distance: {:.3f}, threshold: {:.3f})",
                     atom1.symbol, atom2.symbol, distance, scaledBondDistance);
    }

    return shouldBond;
}

} //atoms
} // domain 
