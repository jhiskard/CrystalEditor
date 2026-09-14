/**
 * @file mesh_manager.cpp
 * @brief MeshManager singleton의 Mesh 생성/삭제, tree visibility, shared volume 설정, XSF placeholder 등록을 구현한다.
 *
 * @details FileLoader와 AtomsTemplate에서 넘어온 dataset을 Mesh로 만들고 VtkViewer scene에
 * actor/volume을 등록한 뒤, LCRS tree와 id map에 같은 id로 저장한다. 이 파일은 header의 API
 * 계약을 반복하지 않고, tree-map-scene 동기화 순서와 shared volume setting snapshot 적용 흐름만
 * 구현부에서 보강한다.
 */
#include "mesh_manager.h"
#include "vtk_viewer_runtime_adapter.h"
#include "mesh_detail.h"

// Standard library
#include <algorithm>
#include <cassert>

// VTK
#include <vtkDataSet.h>
#include <vtkActor.h>
#include <vtkActor2D.h>
#include <vtkScalarBarActor.h>


MeshManager::MeshManager() {
    // Root Mesh는 import dataset을 갖지 않고 ModelTree와 child insertion의 anchor 역할만 한다.
    MeshUPtr meshRoot = Mesh::New("Mesh");
    assert(meshRoot != nullptr && "Failed to create mesh root!");

    // Mesh id와 TreeNode id가 같은 root를 먼저 만든 뒤 id map에 유일 소유권을 저장한다.
    m_MeshTree = LcrsTree::New(meshRoot->GetId(), meshRoot->GetName());
    m_IdToMeshMap[meshRoot->GetId()] = std::move(meshRoot);

#ifdef DEBUG_BUILD
    createTestMeshItems();
#endif
}

MeshManager::~MeshManager() {
}

namespace {
/**
 * @brief Mesh 하나의 현재 volume 표시 상태를 shared settings snapshot으로 복사한다.
 */
MeshManager::VolumeDisplaySettings buildVolumeDisplaySettingsFromMesh(const Mesh& mesh) {
    MeshManager::VolumeDisplaySettings settings;
    settings.renderMode = mesh.GetVolumeRenderMode();
    settings.volumeVisibility = mesh.GetVolumeMeshVisibility();
    settings.colorPreset = mesh.GetVolumeColorPreset();
    settings.colorMidpoint = mesh.GetVolumeColorMidpoint();
    settings.colorSharpness = mesh.GetVolumeColorSharpness();
    settings.window = mesh.GetVolumeWindow();
    settings.level = mesh.GetVolumeLevel();
    settings.opacityMin = mesh.GetVolumeRenderOpacityMin();
    settings.opacityMax = mesh.GetVolumeRenderOpacity();
    settings.sampleDistanceIndex = mesh.GetVolumeSampleDistanceIndex();
    settings.quality = mesh.GetVolumeQuality();

    const double* meshColor = mesh.GetVolumeMeshColor();
    if (meshColor) {
        settings.meshColor[0] = meshColor[0];
        settings.meshColor[1] = meshColor[1];
        settings.meshColor[2] = meshColor[2];
    }
    settings.meshOpacity = mesh.GetVolumeMeshOpacity();
    const double* edgeColor = mesh.GetVolumeMeshEdgeColor();
    if (edgeColor) {
        settings.meshEdgeColor[0] = edgeColor[0];
        settings.meshEdgeColor[1] = edgeColor[1];
        settings.meshEdgeColor[2] = edgeColor[2];
    }
    return settings;
}
}  // namespace

