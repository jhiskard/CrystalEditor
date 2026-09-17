/**
 * @file charge_density_window_controller.cpp
 * @brief Charge Density window application boundary를 legacy renderer/scene infrastructure에 연결한다.
 */
#include "../application/charge_density_window_controller.h"

#include "charge_density_renderer.h"
#include "magnetization_arrow_renderer.h"
#include "slice_png_export_bridge.h"
#include "../../atoms/infrastructure/atom_manager.h"
#include "../../atoms/infrastructure/atoms_scene_runtime.h"
#include "../../atoms/infrastructure/chgcar_parser.h"
#include "../../mesh/application/mesh_ui_actions.h"
#include "../../mesh/application/mesh_manager.h"
#include "../../mesh/domain/lcrs_tree.h"
#include "../../mesh/infrastructure/mesh.h"

#include <algorithm>
#include <limits>
#include <unordered_map>
#include <utility>

namespace data::application {
namespace {

using Parser = atoms::infrastructure::ChgcarParser;
using ParserGridData = atoms::infrastructure::ChgcarParser::ParseResult;
using ParserVolumetricBlock = atoms::infrastructure::ChgcarParser::VolumetricBlock;
using ParserGridCoordinateConvention = atoms::infrastructure::GridCoordinateConvention;

ParserGridCoordinateConvention ToParserConvention(data::domain::GridCoordinateConvention convention) {
    using DomainConvention = data::domain::GridCoordinateConvention;
    switch (convention) {
    case DomainConvention::EndpointPoint:
        return ParserGridCoordinateConvention::EndpointPoint;
    case DomainConvention::CellCentered:
        return ParserGridCoordinateConvention::CellCentered;
    case DomainConvention::PeriodicPoint:
    default:
        return ParserGridCoordinateConvention::PeriodicPoint;
    }
}

data::domain::GridCoordinateConvention ToDomainConvention(
    ParserGridCoordinateConvention convention) {
    using DomainConvention = data::domain::GridCoordinateConvention;
    switch (convention) {
    case ParserGridCoordinateConvention::EndpointPoint:
        return DomainConvention::EndpointPoint;
    case ParserGridCoordinateConvention::CellCentered:
        return DomainConvention::CellCentered;
    case ParserGridCoordinateConvention::PeriodicPoint:
    default:
        return DomainConvention::PeriodicPoint;
    }
}

ChargeDensityGridBlock ToApplicationBlock(const ParserVolumetricBlock& block) {
    ChargeDensityGridBlock result;
    result.label = block.label;
    result.gridShape = block.gridShape;
    result.density = block.density;
    result.minValue = block.minValue;
    result.maxValue = block.maxValue;
    return result;
}

ChargeDensityGridData ToApplicationGridData(const ParserGridData& source) {
    ChargeDensityGridData result;
    result.success = source.success;
    result.errorMessage = source.errorMessage;
    result.gridShape = source.gridShape;
    result.density = source.density;
    result.minValue = source.minValue;
    result.maxValue = source.maxValue;
    result.coordinateConvention = ToDomainConvention(source.coordinateConvention);
    for (int i = 0; i < 3; ++i) {
        result.gridOrigin[i] = source.gridOrigin[i];
        for (int j = 0; j < 3; ++j) {
            result.lattice[i][j] = source.lattice[i][j];
        }
    }
    result.volumetricBlocks.reserve(source.volumetricBlocks.size());
    for (const auto& block : source.volumetricBlocks) {
        result.volumetricBlocks.push_back(ToApplicationBlock(block));
    }
    return result;
}

ParserVolumetricBlock ToParserBlock(const ChargeDensityGridBlock& block) {
    ParserVolumetricBlock result;
    result.label = block.label;
    result.gridShape = block.gridShape;
    result.density = block.density;
    result.minValue = block.minValue;
    result.maxValue = block.maxValue;
    return result;
}

ParserGridData ToParserGridData(const ChargeDensityGridData& source) {
    ParserGridData result;
    result.success = source.success;
    result.errorMessage = source.errorMessage;
    result.gridShape = source.gridShape;
    result.density = source.density;
    result.minValue = source.minValue;
    result.maxValue = source.maxValue;
    result.coordinateConvention = ToParserConvention(source.coordinateConvention);
    for (int i = 0; i < 3; ++i) {
        result.gridOrigin[i] = source.gridOrigin[i];
        for (int j = 0; j < 3; ++j) {
            result.lattice[i][j] = source.lattice[i][j];
        }
    }
    result.volumetricBlocks.reserve(source.volumetricBlocks.size());
    for (const auto& block : source.volumetricBlocks) {
        result.volumetricBlocks.push_back(ToParserBlock(block));
    }
    return result;
}

atoms::infrastructure::VTKRenderer* ResolveRenderer(AtomsSceneRuntime* atomsSceneRuntime) {
    AtomsSceneRuntime& owner = atomsSceneRuntime != nullptr
        ? *atomsSceneRuntime
        : AtomsSceneRuntime::Instance();
    return owner.vtkRenderer();
}

class ChargeDensityRenderSessionAdapter final : public ChargeDensityRenderSession {
public:
    explicit ChargeDensityRenderSessionAdapter(AtomsSceneRuntime* atomsSceneRuntime)
        : m_renderer(ResolveRenderer(atomsSceneRuntime)) {
    }

