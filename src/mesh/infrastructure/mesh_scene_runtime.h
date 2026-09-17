#pragma once

#include "mesh/infrastructure/mesh.h"

#include <cstdint>

#include <vtkSmartPointer.h>

namespace mesh::infrastructure {

Mesh* InsertMesh(const char* name,
    vtkSmartPointer<vtkDataSet> edgeDataSet = nullptr,
    vtkSmartPointer<vtkDataSet> faceDataSet = nullptr,
    vtkSmartPointer<vtkDataSet> volumeDataSet = nullptr,
    int32_t parentId = 0);

}  // namespace mesh::infrastructure