// DEBUG_BUILD에서는 실제 file loading 없이 tree link, traversal, PrintMeshTree() 출력을 확인할 수 있도록
// synthetic Mesh hierarchy를 생성한다.
#ifdef DEBUG_BUILD
void MeshManager::createTestMeshItems() {
    MeshUPtr mesh1 = Mesh::New("Mesh1");
    TreeNode* node1 = m_MeshTree->InsertItem(mesh1->GetId(), mesh1->GetName());
    m_IdToMeshMap[mesh1->GetId()] = std::move(mesh1);

    MeshUPtr mesh2 = Mesh::New("Mesh2");
    TreeNode* node2 = m_MeshTree->InsertItem(mesh2->GetId(), mesh2->GetName());
    m_IdToMeshMap[mesh2->GetId()] = std::move(mesh2);

    MeshUPtr mesh3 = Mesh::New("Mesh3");
    TreeNode* node3 = m_MeshTree->InsertItem(mesh3->GetId(), mesh3->GetName());
    m_IdToMeshMap[mesh3->GetId()] = std::move(mesh3);

    MeshUPtr mesh4 = Mesh::New("Mesh4");
    TreeNode* node4 = m_MeshTree->InsertItem(mesh4->GetId(), mesh4->GetName());
    m_IdToMeshMap[mesh4->GetId()] = std::move(mesh4);

    MeshUPtr mesh11 = Mesh::New("Mesh11");
    TreeNode* node11 = m_MeshTree->InsertItem(mesh11->GetId(), mesh11->GetName(), node1);
    m_IdToMeshMap[mesh11->GetId()] = std::move(mesh11);

    MeshUPtr mesh12 = Mesh::New("Mesh12");
    TreeNode* node12 = m_MeshTree->InsertItem(mesh12->GetId(), mesh12->GetName(), node1);
    m_IdToMeshMap[mesh12->GetId()] = std::move(mesh12);

    MeshUPtr mesh13 = Mesh::New("Mesh13");
    TreeNode* node13 = m_MeshTree->InsertItem(mesh13->GetId(), mesh13->GetName(), node1);
    m_IdToMeshMap[mesh13->GetId()] = std::move(mesh13);

    MeshUPtr mesh21 = Mesh::New("Mesh21");
    TreeNode* node21 = m_MeshTree->InsertItem(mesh21->GetId(), mesh21->GetName(), node2);
    m_IdToMeshMap[mesh21->GetId()] = std::move(mesh21);

    MeshUPtr mesh22 = Mesh::New("Mesh22");
    TreeNode* node22 = m_MeshTree->InsertItem(mesh22->GetId(), mesh22->GetName(), node2);
    m_IdToMeshMap[mesh22->GetId()] = std::move(mesh22);

    MeshUPtr mesh23 = Mesh::New("Mesh23");
    TreeNode* node23 = m_MeshTree->InsertItem(mesh23->GetId(), mesh23->GetName(), node2);
    m_IdToMeshMap[mesh23->GetId()] = std::move(mesh23);

    MeshUPtr mesh131 = Mesh::New("Mesh131");
    TreeNode* node131 = m_MeshTree->InsertItem(mesh131->GetId(), mesh131->GetName(), node13);
    m_IdToMeshMap[mesh131->GetId()] = std::move(mesh131);

    MeshUPtr mesh132 = Mesh::New("Mesh132");
    TreeNode* node132 = m_MeshTree->InsertItem(mesh132->GetId(), mesh132->GetName(), node13);
    m_IdToMeshMap[mesh132->GetId()] = std::move(mesh132);

    MeshUPtr mesh133 = Mesh::New("Mesh133");
    TreeNode* node133 = m_MeshTree->InsertItem(mesh133->GetId(), mesh133->GetName(), node13);
    m_IdToMeshMap[mesh133->GetId()] = std::move(mesh133);
}
#endif

Mesh* MeshManager::InsertMesh(const char* name, vtkSmartPointer<vtkDataSet> edgeDataSet,
    vtkSmartPointer<vtkDataSet> faceDataSet, vtkSmartPointer<vtkDataSet> volumeDataSet,
    int32_t parentId) {
    if (parentId < 0) {
        assert(false && "Parent id should be greater than or equal to 0.");
        return nullptr;
    }

    // Mesh::New()가 dataset별 mapper/actor/volume pipeline을 만든 뒤 manager가 소유권을 넘겨받는다.
    MeshUPtr newMesh = Mesh::New(name, edgeDataSet, faceDataSet, volumeDataSet);
    if (newMesh == nullptr) {
        return nullptr;
    }

    TreeNode* parentNode = m_MeshTree->GetTreeNodeByIdMutable(parentId);
    if (parentNode == nullptr) {
        return nullptr;
    }

    // Scene prop 등록을 먼저 끝낸 뒤 tree와 id map을 갱신해 node-map-scene 상태가 한 방향으로 쌓이게 한다.
    VtkViewer& vtkViewer = VtkViewer::Instance();
    vtkViewer.AddActor(newMesh->GetEdgeMeshActor(), true);
    vtkViewer.AddActor(newMesh->GetFaceMeshActor(), true);
    vtkViewer.AddActor(newMesh->GetVolumeMeshActor(), true);
    
    // VTK volume actor는 surface actor와 별도 prop이므로 중복 AddVolume() 방지를 Mesh에 기록한다.
    if (newMesh->GetVolumeRenderActor()) {
        vtkViewer.AddVolume(newMesh->GetVolumeRenderActor(), true);
        newMesh->MarkVolumeRenderAdded();
    }

    // TreeNode id와 Mesh id를 같게 유지한 상태로 Mesh 객체의 유일 소유권을 id map에 저장한다.
    TreeNode* addedNode = m_MeshTree->InsertItem(newMesh->GetId(), newMesh->GetName(), parentNode);
    m_IdToMeshMap[newMesh->GetId()] = std::move(newMesh);

    // shared volume UI가 이미 초기화된 뒤 들어오는 Mesh도 기존 volume 표시 정책을 따른다.
    if (m_HasSharedVolumeDisplaySettings) {
        applyVolumeDisplaySettingsToMesh(m_IdToMeshMap.at(addedNode->GetId()).get(),
            m_SharedVolumeDisplaySettings);
    }

    return m_IdToMeshMap.at(addedNode->GetId()).get();
}