    bool loadFromFile(const std::string& filePath) override {
        return m_renderer.loadFromFile(filePath);
    }

    bool loadFromGridData(const ChargeDensityGridData& data) override {
        return m_renderer.loadFromParseResult(ToParserGridData(data));
    }

    void clear() override {
        m_renderer.clear();
    }

    void setIsosurfaceValue(float value) override {
        m_renderer.setIsosurfaceValue(value);
    }

    void setIsosurfaceColor(float r, float g, float b, float alpha) override {
        m_renderer.setIsosurfaceColor(r, g, b, alpha);
    }

    void setIsosurfaceVisible(bool visible) override {
        m_renderer.setIsosurfaceVisible(visible);
    }

    void addIsosurface(float value, float r, float g, float b, float alpha) override {
        m_renderer.addIsosurface(value, r, g, b, alpha);
    }

    void setIsosurfaceColorForValue(float value, float r, float g, float b, float alpha) override {
        m_renderer.setIsosurfaceColorForValue(value, r, g, b, alpha);
    }

    void clearIsosurfaces() override {
        m_renderer.clearIsosurfaces();
    }

    void setSlicePlane(ChargeDensitySlicePlane plane) override {
        m_renderer.setSlicePlane(
            static_cast<data::infrastructure::ChargeDensityRenderer::SlicePlane>(plane));
    }

    void setSlicePosition(float position) override {
        m_renderer.setSlicePosition(position);
    }

    void setSliceMillerIndices(int h, int k, int l) override {
        m_renderer.setSliceMillerIndices(h, k, l);
    }

    void setSliceVisible(bool visible) override {
        m_renderer.setSliceVisible(visible);
    }

    bool isSliceVisible() const override {
        return m_renderer.isSliceVisible();
    }

    bool getSliceValues(
        std::vector<float>& values,
        int& width,
        int& height,
        int millerMaxResolution) const override {
        return m_renderer.getSliceValues(values, width, height, millerMaxResolution);
    }

    bool captureRenderedSliceImage(
        std::vector<uint8_t>& pixels,
        int& width,
        int& height) override {
        return m_renderer.captureRenderedSliceImage(pixels, width, height);
    }

    void setColorMap(common::ColorMapPreset colorMap) override {
        m_renderer.setColorMap(colorMap);
    }

    void setValueRange(float minValue, float maxValue) override {
        m_renderer.setValueRange(minValue, maxValue);
    }

    void setColorCurve(float midpoint, float sharpness) override {
        m_renderer.setColorCurve(midpoint, sharpness);
    }

    bool hasData() const override {
        return m_renderer.hasData();
    }

    std::array<int, 3> getGridShape() const override {
        return m_renderer.getGridShape();
    }

    float getMinValue() const override {
        return m_renderer.getMinValue();
    }

