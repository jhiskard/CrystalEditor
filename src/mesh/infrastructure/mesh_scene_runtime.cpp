#include "mesh/infrastructure/mesh_scene_runtime.h"

#include "mesh/application/mesh_manager.h"
#include "viewer/infrastructure/vtk_viewer_runtime_adapter.h"

#include <utility>

namespace mesh::infrastructure {

Mesh* InsertMesh(const char* name,
    vtkSmartPointer<vtkDataSet> edgeDataSet,
    vtkSmartPointer<vtkDataSet> faceDataSet,
    vtkSmartPointer<vtkDataSet> volumeDataSet,
    int32_t parentId) {
    MeshUPtr newMesh = Mesh::New(name, edgeDataSet, faceDataSet, volumeDataSet);
    if (newMesh == nullptr) {
        return nullptr;
    }

    VtkViewer& vtkViewer = VtkViewer::Instance();
    vtkViewer.AddActor(newMesh->GetEdgeMeshActor(), true);
    vtkViewer.AddActor(newMesh->GetFaceMeshActor(), true);
    vtkViewer.AddActor(newMesh->GetVolumeMeshActor(), true);

    if (newMesh->GetVolumeRenderActor()) {
        vtkViewer.AddVolume(newMesh->GetVolumeRenderActor(), true);
        newMesh->MarkVolumeRenderAdded();
    }

    return MeshManager::Instance().RegisterMesh(std::move(newMesh), parentId);
}

}  // namespace mesh::infrastructure