const Mesh* MeshManager::GetMeshById(int32_t id) const {
    if (m_IdToMeshMap.find(id) == m_IdToMeshMap.end()) {
        return nullptr;
    }
    return m_IdToMeshMap.at(id).get();
}

Mesh* MeshManager::GetMeshByIdMutable(int32_t id) {
    if (m_IdToMeshMap.find(id) == m_IdToMeshMap.end()) {
        return nullptr;
    }
    return m_IdToMeshMap.at(id).get();
}

#ifdef DEBUG_BUILD
void MeshManager::PrintMeshTree() {
    Instance().GetMeshTree()->TraverseTree([](const TreeNode* node, void*) {
        for (int i = 0; i < node->GetDepth(); ++i) {
            std::cout << "--";
        }
        std::cout << "[Node]: " << node->GetLabel() << ", [ID]: " << node->GetId();
        std::cout << ", [Parent]: " << (node->GetParent() ? node->GetParent()->GetLabel() : "NULL");
        std::cout << ", [Left Child]: " << (node->GetLeftChild() ? node->GetLeftChild()->GetLabel(): "NULL");
        std::cout << ", [Right Sibling]: " << (node->GetRightSibling() ? node->GetRightSibling()->GetLabel() : "NULL");
        std::cout << ", [Left Sibling]: " << (node->GetLeftSibling() ? node->GetLeftSibling()->GetLabel() : "NULL");
        std::cout << std::endl;
    });
}
#endif

void MeshManager::ShowMesh(int32_t id) {
    TreeNode* node = m_MeshTree->GetTreeNodeByIdMutable(id);
    if (node == nullptr) {
        return;
    }

    MeshManager& meshManager = MeshManager::Instance();

    Instance().GetMeshTree()->TraverseTreeMutable([&](TreeNode* node, void*) {
        Mesh* mesh = meshManager.GetMeshByIdMutable(node->GetId());
        MeshDetail& meshDetail = MeshDetail::Instance();
        if (node->GetIconState() == IconState::HIDDEN ||
            node->GetIconState() == IconState::PARTIAL) {
            if (meshDetail.GetUiEdgeMeshVisibility()) {
                mesh->SetEdgeMeshVisibility(true);
            }
            if (meshDetail.GetUiFaceMeshVisibility()) {
                mesh->SetFaceMeshVisibility(true);
            }
            if (meshDetail.GetUiVolumeMeshVisibility()) {
                mesh->SetVolumeMeshVisibility(true);
            }
            node->SetIconState(IconState::VISIBLE);
        }
    }, node);

    Instance().SetParentIconState(node);
}

void MeshManager::HideMesh(int32_t id) {
    TreeNode* node = m_MeshTree->GetTreeNodeByIdMutable(id);
    if (node == nullptr) {
        return;
    }

    Instance().GetMeshTree()->TraverseTreeMutable([&](TreeNode* node, void*) {
        Mesh* mesh = Instance().GetMeshByIdMutable(node->GetId());
        if (node->GetIconState() == IconState::VISIBLE ||
            node->GetIconState() == IconState::PARTIAL) {
            mesh->SetEdgeMeshVisibility(false);
            mesh->SetFaceMeshVisibility(false);
            mesh->SetVolumeMeshVisibility(false);
            node->SetIconState(IconState::HIDDEN);
        }
    }, node);

    Instance().SetParentIconState(node);
}

void MeshManager::SetParentIconState(TreeNode* node) {
    if (node->GetParent() == nullptr) {
        return;
    }

    IconState iconState = Instance().GetChildrenVisibility(node->GetParent());

    if (iconState == IconState::HIDDEN) {
        node->GetParentMutable()->SetIconState(IconState::HIDDEN);
    }
    else if (iconState == IconState::PARTIAL) {
        node->GetParentMutable()->SetIconState(IconState::PARTIAL);
    }
    else if (iconState == IconState::VISIBLE) {
        node->GetParentMutable()->SetIconState(IconState::VISIBLE);
    }

    if (node->GetParent()->GetParent()) {
        SetParentIconState(node->GetParentMutable());
    }
}