    float getMaxValue() const override {
        return m_renderer.getMaxValue();
    }

private:
    data::infrastructure::ChargeDensityRenderer m_renderer;
};

data::infrastructure::MagnetizationArrowSample ToInfrastructureArrowSample(
    const MagnetizationArrowSample& sample) {
    data::infrastructure::MagnetizationArrowSample converted;
    converted.start = sample.start;
    converted.vector = sample.vector;
    converted.magnitude = sample.magnitude;
    converted.atomId = sample.atomId;
    converted.element = sample.element;
    converted.label = sample.label;
    converted.visible = sample.visible;
    converted.isSurrounding = sample.isSurrounding;
    converted.originalAtomId = sample.originalAtomId;
    return converted;
}

class MagnetizationArrowRenderSessionAdapter final : public MagnetizationArrowRenderSession {
public:
    void setSamples(std::vector<MagnetizationArrowSample> samples) override {
        std::vector<data::infrastructure::MagnetizationArrowSample> converted;
        converted.reserve(samples.size());
        for (const auto& sample : samples) {
            converted.push_back(ToInfrastructureArrowSample(sample));
        }
        m_renderer.setSamples(std::move(converted));
    }

    void setVisible(bool visible) override {
        m_renderer.setVisible(visible);
    }

    void setArrowScaleFactor(float value) override {
        m_renderer.setArrowScaleFactor(value);
    }

    void setArrowLengthScale(float value) override {
        m_renderer.setArrowLengthScale(value);
    }

    void setHeadScaleFactor(float value) override {
        m_renderer.setHeadScaleFactor(value);
    }

    void setHeadRadiusFactor(float value) override {
        m_renderer.setHeadRadiusFactor(value);
    }

    void setHeadHeightFactor(float value) override {
        m_renderer.setHeadHeightFactor(value);
    }

    void setColor(float r, float g, float b) override {
        m_renderer.setColor(r, g, b);
    }

    void rebuild() override {
        m_renderer.rebuild();
    }