void MeshManager::DeleteMesh(int32_t id) {
    if (id == 0) {
        SPDLOG_ERROR("Cannot delete the root node.");
        return;
    }

    TreeNode* node = m_MeshTree->GetTreeNodeByIdMutable(id);
    if (node == nullptr) {
        assert(false && "Node is null.");
    }

    // MeshUPtr erase가 Mesh 소멸자를 호출하고, 소멸자가 Viewer actor/volume 제거를 담당한다.
    Instance().GetMeshTree()->TraverseTreeMutable([&](TreeNode* node, void*) {
        auto it = m_IdToMeshMap.find(node->GetId());
        if (it != m_IdToMeshMap.end()) {
            m_IdToMeshMap.erase(it);
        }
    }, node);

    m_MeshTree->DeleteItem(id);
}

IconState MeshManager::GetChildrenVisibility(const TreeNode* parentNode) const {
    if (parentNode == nullptr) {
        assert(false && "Parent node is null.");
        return IconState::INVALID;
    }

    int32_t childCount = parentNode->GetChildCount();
    int32_t visibleCount = 0;
    int32_t hiddenCount = 0;

    const TreeNode* childNode = parentNode->GetLeftChild();
    while (childNode) {
        if (childNode->GetIconState() == IconState::VISIBLE) {
            ++visibleCount;
        } else if (childNode->GetIconState() == IconState::HIDDEN) {
            ++hiddenCount;
        }
        childNode = childNode->GetRightSibling();
    }

    if (visibleCount == childCount) {
        return IconState::VISIBLE;
    } else if (hiddenCount == childCount) {
        return IconState::HIDDEN;
    } else {
        return IconState::PARTIAL;
    }
}

void MeshManager::SetDisplayMode(int32_t id, MeshDisplayMode mode) {
    Mesh* mesh = GetMeshByIdMutable(id);
    if (mesh == nullptr) {
        return;
    }
    mesh->SetDisplayMode(mode);
}

void MeshManager::SetAllDisplayMode(MeshDisplayMode mode) {
    for (const auto& idToMesh: m_IdToMeshMap) {
        Mesh* mesh = idToMesh.second.get();
        mesh->SetDisplayMode(mode);
    }
}

// Shared volume setting은 MeshDetail UI snapshot을 보관하고, 기존 Mesh와 이후 InsertMesh()로 들어오는
// volume Mesh에 같은 표시 정책을 적용하기 위한 경로이다.
void MeshManager::SetSharedVolumeDisplaySettings(const VolumeDisplaySettings& settings) {
    m_SharedVolumeDisplaySettings = settings;
    m_HasSharedVolumeDisplaySettings = true;
}

void MeshManager::EnsureSharedVolumeDisplaySettingsFromMesh(const Mesh& mesh) {
    if (m_HasSharedVolumeDisplaySettings) {
        return;
    }
    m_SharedVolumeDisplaySettings = buildVolumeDisplaySettingsFromMesh(mesh);
    
    double rangeMin = 0.0;
    double rangeMax = 1.0;
    // 단일 Mesh의 window/level 대신 현재 scene의 volume scalar range를 기준으로 shared 기본값을 만든다.
    if (GetGlobalVolumeDataRange(rangeMin, rangeMax)) {
        if (rangeMin == rangeMax) {
            rangeMax = rangeMin + 1.0;
        }
        m_SharedVolumeDisplaySettings.window = rangeMax - rangeMin;
        m_SharedVolumeDisplaySettings.level = (rangeMin + rangeMax) * 0.5;
    }
    m_HasSharedVolumeDisplaySettings = true;
    ApplySharedVolumeDisplaySettingsToAllMeshes();
}

void MeshManager::ApplySharedVolumeDisplaySettingsToAllMeshes() {
    if (!m_HasSharedVolumeDisplaySettings) {
        return;
    }
    MeshManager& meshManager = MeshManager::Instance();
    m_MeshTree->TraverseTree([&](const TreeNode* node, void*) {
        Mesh* mesh = meshManager.GetMeshByIdMutable(node->GetId());
        applyVolumeDisplaySettingsToMesh(mesh, m_SharedVolumeDisplaySettings);
    });
}

void MeshManager::applyVolumeDisplaySettingsToMesh(Mesh* mesh, const VolumeDisplaySettings& settings) {
    if (!mesh || !mesh->GetVolumeMeshActor()) {
        return;
    }
    mesh->SetVolumeRenderMode(settings.renderMode);
    mesh->SetVolumeMeshVisibility(settings.volumeVisibility);
    mesh->SetVolumeColorPreset(settings.colorPreset);
    mesh->SetVolumeColorCurve(settings.colorMidpoint, settings.colorSharpness);
    mesh->SetVolumeWindowLevel(settings.window, settings.level);
    mesh->SetVolumeQuality(settings.quality);
    mesh->SetVolumeSampleDistanceIndex(settings.sampleDistanceIndex);
    mesh->SetVolumeRenderOpacityMin(settings.opacityMin);
    mesh->SetVolumeRenderOpacity(settings.opacityMax);
    mesh->SetVolumeMeshColor(settings.meshColor[0], settings.meshColor[1], settings.meshColor[2]);
    mesh->SetVolumeMeshOpacity(settings.meshOpacity);
    mesh->SetVolumeMeshEdgeColor(settings.meshEdgeColor[0], settings.meshEdgeColor[1], settings.meshEdgeColor[2]);
}

bool MeshManager::GetGlobalVolumeDataRange(double& minOut, double& maxOut) const {
    bool hasRange = false;
    double minValue = 0.0;
    double maxValue = 0.0;
    
    m_MeshTree->TraverseTree([&](const TreeNode* node, void*) {
        const Mesh* mesh = GetMeshById(node->GetId());
        if (!mesh || !mesh->GetVolumeMeshActor()) {
            return;
        }
        const double* range = mesh->GetVolumeDataRange();
        if (!range) {
            return;
        }
        if (!hasRange) {
            minValue = range[0];
            maxValue = range[1];
            hasRange = true;
            return;
        }
        minValue = std::min(minValue, range[0]);
        maxValue = std::max(maxValue, range[1]);
    });
    
    if (!hasRange) {
        minOut = 0.0;
        maxOut = 1.0;
        return false;
    }
    minOut = minValue;
    maxOut = maxValue;
    return true;
}

// XSF/POSCAR/CHGCAR structure node는 actor 없는 placeholder Mesh이며, grid Mesh의 parent anchor로 쓰인다.
int32_t MeshManager::RegisterXsfStructure(const std::string& fileName) {
    MeshUPtr newMesh = Mesh::New(fileName.c_str(), nullptr, nullptr, nullptr);
    if (newMesh == nullptr) {
        return -1;
    }
    
    newMesh->SetIsXsfStructure(true);
    
    TreeNode* rootNode = m_MeshTree->GetTreeNodeByIdMutable(0);
    if (rootNode == nullptr) {
        return -1;
    }
    
    int32_t newId = newMesh->GetId();
    TreeNode* addedNode = m_MeshTree->InsertItem(newId, newMesh->GetName(), rootNode);
    m_IdToMeshMap[newId] = std::move(newMesh);
    
    m_XsfStructureIds.push_back(newId);
    
    SPDLOG_INFO("Registered XSF structure '{}' with ID {}", fileName, newId);
    
    return newId;
}

void MeshManager::DeleteXsfStructure(int32_t id) {
    if (id == -1 || id == 0) {
        return;
    }
    
    auto it = m_IdToMeshMap.find(id);
    if (it == m_IdToMeshMap.end()) {
        return;
    }
    
    if (!it->second->IsXsfStructure()) {
        SPDLOG_WARN("Mesh ID {} is not an XSF structure", id);
        return;
    }

    TreeNode* node = m_MeshTree->GetTreeNodeByIdMutable(id);
    if (node) {
        m_MeshTree->TraverseTreeMutable([&](TreeNode* target, void*) {
            auto itMesh = m_IdToMeshMap.find(target->GetId());
            if (itMesh != m_IdToMeshMap.end()) {
                m_IdToMeshMap.erase(itMesh);
            }
        }, node);
    }
    
    m_MeshTree->DeleteItem(id);
    
    auto itId = std::find(m_XsfStructureIds.begin(), m_XsfStructureIds.end(), id);
    if (itId != m_XsfStructureIds.end()) {
        m_XsfStructureIds.erase(itId);
    }
    
    SPDLOG_INFO("Deleted XSF structure with ID {}", id);
}

void MeshManager::DeleteAllXsfStructures() {
    if (m_XsfStructureIds.empty()) {
        return;
    }

    const std::vector<int32_t> ids = m_XsfStructureIds;
    for (int32_t id : ids) {
        DeleteXsfStructure(id);
    }
}