    void clear() override {
        m_renderer.clear();
    }

private:
    data::infrastructure::MagnetizationArrowRenderer m_renderer;
};

void CollectGridMeshesFromStructure(
    MeshManager& meshManager,
    int32_t structureId,
    std::vector<ChargeDensityGridMeshEntry>& entries) {
    if (structureId < 0) {
        return;
    }

    const TreeNode* structureNode = meshManager.GetMeshTree()->GetTreeNodeById(structureId);
    if (structureNode == nullptr) {
        return;
    }

    const TreeNode* child = structureNode->GetLeftChild();
    while (child != nullptr) {
        const Mesh* mesh = meshManager.GetMeshById(child->GetId());
        if (mesh != nullptr && !mesh->IsXsfStructure() && mesh->GetVolumeMeshActor() != nullptr) {
            ChargeDensityGridMeshEntry entry;
            entry.id = child->GetId();
            entry.name = mesh->GetName();
            entry.visible = mesh->GetVolumeMeshVisibility();
            entries.push_back(std::move(entry));
        }
        child = child->GetRightSibling();
    }
}

} // namespace

std::unique_ptr<ChargeDensityRenderSession>
ChargeDensityWindowController::CreateRenderSession(AtomsSceneRuntime* atomsSceneRuntime) {
    return std::make_unique<ChargeDensityRenderSessionAdapter>(atomsSceneRuntime);
}

std::unique_ptr<MagnetizationArrowRenderSession>
ChargeDensityWindowController::CreateMagnetizationArrowSession() {
    return std::make_unique<MagnetizationArrowRenderSessionAdapter>();
}

ChargeDensityGridData ChargeDensityWindowController::ParseChargeDensityFile(
    const std::string& filePath) {
    return ToApplicationGridData(Parser::parse(filePath));
}

ChargeDensityGridData ChargeDensityWindowController::BuildGridData(
    const data::domain::GridDataEntry& entry) {
    ChargeDensityGridData result;
    const int nx = entry.dims[0];
    const int ny = entry.dims[1];
    const int nz = entry.dims[2];
    if (nx <= 0 || ny <= 0 || nz <= 0) {
        result.errorMessage = "Invalid grid dimensions";
        return result;
    }

    const size_t total = static_cast<size_t>(nx) *
                         static_cast<size_t>(ny) *
                         static_cast<size_t>(nz);
    if (entry.values.size() < total) {
        result.errorMessage = "Grid values size mismatch";
        return result;
    }

    result.success = true;
    result.gridShape = {nx, ny, nz};
    result.coordinateConvention = entry.coordinateConvention;
    for (int i = 0; i < 3; ++i) {
        result.gridOrigin[i] = entry.origin[i];
        for (int j = 0; j < 3; ++j) {
            result.lattice[i][j] = entry.vectors[i][j];
        }
    }

    result.density.resize(total);
    float minValue = std::numeric_limits<float>::max();
    float maxValue = std::numeric_limits<float>::lowest();
    for (int ix = 0; ix < nx; ++ix) {
        for (int iy = 0; iy < ny; ++iy) {
            for (int iz = 0; iz < nz; ++iz) {
                const size_t xsfIdx = static_cast<size_t>(ix)
                    + static_cast<size_t>(iy) * static_cast<size_t>(nx)
                    + static_cast<size_t>(iz) * static_cast<size_t>(nx) * static_cast<size_t>(ny);
                const size_t internalIdx = static_cast<size_t>(iz)
                    + static_cast<size_t>(iy) * static_cast<size_t>(nz)
                    + static_cast<size_t>(ix) * static_cast<size_t>(ny) * static_cast<size_t>(nz);

                const float value = entry.values[xsfIdx];
                result.density[internalIdx] = value;
                minValue = std::min(minValue, value);
                maxValue = std::max(maxValue, value);
            }
        }
    }
    result.minValue = minValue;
    result.maxValue = maxValue;
    return result;
}

void ChargeDensityWindowController::DownloadSlicePng(
    const uint8_t* pixels,
    int width,
    int height,
    const std::string& filename) {
    ::data::infrastructure::DownloadSlicePng(
        pixels,
        width,
        height,
        filename.c_str(),
        static_cast<int>(filename.size()));
}

int32_t ChargeDensityWindowController::GetCurrentStructureId(
    AtomsSceneRuntime* atomsSceneRuntime) {
    return atomsSceneRuntime != nullptr ? atomsSceneRuntime->GetCurrentStructureId() : -1;
}

int32_t ChargeDensityWindowController::GetChargeDensityStructureId(
    AtomsSceneRuntime* atomsSceneRuntime) {
    return atomsSceneRuntime != nullptr ? atomsSceneRuntime->GetChargeDensityStructureId() : -1;
}

void ChargeDensityWindowController::SetChargeDensityStructureIdToCurrent(
    AtomsSceneRuntime* atomsSceneRuntime) {
    if (atomsSceneRuntime == nullptr) {
        return;
    }
    atomsSceneRuntime->SetChargeDensityStructureId(atomsSceneRuntime->GetCurrentStructureId());
}

bool ChargeDensityWindowController::IsStructureVisible(
    AtomsSceneRuntime* atomsSceneRuntime,
    int32_t structureId) {
    return atomsSceneRuntime != nullptr && atomsSceneRuntime->IsStructureVisible(structureId);
}

bool ChargeDensityWindowController::IsAtomVisible(
    AtomsSceneRuntime* atomsSceneRuntime,
    uint32_t atomId) {
    return atomsSceneRuntime != nullptr && atomsSceneRuntime->IsAtomVisibleById(atomId);
}

bool ChargeDensityWindowController::IsAtomGroupVisible(
    AtomsSceneRuntime* atomsSceneRuntime,
    const std::string& symbol) {
    return atomsSceneRuntime != nullptr && atomsSceneRuntime->IsAtomGroupVisible(symbol);
}

std::string ChargeDensityWindowController::GetLoadedFileName(
    AtomsSceneRuntime* atomsSceneRuntime) {
    return atomsSceneRuntime != nullptr ? atomsSceneRuntime->GetLoadedFileName() : std::string();
}

std::string ChargeDensityWindowController::GetStructureName(
    AtomsSceneRuntime* atomsSceneRuntime,
    int32_t structureId) {
    if (atomsSceneRuntime == nullptr) {
        return {};
    }
    for (const auto& entry : atomsSceneRuntime->GetStructures()) {
        if (entry.id == structureId) {
            return entry.name;
        }
    }
    return {};
}

std::vector<ChargeDensityGridMeshEntry>
ChargeDensityWindowController::CollectGridMeshes(AtomsSceneRuntime* atomsSceneRuntime) {
    std::vector<ChargeDensityGridMeshEntry> entries;
    if (atomsSceneRuntime == nullptr) {
        return entries;
    }

    MeshManager& meshManager = MeshManager::Instance();
    const int32_t structureId = atomsSceneRuntime->GetCurrentStructureId();
    CollectGridMeshesFromStructure(meshManager, structureId, entries);
    if (!entries.empty()) {
        return entries;
    }

    std::vector<int32_t> structureIds;
    meshManager.GetMeshTree()->TraverseTree([&](const TreeNode* node, void*) {
        if (node == nullptr) {
            return;
        }
        const int32_t id = node->GetId();
        if (id <= 0) {
            return;
        }
        const Mesh* mesh = meshManager.GetMeshById(id);
        if (mesh != nullptr && mesh->IsXsfStructure()) {
            structureIds.push_back(id);
        }
    });

    for (const int32_t id : structureIds) {
        if (id == structureId) {
            continue;
        }
        CollectGridMeshesFromStructure(meshManager, id, entries);
        if (!entries.empty()) {
            break;
        }
    }
    return entries;
}

void ChargeDensityWindowController::SetGridMeshVisible(int32_t meshId, bool visible) {
    if (visible) {
        mesh::application::MeshUiActions::SetUiVolumeMeshVisibility(true);
        mesh::application::MeshUiActions::ShowMesh(meshId);
    } else {
        mesh::application::MeshUiActions::HideMesh(meshId);
    }
}

common::ColorMapPreset ChargeDensityWindowController::GetGridMeshColorMapPreset(int32_t meshId) {
    const Mesh* mesh = MeshManager::Instance().GetMeshById(meshId);
    if (mesh == nullptr || mesh->GetVolumeMeshActor() == nullptr) {
        return common::ColorMapPreset::Rainbow;
    }
    return mesh->GetVolumeColorPreset();
}

std::vector<ChargeDensityAtomSampleSource>
ChargeDensityWindowController::GetMagnetizationAtomSources(
    AtomsSceneRuntime* atomsSceneRuntime) {
    std::vector<ChargeDensityAtomSampleSource> sources;
    if (atomsSceneRuntime == nullptr) {
        return sources;
    }

    int32_t structureId = atomsSceneRuntime->GetChargeDensityStructureId();
    if (structureId < 0) {
        structureId = atomsSceneRuntime->GetCurrentStructureId();
    }
    if (structureId < 0 || !atomsSceneRuntime->IsStructureVisible(structureId)) {
        return sources;
    }

    std::unordered_map<uint32_t, size_t> originalSerialByAtomId;
    originalSerialByAtomId.reserve(atoms::domain::createdAtoms.size());
    for (size_t atomIndex = 0; atomIndex < atoms::domain::createdAtoms.size(); ++atomIndex) {
        const auto& atom = atoms::domain::createdAtoms[atomIndex];
        if (atom.id != 0 && atom.structureId == structureId) {
            originalSerialByAtomId[atom.id] = atomIndex + 1;
        }
    }

    auto appendAtom = [&](const atoms::domain::AtomInfo& atom) {
        if (atom.id == 0 || atom.structureId != structureId) {
            return;
        }
        if (!atomsSceneRuntime->IsAtomVisibleById(atom.id)) {
            return;
        }
        if (!atomsSceneRuntime->IsAtomGroupVisible(atom.symbol)) {
            return;
        }

        ChargeDensityAtomSampleSource source;
        source.id = atom.id;
        source.originalAtomId = atom.atomType == atoms::domain::AtomType::SURROUNDING
            ? atom.originalAtomId
            : atom.id;
        source.symbol = atom.symbol;
        source.position = {atom.position[0], atom.position[1], atom.position[2]};
        source.isSurrounding = atom.atomType == atoms::domain::AtomType::SURROUNDING;
        auto serialIt = originalSerialByAtomId.find(source.originalAtomId);
        if (serialIt != originalSerialByAtomId.end()) {
            source.originalSerial = serialIt->second;
        }
        sources.push_back(std::move(source));
    };

    sources.reserve(atoms::domain::createdAtoms.size() + atoms::domain::surroundingAtoms.size());
    for (const auto& atom : atoms::domain::createdAtoms) {
        appendAtom(atom);
    }
    for (const auto& atom : atoms::domain::surroundingAtoms) {
        appendAtom(atom);
    }
    return sources;
}

} // namespace data::application
