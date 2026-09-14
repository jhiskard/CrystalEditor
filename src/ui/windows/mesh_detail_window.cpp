/**
 * @file mesh_detail.cpp
 * @brief MeshDetail singleton의 선택 Mesh 속성 table과 volume rendering control UI를 구현한다.
 *
 * @details App frame loop에서 선택 Mesh id를 받아 edge/face/volume 표시 속성을 ImGui table로
 * 렌더링한다. 일반 Mesh Detail 창은 MeshManager shared volume setting과 동기화하고,
 * RenderVolumeControls() 경로는 ChargeDensity/Slice UI에서 특정 grid Mesh 하나를 조작한다.
 * 헤더에는 API와 상태 계약을 기록하고, 이 파일에는 anonymous namespace helper와 구현상 순서가
 * 중요한 UI apply 흐름만 별도로 설명한다.
 */
#include "ui/windows/mesh_detail_window.h"
#include "ui/app_shell/app_runtime.h"
#include "ui/fonts/font_manager.h"
#include "mesh/application/mesh_manager.h"

// ImGui
#include <imgui.h>

// Standard library
#include <algorithm>
#include <cmath>
#include <functional>

// VTK
#include <vtkActor.h>


// Deferred apply flags are static because MeshDetail is a singleton UI surface and the row helpers
// share one pending-edit state across the selected Mesh detail table.
bool MeshDetail::s_HasEdgeMeshColorChanged = false;
bool MeshDetail::s_HasEdgeMeshOpacityChanged = false;
bool MeshDetail::s_HasFaceMeshColorChanged = false;
bool MeshDetail::s_HasFaceMeshOpacityChanged = false;
bool MeshDetail::s_HasFaceMeshEdgeColorChanged = false;
bool MeshDetail::s_HasVolumeMeshColorChanged = false;
bool MeshDetail::s_HasVolumeMeshOpacityChanged = false;
bool MeshDetail::s_HasVolumeMeshEdgeColorChanged = false;

bool MeshDetail::s_HasVolumeRenderOpacityMinChanged = false;
bool MeshDetail::s_HasVolumeRenderOpacityMaxChanged = false;
bool MeshDetail::s_HasVolumeWindowLevelChanged = false;
bool MeshDetail::s_HasVolumeColorCurveChanged = false;
bool MeshDetail::s_HasVolumeSampleDistanceChanged = false;

namespace {
/**
 * @brief Mesh tree에서 VTK volume surface actor를 가진 Mesh만 순회한다.
 */
void forEachVolumeMesh(const std::function<void(Mesh*)>& func) {
    MeshManager& meshManager = MeshManager::Instance();
    meshManager.GetMeshTree()->TraverseTree([&](const TreeNode* node, void*) {
        Mesh* mesh = meshManager.GetMeshByIdMutable(node->GetId());
        if (!mesh || !mesh->GetVolumeMeshActor()) {
            return;
        }
        func(mesh);
    });
}

/**
 * @brief Apply/Reset 계열 volume action button 크기를 현재 UI scale에 맞추어 계산한다.
 */
ImVec2 calcVolumeActionButtonSize(const char* label) {
    const ImGuiStyle& style = ImGui::GetStyle();
    const float extraPadding = 8.0f * App::UiScale();
    const float width = ImGui::CalcTextSize(label).x + style.FramePadding.x * 2.0f + extraPadding;
    const float height = std::max(ImGui::GetFrameHeight(), App::TextBaseHeight() * 1.05f);
    return ImVec2(width, height);
}

/**
 * @brief volume action row에서 Apply/Reset 중 더 넓은 button 폭을 반환한다.
 */
float calcVolumeActionButtonWidth() {
    return std::max(calcVolumeActionButtonSize("Apply").x, calcVolumeActionButtonSize("Reset").x);
}

/**
 * @brief volume action row button 높이를 현재 font scale 기준으로 반환한다.
 */
float calcVolumeActionButtonHeight() {
    return std::max(ImGui::GetFrameHeight(), App::TextBaseHeight() * 1.05f);
}

/**
 * @brief compact table row 안에서 action button이 지나치게 눌려 보이지 않도록 padding을 계산한다.
 */
ImVec2 calcVolumeActionButtonPadding() {
    const ImGuiStyle& style = ImGui::GetStyle();
    return ImVec2(style.FramePadding.x, std::max(style.FramePadding.y, style.FramePadding.y * App::UiScale()));
}

/**
 * @brief scalar 값을 현재 volume range 기준 percent 값으로 변환한다.
 */
float volumeValueToPercent(double value, double rangeMin, double rangeMax) {
    const double span = rangeMax - rangeMin;
    if (span <= 0.0) {
        return 0.0f;
    }
    return static_cast<float>((value - rangeMin) / span * 100.0);
}

/**
 * @brief window 폭을 현재 volume range 기준 percent 값으로 변환한다.
 */
float volumeWindowToPercent(double window, double rangeMin, double rangeMax) {
    const double span = rangeMax - rangeMin;
    if (span <= 0.0) {
        return 100.0f;
    }
    return static_cast<float>(window / span * 100.0);
}

/**
 * @brief percent slider 값을 scalar 값으로 되돌린다.
 */
float volumePercentToValue(float percent, double rangeMin, double rangeMax) {
    const double span = rangeMax - rangeMin;
    return static_cast<float>(rangeMin + span * static_cast<double>(percent) / 100.0);
}

/**
 * @brief percent slider 값을 window 폭으로 되돌린다.
 */
float volumePercentToWindow(float percent, double rangeMin, double rangeMax) {
    const double span = rangeMax - rangeMin;
    return static_cast<float>(span * static_cast<double>(percent) / 100.0);
}
}  // namespace

MeshDetail::MeshDetail() {
}

MeshDetail::~MeshDetail() {
}

void MeshDetail::Render(int32_t meshId, bool* openWindow) {
    if (meshId == -1) {
        return;
    }

    ImGui::Begin(ICON_FA6_FOLDER_OPEN"  Mesh Detail", openWindow);

    MeshManager& meshManager = MeshManager::Instance();
    const Mesh* mesh = meshManager.GetMeshById(meshId);
    if (mesh == nullptr) {
        ImGui::End();
        return;
    }
    m_VolumeUseSharedSettings = true;

    // 일반 Mesh Detail 창은 선택 Mesh 하나가 아니라 모든 volume Mesh에 적용되는 shared setting을 기본값으로 쓴다.
    if (mesh->GetVolumeMeshActor()) {
        if (!meshManager.HasSharedVolumeDisplaySettings()) {
            meshManager.EnsureSharedVolumeDisplaySettingsFromMesh(*mesh);
        }
        syncSharedVolumeUiFromSettings(meshManager.GetSharedVolumeDisplaySettings());
    }

    const int32_t tableColumeCount = 2;

    ImGuiTableFlags tableFlags = 
        ImGuiTableFlags_Resizable | 
        ImGuiTableFlags_PadOuterX | 
        ImGuiTableFlags_Borders | 
        ImGuiTableFlags_RowBg;

    // Basic information is read-only and anchors the selected Mesh identity for the edit sections below.
    bool openBasic = ImGui::CollapsingHeader("Basic Infomation", ImGuiTreeNodeFlags_DefaultOpen);
    if (openBasic && ImGui::BeginTable("Basic Infomation", tableColumeCount, tableFlags)) {
        ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthFixed, App::TextBaseWidth() * 10.0f);
        ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthStretch, App::TextBaseWidth() * 15.0f);

        renderTableRow("Id", mesh->GetId());
        renderTableRow("Name", mesh->GetName());

        ImGui::EndTable();
    }

    // Edge controls are shown only when Mesh::New() created an edge actor.
    if (mesh->GetEdgeMeshActor()) {
        bool openDisplay = ImGui::CollapsingHeader("Edge Mesh Display", ImGuiTreeNodeFlags_None);
        if (openDisplay && ImGui::BeginTable("EdgeMeshDisplay", tableColumeCount, tableFlags)) {
            ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthFixed, App::TextBaseWidth() * 10.0f);
            ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthStretch, App::TextBaseWidth() * 20.0f);

            renderTableRowEdgeMeshVisibility(mesh->GetId(), mesh->GetEdgeMeshVisibility());
            renderTableRowEdgeMeshColor(mesh->GetId(), mesh->GetEdgeMeshColor());
            renderTableRowEdgeMeshOpacity(mesh->GetId(), mesh->GetEdgeMeshOpacity());

            ImGui::EndTable();
        }
    }

    // Face controls are independent from edge controls because face actor color/opacity/edge color are separate VTK properties.
    if (mesh->GetFaceMeshActor()) {
        bool openDisplay = ImGui::CollapsingHeader("Face Mesh Display", ImGuiTreeNodeFlags_None);
        if (openDisplay && ImGui::BeginTable("FaceMeshDisplay", tableColumeCount, tableFlags)) {
            ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthFixed, App::TextBaseWidth() * 10.0f);
            ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthStretch, App::TextBaseWidth() * 20.0f);

            renderTableRowFaceMeshVisibility(mesh->GetId(), mesh->GetFaceMeshVisibility());
            renderTableRowFaceMeshColor(mesh->GetId(), mesh->GetFaceMeshColor());
            renderTableRowFaceMeshOpacity(mesh->GetId(), mesh->GetFaceMeshOpacity());
            renderTableRowFaceMeshEdgeColor(mesh->GetId(), mesh->GetFaceMeshEdgeColor());

            ImGui::EndTable();
        }
    }

    // Volume controls bridge surface actor settings and true VTK volume rendering settings.
    if (mesh->GetVolumeMeshActor()) {
        bool openDisplay = ImGui::CollapsingHeader("Volume Mesh Display", ImGuiTreeNodeFlags_DefaultOpen);
        if (openDisplay && ImGui::BeginTable("VolumeMeshDisplay", tableColumeCount, tableFlags)) {
            ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthFixed, App::TextBaseWidth() * 10.0f);
            ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthStretch, App::TextBaseWidth() * 20.0f);

            renderTableRowVolumeRenderMode(mesh->GetId(), mesh->IsVolumeRenderingAvailable());
            renderTableRowVolumeMeshVisibility(mesh->GetId(), mesh->GetVolumeMeshVisibility(), false);
            renderTableRowVolumeDirectApply();
            renderTableRowVolumeColorPreset(mesh->GetId(), mesh->IsVolumeRenderingAvailable());
            renderTableRowVolumeColorCurve(mesh->GetId());
            renderTableRowVolumeWindowLevel(mesh->GetId());
            renderTableRowVolumeQuality(mesh->GetId());
            
            // Surface mode edits actor color/opacity; volume mode edits sampling and transfer-function opacity.
            if (m_UiVolumeRenderMode == static_cast<int>(Mesh::VolumeRenderMode::Volume)) {
                renderTableRowVolumeSampleDistance(mesh->GetId());
                renderTableRowVolumeRenderOpacityMin(mesh->GetId(), mesh->GetVolumeRenderOpacityMin());
                renderTableRowVolumeRenderOpacity(mesh->GetId(), mesh->GetVolumeRenderOpacity());
            } else {
                renderTableRowVolumeMeshColor(mesh->GetId(), mesh->GetVolumeMeshColor());
                renderTableRowVolumeMeshOpacity(mesh->GetId(), mesh->GetVolumeMeshOpacity());
                renderTableRowVolumeMeshEdgeColor(mesh->GetId(), mesh->GetVolumeMeshEdgeColor());
            }

            ImGui::EndTable();
        }
    }
       
    ImGui::End();
}

void MeshDetail::RenderVolumeControls(int32_t meshId, const char* tableId, bool showRenderMode) {
    if (meshId == -1) {
        ImGui::TextDisabled("No mesh selected");
        return;
    }

    MeshManager& meshManager = MeshManager::Instance();
    const Mesh* mesh = meshManager.GetMeshById(meshId);
    if (mesh == nullptr || !mesh->GetVolumeMeshActor()) {
        ImGui::TextDisabled("No volume mesh available");
        return;
    }

    m_VolumeUseSharedSettings = false;
    // ChargeDensity/Slice viewer에서 대상 grid Mesh가 바뀌면 이전 Mesh의 미적용 edit flag가 새 Mesh에
    // 새어 들어가지 않도록 volume 관련 deferred state를 초기화한다.
    if (m_LastVolumeControlMeshId != meshId) {
        m_LastVolumeControlMeshId = meshId;
        s_HasVolumeMeshColorChanged = false;
        s_HasVolumeMeshOpacityChanged = false;
        s_HasVolumeMeshEdgeColorChanged = false;
        s_HasVolumeColorCurveChanged = false;
        s_HasVolumeWindowLevelChanged = false;
        s_HasVolumeSampleDistanceChanged = false;
        s_HasVolumeRenderOpacityMinChanged = false;
        s_HasVolumeRenderOpacityMaxChanged = false;
        m_UiVolumeWindowLevelDirectInputTarget = 0;
        m_UiVolumeWindowLevelDirectInputFocus = false;
    }
    syncVolumeUiFromMesh(*mesh);

    const int32_t tableColumeCount = 2;
    ImGuiTableFlags tableFlags =
        ImGuiTableFlags_Resizable |
        ImGuiTableFlags_PadOuterX |
        ImGuiTableFlags_Borders |
        ImGuiTableFlags_RowBg;

    ImGui::PushID(meshId);
    const char* tableName = (tableId && tableId[0] != '\0') ? tableId : "XsfGridVolumeDisplay";
    if (ImGui::BeginTable(tableName, tableColumeCount, tableFlags)) {
        ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthFixed, App::TextBaseWidth() * 10.0f);
        ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthStretch, App::TextBaseWidth() * 20.0f);

        if (showRenderMode) {
            renderTableRowVolumeRenderMode(mesh->GetId(), mesh->IsVolumeRenderingAvailable());
        }
        renderTableRowVolumeMeshVisibility(mesh->GetId(), mesh->GetVolumeMeshVisibility(), true);
        renderTableRowVolumeDirectApply();
        renderTableRowVolumeColorPreset(mesh->GetId(), mesh->IsVolumeRenderingAvailable());
        renderTableRowVolumeColorCurve(mesh->GetId());
        renderTableRowVolumeWindowLevel(mesh->GetId());
        renderTableRowVolumeQuality(mesh->GetId());

        if (m_UiVolumeRenderMode == static_cast<int>(Mesh::VolumeRenderMode::Volume)) {
            renderTableRowVolumeSampleDistance(mesh->GetId());
            renderTableRowVolumeRenderOpacityMin(mesh->GetId(), mesh->GetVolumeRenderOpacityMin());
            renderTableRowVolumeRenderOpacity(mesh->GetId(), mesh->GetVolumeRenderOpacity());
        } else {
            renderTableRowVolumeMeshColor(mesh->GetId(), mesh->GetVolumeMeshColor());
            renderTableRowVolumeMeshOpacity(mesh->GetId(), mesh->GetVolumeMeshOpacity());
            renderTableRowVolumeMeshEdgeColor(mesh->GetId(), mesh->GetVolumeMeshEdgeColor());
        }

        ImGui::EndTable();
    }
    ImGui::PopID();
}

void MeshDetail::forEachTargetVolumeMesh(int32_t meshId, const std::function<void(Mesh*)>& func) {
    // Mesh Detail 창은 shared mode로 모든 volume Mesh를 편집하고, embedded control은 단일 Mesh만 편집한다.
    if (m_VolumeUseSharedSettings) {
        forEachVolumeMesh(func);
        return;
    }
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (!mesh || !mesh->GetVolumeMeshActor()) {
        return;
    }
    func(mesh);
}

void MeshDetail::syncVolumeUiFromMesh(const Mesh& mesh) {
    m_UiVolumeRenderMode = (mesh.GetVolumeRenderMode() == Mesh::VolumeRenderMode::Volume) ? 1 : 0;
    m_UiVolumeMeshVisibility = mesh.GetVolumeMeshVisibility();
    m_UiVolumeColorPreset = static_cast<int>(mesh.GetVolumeColorPreset());

    // Deferred apply 모드에서 사용자가 편집 중인 값은 Mesh 상태 동기화로 덮어쓰지 않는다.
    if (!s_HasVolumeColorCurveChanged) {
        m_UiVolumeColorMidpoint = static_cast<float>(mesh.GetVolumeColorMidpoint());
        m_UiVolumeColorSharpness = static_cast<float>(mesh.GetVolumeColorSharpness());
    }

    if (!s_HasVolumeWindowLevelChanged) {
        double rangeMin = 0.0;
        double rangeMax = 1.0;
        const double* range = mesh.GetVolumeDataRange();
        if (range) {
            rangeMin = range[0];
            rangeMax = range[1];
        }
        if (rangeMin == rangeMax) {
            rangeMax = rangeMin + 1.0;
        }
        double windowMax = rangeMax - rangeMin;
        double windowValue = mesh.GetVolumeWindow();
        if (windowValue < 0.0) windowValue = 0.0;
        else if (windowValue > windowMax) windowValue = windowMax;

        double levelValue = mesh.GetVolumeLevel();
        if (levelValue < rangeMin) levelValue = rangeMin;
        else if (levelValue > rangeMax) levelValue = rangeMax;

        m_UiVolumeWindow = static_cast<float>(windowValue);
        m_UiVolumeLevel = static_cast<float>(levelValue);
    }

    if (!s_HasVolumeRenderOpacityMinChanged) {
        m_UiVolumeRenderOpacityMin = static_cast<float>(mesh.GetVolumeRenderOpacityMin());
    }
    if (!s_HasVolumeRenderOpacityMaxChanged) {
        m_UiVolumeRenderOpacity = static_cast<float>(mesh.GetVolumeRenderOpacity());
    }
    if (!s_HasVolumeSampleDistanceChanged) {
        m_UiVolumeSampleDistanceIndex = mesh.GetVolumeSampleDistanceIndex();
    }

    m_UiVolumeQuality = static_cast<int>(mesh.GetVolumeQuality());

    if (!s_HasVolumeMeshColorChanged) {
        const double* meshColor = mesh.GetVolumeMeshColor();
        if (meshColor) {
            m_UiVolumeMeshColor[0] = static_cast<float>(meshColor[0]);
            m_UiVolumeMeshColor[1] = static_cast<float>(meshColor[1]);
            m_UiVolumeMeshColor[2] = static_cast<float>(meshColor[2]);
        }
    }
    if (!s_HasVolumeMeshOpacityChanged) {
        m_UiVolumeMeshOpacity = static_cast<float>(mesh.GetVolumeMeshOpacity());
    }
    if (!s_HasVolumeMeshEdgeColorChanged) {
        const double* edgeColor = mesh.GetVolumeMeshEdgeColor();
        if (edgeColor) {
            m_UiVolumeMeshEdgeColor[0] = static_cast<float>(edgeColor[0]);
            m_UiVolumeMeshEdgeColor[1] = static_cast<float>(edgeColor[1]);
            m_UiVolumeMeshEdgeColor[2] = static_cast<float>(edgeColor[2]);
        }
    }
}

// Basic table rows share the same two-column layout used by all editable sections.
void MeshDetail::renderTableRow(const char* item, int32_t value) {
    ImGui::TableNextColumn();
    ImGui::Text("%s", item);
    ImGui::TableNextColumn();
    ImGui::Text("%d", value);
}

void MeshDetail::renderTableRow(const char* item, const char* value) {
    ImGui::TableNextColumn();
    ImGui::Text("%s", item);
    ImGui::TableNextColumn();
    if (value) {
        ImGui::Text("%s", value);
    } else {
        ImGui::TextDisabled("--");
    }
}

void MeshDetail::renderTableRow(const char* item, double value) {
    ImGui::TableNextColumn();
    ImGui::Text("%s", item);
    ImGui::TableNextColumn();
    ImGui::Text("%.3lf", value);
}

// Edge actor controls write directly to Mesh edge actor properties.
void MeshDetail::renderTableRowEdgeMeshVisibility(int32_t meshId, bool visibility) {
    ImGui::TableNextColumn();
    ImGui::Text("Visibility");
    ImGui::TableNextColumn();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isClicked = ImGui::Checkbox("##EdgeMeshVisibility", &m_UiEdgeMeshVisibility);
    if (isClicked) {
        Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
        mesh->SetEdgeMeshVisibility(m_UiEdgeMeshVisibility);
    }
    ImGui::PopStyleVar();
}

void MeshDetail::renderTableRowEdgeMeshColor(int32_t meshId, const double* color) {
    ImGui::TableNextColumn();
    ImGui::Text("Color");
    ImGui::TableNextColumn();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isChanged = ImGui::ColorEdit3("##EdgeMeshColor", m_UiEdgeMeshColor, ImGuiColorEditFlags_Float);
    if (isChanged) {
        s_HasEdgeMeshColorChanged = true;
    }
    if (s_HasEdgeMeshColorChanged) {
        ImGui::SameLine();
        if (ImGui::Button("Apply", ImVec2(App::TextBaseWidth() * 6.0f, App::TextBaseHeight()))) {
            Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
            mesh->SetEdgeMeshColor(m_UiEdgeMeshColor[0], m_UiEdgeMeshColor[1], m_UiEdgeMeshColor[2]);
            s_HasEdgeMeshColorChanged = false;
        }
    }
    ImGui::PopStyleVar();
}

void MeshDetail::renderTableRowEdgeMeshOpacity(int32_t meshId, double opacity) {
    ImGui::TableNextColumn();
    ImGui::Text("Opacity");
    ImGui::TableNextColumn();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isChanged = ImGui::DragFloat("##EdgeMeshOpacity", &m_UiEdgeMeshOpacity, 0.005f, 0.0f, 1.0f);
    if (isChanged) {
        s_HasEdgeMeshOpacityChanged = true;
    }
    if (s_HasEdgeMeshOpacityChanged) {
        ImGui::SameLine();
        if (ImGui::Button("Apply", ImVec2(App::TextBaseWidth() * 6.0f, App::TextBaseHeight()))) {
            Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
            mesh->SetEdgeMeshOpacity(m_UiEdgeMeshOpacity);
            s_HasEdgeMeshOpacityChanged = false;
        }
    }
    ImGui::PopStyleVar();
}

// Face actor controls are kept separate because shaded/wire-shaded display mode can still expose edge color.
void MeshDetail::renderTableRowFaceMeshVisibility(int32_t meshId, bool visibility) {
    ImGui::TableNextColumn();
    ImGui::Text("Visibility");
    ImGui::TableNextColumn();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isClicked = ImGui::Checkbox("##FaceMeshVisibility", &m_UiFaceMeshVisibility);
    if (isClicked) {
        Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
        mesh->SetFaceMeshVisibility(m_UiFaceMeshVisibility);
    }
    ImGui::PopStyleVar();
}

void MeshDetail::renderTableRowFaceMeshColor(int32_t meshId, const double* color) {
    ImGui::TableNextColumn();
    ImGui::Text("Color");
    ImGui::TableNextColumn();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isChanged = ImGui::ColorEdit3("##FaceMeshColor", m_UiFaceMeshColor, ImGuiColorEditFlags_Float);
    if (isChanged) {
        s_HasFaceMeshColorChanged = true;
    }
    if (s_HasFaceMeshColorChanged) {
        ImGui::SameLine();
        if (ImGui::Button("Apply", ImVec2(App::TextBaseWidth() * 6.0f, App::TextBaseHeight()))) {
            Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
            mesh->SetFaceMeshColor(m_UiFaceMeshColor[0], m_UiFaceMeshColor[1], m_UiFaceMeshColor[2]);
            s_HasFaceMeshColorChanged = false;
        }
    }
    ImGui::PopStyleVar();
}

void MeshDetail::renderTableRowFaceMeshOpacity(int32_t meshId, double opacity) {
    ImGui::TableNextColumn();
    ImGui::Text("Opacity");
    ImGui::TableNextColumn();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isChanged = ImGui::DragFloat("##FaceMeshOpacity", &m_UiFaceMeshOpacity, 0.005f, 0.0f, 1.0f);
    if (isChanged) {
        s_HasFaceMeshOpacityChanged = true;
    }
    if (s_HasFaceMeshOpacityChanged) {
        ImGui::SameLine();
        if (ImGui::Button("Apply", ImVec2(App::TextBaseWidth() * 6.0f, App::TextBaseHeight()))) {
            Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
            mesh->SetFaceMeshOpacity(m_UiFaceMeshOpacity);
            s_HasFaceMeshOpacityChanged = false;
        }
    }
    ImGui::PopStyleVar();
}

void MeshDetail::renderTableRowFaceMeshEdgeColor(int32_t meshId, const double* color) {
    ImGui::TableNextColumn();
    ImGui::Text("Edge Color");
    ImGui::TableNextColumn();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isChanged = ImGui::ColorEdit3("##FaceMeshEdgeColor", m_UiFaceMeshEdgeColor, ImGuiColorEditFlags_Float);
    if (isChanged) {
        s_HasFaceMeshEdgeColorChanged = true;
    }
    if (s_HasFaceMeshEdgeColorChanged) {
        ImGui::SameLine();
        if (ImGui::Button("Apply", ImVec2(App::TextBaseWidth() * 6.0f, App::TextBaseHeight()))) {
            Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
            mesh->SetFaceMeshEdgeColor(m_UiFaceMeshEdgeColor[0], m_UiFaceMeshEdgeColor[1], m_UiFaceMeshEdgeColor[2]);
            s_HasFaceMeshEdgeColorChanged = false;
        }
    }
    ImGui::PopStyleVar();
}

// Volume controls may target either the MeshManager shared settings or a single charge-density grid Mesh.
void MeshDetail::renderTableRowVolumeMeshVisibility(int32_t meshId, bool visibility, bool linkToTree) {
    (void)visibility;
    ImGui::TableNextColumn();
    ImGui::Text("Visibility");
    ImGui::TableNextColumn();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isClicked = ImGui::Checkbox("##VolumeMeshVisibility", &m_UiVolumeMeshVisibility);
    if (isClicked) {
        MeshManager& meshManager = MeshManager::Instance();
        if (linkToTree) {
            if (m_UiVolumeMeshVisibility) {
                meshManager.ShowMesh(meshId);
            } else {
                meshManager.HideMesh(meshId);
            }
        } else if (m_VolumeUseSharedSettings) {
            MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
            settings.volumeVisibility = m_UiVolumeMeshVisibility;
            meshManager.SetSharedVolumeDisplaySettings(settings);
            forEachVolumeMesh([&](Mesh* mesh) {
                mesh->SetVolumeMeshVisibility(m_UiVolumeMeshVisibility);
            });
        } else {
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeMeshVisibility(m_UiVolumeMeshVisibility);
            });
        }
    }
    ImGui::PopStyleVar();
}

void MeshDetail::renderTableRowVolumeDirectApply() {
    ImGui::TableNextColumn();
    ImGui::Text("Direct Apply");
    ImGui::TableNextColumn();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isClicked = ImGui::Checkbox("##VolumeDirectApply", &m_UiVolumeDirectApply);
    if (isClicked && m_UiVolumeDirectApply) {
        // Direct apply로 돌아오면 더 이상 Apply button을 기다리는 stale edit state가 없어야 한다.
        s_HasVolumeMeshColorChanged = false;
        s_HasVolumeMeshOpacityChanged = false;
        s_HasVolumeMeshEdgeColorChanged = false;
        s_HasVolumeColorCurveChanged = false;
        s_HasVolumeWindowLevelChanged = false;
        s_HasVolumeSampleDistanceChanged = false;
        s_HasVolumeRenderOpacityMinChanged = false;
        s_HasVolumeRenderOpacityMaxChanged = false;
    }
    ImGui::PopStyleVar();
}
void MeshDetail::renderTableRowVolumeMeshColor(int32_t meshId, const double* color) {
    ImGui::TableNextColumn();
    ImGui::Text("Color");
    ImGui::TableNextColumn();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isChanged = ImGui::ColorEdit3("##VolumeMeshColor", m_UiVolumeMeshColor, ImGuiColorEditFlags_Float);
    if (isChanged) {
        if (m_UiVolumeDirectApply) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.meshColor[0] = m_UiVolumeMeshColor[0];
                settings.meshColor[1] = m_UiVolumeMeshColor[1];
                settings.meshColor[2] = m_UiVolumeMeshColor[2];
                meshManager.SetSharedVolumeDisplaySettings(settings);
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeMeshColor(m_UiVolumeMeshColor[0], m_UiVolumeMeshColor[1], m_UiVolumeMeshColor[2]);
            });
            s_HasVolumeMeshColorChanged = false;
        } else {
            s_HasVolumeMeshColorChanged = true;
        }
    }
    if (!m_UiVolumeDirectApply && s_HasVolumeMeshColorChanged) {
        ImGui::SameLine();
        if (ImGui::Button("Apply", ImVec2(App::TextBaseWidth() * 6.0f, App::TextBaseHeight()))) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.meshColor[0] = m_UiVolumeMeshColor[0];
                settings.meshColor[1] = m_UiVolumeMeshColor[1];
                settings.meshColor[2] = m_UiVolumeMeshColor[2];
                meshManager.SetSharedVolumeDisplaySettings(settings);
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeMeshColor(m_UiVolumeMeshColor[0], m_UiVolumeMeshColor[1], m_UiVolumeMeshColor[2]);
            });
            s_HasVolumeMeshColorChanged = false;
        }
    }
    ImGui::PopStyleVar();
}

void MeshDetail::renderTableRowVolumeMeshOpacity(int32_t meshId, double opacity) {
    ImGui::TableNextColumn();
    ImGui::Text("Opacity");
    ImGui::TableNextColumn();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isChanged = ImGui::DragFloat("##VolumeMeshOpacity", &m_UiVolumeMeshOpacity, 0.005f, 0.0f, 1.0f);
    if (isChanged) {
        if (m_UiVolumeDirectApply) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.meshOpacity = m_UiVolumeMeshOpacity;
                meshManager.SetSharedVolumeDisplaySettings(settings);
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeMeshOpacity(m_UiVolumeMeshOpacity);
            });
            s_HasVolumeMeshOpacityChanged = false;
        } else {
            s_HasVolumeMeshOpacityChanged = true;
        }
    }
    if (!m_UiVolumeDirectApply && s_HasVolumeMeshOpacityChanged) {
        ImGui::SameLine();
        if (ImGui::Button("Apply", ImVec2(App::TextBaseWidth() * 6.0f, App::TextBaseHeight()))) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.meshOpacity = m_UiVolumeMeshOpacity;
                meshManager.SetSharedVolumeDisplaySettings(settings);
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeMeshOpacity(m_UiVolumeMeshOpacity);
            });
            s_HasVolumeMeshOpacityChanged = false;
        }
    }
    ImGui::PopStyleVar();
}

void MeshDetail::renderTableRowVolumeMeshEdgeColor(int32_t meshId, const double* color) {
    ImGui::TableNextColumn();
    ImGui::Text("Edge Color");
    ImGui::TableNextColumn();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isChanged = ImGui::ColorEdit3("##VolumeMeshEdgeColor", m_UiVolumeMeshEdgeColor, ImGuiColorEditFlags_Float);
    if (isChanged) {
        if (m_UiVolumeDirectApply) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.meshEdgeColor[0] = m_UiVolumeMeshEdgeColor[0];
                settings.meshEdgeColor[1] = m_UiVolumeMeshEdgeColor[1];
                settings.meshEdgeColor[2] = m_UiVolumeMeshEdgeColor[2];
                meshManager.SetSharedVolumeDisplaySettings(settings);
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeMeshEdgeColor(m_UiVolumeMeshEdgeColor[0], m_UiVolumeMeshEdgeColor[1], m_UiVolumeMeshEdgeColor[2]);
            });
            s_HasVolumeMeshEdgeColorChanged = false;
        } else {
            s_HasVolumeMeshEdgeColorChanged = true;
        }
    }
    if (!m_UiVolumeDirectApply && s_HasVolumeMeshEdgeColorChanged) {
        ImGui::SameLine();
        if (ImGui::Button("Apply", ImVec2(App::TextBaseWidth() * 6.0f, App::TextBaseHeight()))) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.meshEdgeColor[0] = m_UiVolumeMeshEdgeColor[0];
                settings.meshEdgeColor[1] = m_UiVolumeMeshEdgeColor[1];
                settings.meshEdgeColor[2] = m_UiVolumeMeshEdgeColor[2];
                meshManager.SetSharedVolumeDisplaySettings(settings);
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeMeshEdgeColor(m_UiVolumeMeshEdgeColor[0], m_UiVolumeMeshEdgeColor[1], m_UiVolumeMeshEdgeColor[2]);
            });
            s_HasVolumeMeshEdgeColorChanged = false;
        }
    }
    ImGui::PopStyleVar();
}

// Volume rendering rows update Mesh volume transfer functions, quality datasets, and sampling state.
void MeshDetail::renderTableRowVolumeRenderMode(int32_t meshId, bool volumeAvailable) {
    ImGui::TableNextColumn();
    ImGui::Text("Render Mode");
    ImGui::TableNextColumn();
    
    const char* modeLabels[] = { "Surface", "Volume" };
    int modeIndex = m_UiVolumeRenderMode;
    
    if (!volumeAvailable) {
        ImGui::BeginDisabled();
    }
    bool isChanged = ImGui::Combo("##VolumeRenderMode", &modeIndex, modeLabels, IM_ARRAYSIZE(modeLabels));
    if (!volumeAvailable) {
        ImGui::EndDisabled();
    }

    if (isChanged) {
        Mesh::VolumeRenderMode mode = (modeIndex == 1)
            ? Mesh::VolumeRenderMode::Volume
            : Mesh::VolumeRenderMode::Surface;
        if (m_VolumeUseSharedSettings) {
            MeshManager& meshManager = MeshManager::Instance();
            MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
            settings.renderMode = mode;
            meshManager.SetSharedVolumeDisplaySettings(settings);
        }
        forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
            mesh->SetVolumeRenderMode(mode);
        });
        m_UiVolumeRenderMode = modeIndex;
        s_HasVolumeRenderOpacityMinChanged = false;
        s_HasVolumeRenderOpacityMaxChanged = false;
        s_HasVolumeSampleDistanceChanged = false;
    }
}

void MeshDetail::renderTableRowVolumeColorPreset(int32_t meshId, bool volumeAvailable) {
    ImGui::TableNextColumn();
    ImGui::Text("Colormap");
    ImGui::TableNextColumn();
    
    const char* const* presetLabels = common::GetColorMapPresetLabels();
    int presetIndex = common::ClampColorMapPresetIndex(
        m_UiVolumeColorPreset,
        Mesh::VolumeColorPreset::Grayscale);
    
    if (!volumeAvailable) {
        ImGui::BeginDisabled();
    }
    bool isChanged = ImGui::Combo(
        "##VolumeColorPreset",
        &presetIndex,
        presetLabels,
        common::kColorMapPresetCount);
    if (!volumeAvailable) {
        ImGui::EndDisabled();
    }
    
    if (isChanged) {
        const Mesh::VolumeColorPreset preset = common::ColorMapPresetFromIndex(
            presetIndex,
            Mesh::VolumeColorPreset::Grayscale);
        if (m_VolumeUseSharedSettings) {
            MeshManager& meshManager = MeshManager::Instance();
            MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
            settings.colorPreset = preset;
            meshManager.SetSharedVolumeDisplaySettings(settings);
        }
        forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
            mesh->SetVolumeColorPreset(preset);
        });
        m_UiVolumeColorPreset = common::ColorMapPresetToIndex(preset);
    }
}

void MeshDetail::renderTableRowVolumeColorCurve(int32_t meshId) {
    ImGui::TableNextColumn();
    ImGui::Text("Color Curve");
    ImGui::TableNextColumn();
    
    ImGui::PushID("ColorCurve");
    bool midpointChanged = ImGui::SliderFloat("Midpoint##VolumeColorMidpoint", &m_UiVolumeColorMidpoint, 0.0f, 1.0f, "%.2f");
    bool sharpnessChanged = ImGui::SliderFloat("Sharpness##VolumeColorSharpness", &m_UiVolumeColorSharpness, 0.0f, 1.0f, "%.2f");
    
    if (midpointChanged || sharpnessChanged) {
        if (m_UiVolumeDirectApply) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.colorMidpoint = m_UiVolumeColorMidpoint;
                settings.colorSharpness = m_UiVolumeColorSharpness;
                meshManager.SetSharedVolumeDisplaySettings(settings);
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeColorCurve(m_UiVolumeColorMidpoint, m_UiVolumeColorSharpness);
            });
            s_HasVolumeColorCurveChanged = false;
        } else {
            s_HasVolumeColorCurveChanged = true;
        }
    }
    
    const ImGuiStyle& style = ImGui::GetStyle();
    const float actionButtonWidth = calcVolumeActionButtonWidth();
    const float actionButtonHeight = calcVolumeActionButtonHeight();
    const ImVec2 actionButtonPadding = calcVolumeActionButtonPadding();
    const bool showApplyButton = !m_UiVolumeDirectApply && s_HasVolumeColorCurveChanged;
    const float actionRowWidth = ImGui::GetContentRegionAvail().x;
    const bool sameLineActionButtons =
        showApplyButton && actionRowWidth >= (actionButtonWidth * 2.0f + style.ItemSpacing.x);

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, actionButtonPadding);

    if (showApplyButton) {
        if (ImGui::Button("Apply##ColorCurve", ImVec2(actionButtonWidth, actionButtonHeight))) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.colorMidpoint = m_UiVolumeColorMidpoint;
                settings.colorSharpness = m_UiVolumeColorSharpness;
                meshManager.SetSharedVolumeDisplaySettings(settings);
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeColorCurve(m_UiVolumeColorMidpoint, m_UiVolumeColorSharpness);
            });
            s_HasVolumeColorCurveChanged = false;
        }
        if (sameLineActionButtons) {
            ImGui::SameLine();
        }
    }
    
    if (ImGui::Button("Reset##ColorCurve", ImVec2(actionButtonWidth, actionButtonHeight))) {
        if (m_VolumeUseSharedSettings) {
            MeshManager& meshManager = MeshManager::Instance();
            MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
            settings.colorMidpoint = 0.5;
            settings.colorSharpness = 0.0;
            meshManager.SetSharedVolumeDisplaySettings(settings);
        }
        forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
            mesh->SetVolumeColorCurve(0.5, 0.0);
        });
        SetUiVolumeColorCurve(0.5, 0.0);
        s_HasVolumeColorCurveChanged = false;
    }
    
    ImGui::PopStyleVar();
    ImGui::PopID();
}

void MeshDetail::renderTableRowVolumeWindowLevel(int32_t meshId) {
    ImGui::TableNextColumn();
    ImGui::Text("Level/Window");
    ImGui::TableNextColumn();
    
    ImGui::PushID("WindowLevel");
    const ImGuiStyle& baseStyle = ImGui::GetStyle();
    const ImVec2 actionButtonPadding = calcVolumeActionButtonPadding();
    
    MeshManager& meshManager = MeshManager::Instance();
    Mesh* mesh = meshManager.GetMeshByIdMutable(meshId);
    
    double rangeMin = 0.0;
    double rangeMax = 1.0;
    // Shared mode uses the global range so one window/level value has the same meaning across all volume Meshes.
    if (m_VolumeUseSharedSettings) {
        meshManager.GetGlobalVolumeDataRange(rangeMin, rangeMax);
    } else if (mesh) {
        const double* range = mesh->GetVolumeDataRange();
        if (range) {
            rangeMin = range[0];
            rangeMax = range[1];
        }
    }
    if (rangeMin > rangeMax) {
        std::swap(rangeMin, rangeMax);
    }
    if (rangeMin == rangeMax) {
        rangeMax = rangeMin + 1.0;
    }

    constexpr float minWindowPercent = 0.1f;
    const double rangeSpan = rangeMax - rangeMin;
    const float minWindowValue = static_cast<float>(rangeSpan * 0.001);
    const float maxWindowValue = static_cast<float>(rangeSpan);

    // The actual Mesh write path is centralized so percent/value mode, Reset, and Mid-to-0 keep shared setting
    // and target Mesh state in sync.
    auto applyWindowLevelImmediately = [&](double window, double level) {
        if (m_VolumeUseSharedSettings) {
            MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
            settings.window = window;
            settings.level = level;
            meshManager.SetSharedVolumeDisplaySettings(settings);
        }
        forEachTargetVolumeMesh(meshId, [&](Mesh* meshItem) {
            meshItem->SetVolumeWindowLevel(window, level);
        });
        s_HasVolumeWindowLevelChanged = false;
    };

    // Direct apply writes on every edit; deferred mode only marks the row so the Apply button appears.
    auto handleWindowLevelEdited = [&]() {
        if (m_UiVolumeDirectApply) {
            applyWindowLevelImmediately(m_UiVolumeWindow, m_UiVolumeLevel);
        } else {
            s_HasVolumeWindowLevelChanged = true;
        }
    };

    auto isEnterPressed = []() {
        return ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
            ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false);
    };

    auto isEscapePressed = []() {
        return ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    };

    auto findNearestVolumeDataValue = [&](double target) {
        if (!std::isfinite(target)) {
            target = (rangeMin + rangeMax) * 0.5;
        }

        const double fallback = std::clamp(target, rangeMin, rangeMax);
        bool found = false;
        double nearest = fallback;
        double nearestDistance = 0.0;
        forEachTargetVolumeMesh(meshId, [&](Mesh* meshItem) {
            double candidate = 0.0;
            if (!meshItem || !meshItem->FindNearestVolumeDataValue(target, candidate)) {
                return;
            }

            candidate = std::clamp(candidate, rangeMin, rangeMax);
            const double distance = std::abs(candidate - target);
            if (!found || distance < nearestDistance) {
                found = true;
                nearest = candidate;
                nearestDistance = distance;
            }
        });
        return nearest;
    };

    // Direct level input means "center the useful window around the nearest existing scalar value" instead of
    // simply moving level and leaving the previous window width unchanged.
    auto setMaximumWindowAroundLevel = [&](double requestedLevel) {
        const double center = findNearestVolumeDataValue(requestedLevel);
        const double distanceToEdge = std::max(
            0.0,
            std::min(center - rangeMin, rangeMax - center));
        const double minimumWindow = static_cast<double>(minWindowValue);
        const double maximumWindow = static_cast<double>(maxWindowValue);
        double nextWindow = std::clamp(distanceToEdge * 2.0, minimumWindow, maximumWindow);
        const double halfWindow = nextWindow * 0.5;
        const double minCenteredLevel = rangeMin + halfWindow;
        const double maxCenteredLevel = rangeMax - halfWindow;
        double nextLevel = center;
        if (minCenteredLevel <= maxCenteredLevel) {
            nextLevel = std::clamp(center, minCenteredLevel, maxCenteredLevel);
        } else {
            nextWindow = maximumWindow;
            nextLevel = (rangeMin + rangeMax) * 0.5;
        }

        m_UiVolumeLevel = static_cast<float>(nextLevel);
        m_UiVolumeWindow = static_cast<float>(nextWindow);
    };

    struct DirectableSliderResult {
        bool changed { false };
        bool directCommitted { false };
    };

    // Pressing Enter while hovering a slider swaps it for a focused InputFloat for precise scientific values.
    // Escape cancels the temporary input without changing the cached UI value.
    auto renderDirectableSlider = [&](const char* sliderLabel,
                                      const char* inputLabel,
                                      float& value,
                                      float minValue,
                                      float maxValue,
                                      const char* sliderFormat,
                                      const char* inputFormat,
                                      int target) {
        const float clampMin = std::min(minValue, maxValue);
        const float clampMax = std::max(minValue, maxValue);
        if (m_UiVolumeWindowLevelDirectInputTarget == target) {
            if (m_UiVolumeWindowLevelDirectInputFocus) {
                ImGui::SetKeyboardFocusHere();
                m_UiVolumeWindowLevelDirectInputFocus = false;
            }

            float inputValue = value;
            const bool inputCommitted = ImGui::InputFloat(
                inputLabel,
                &inputValue,
                0.0f,
                0.0f,
                inputFormat,
                ImGuiInputTextFlags_CharsScientific | ImGuiInputTextFlags_EnterReturnsTrue);
            const bool cancelInput = isEscapePressed();
            const bool inputDeactivatedAfterEdit = ImGui::IsItemDeactivatedAfterEdit();
            const bool inputDeactivated = ImGui::IsItemDeactivated();

            if (cancelInput) {
                m_UiVolumeWindowLevelDirectInputTarget = 0;
                m_UiVolumeWindowLevelDirectInputFocus = false;
                return DirectableSliderResult {};
            }
            if (inputCommitted || inputDeactivatedAfterEdit) {
                value = std::clamp(inputValue, clampMin, clampMax);
                m_UiVolumeWindowLevelDirectInputTarget = 0;
                m_UiVolumeWindowLevelDirectInputFocus = false;
                return DirectableSliderResult { true, true };
            }
            if (inputDeactivated) {
                m_UiVolumeWindowLevelDirectInputTarget = 0;
                m_UiVolumeWindowLevelDirectInputFocus = false;
            }
            return DirectableSliderResult {};
        }

        const bool changed = ImGui::SliderFloat(sliderLabel, &value, minValue, maxValue, sliderFormat);
        if (ImGui::IsItemHovered() && isEnterPressed()) {
            m_UiVolumeWindowLevelDirectInputTarget = target;
            m_UiVolumeWindowLevelDirectInputFocus = true;
        }
        return DirectableSliderResult { changed, false };
    };

    if (m_UiVolumeWindowLevelUsePercent) {
        // Percent mode keeps the UI scale stable even when CHGCAR/XSF grids have very different scalar ranges.
        float levelPercent = volumeValueToPercent(m_UiVolumeLevel, rangeMin, rangeMax);
        float windowPercent = volumeWindowToPercent(m_UiVolumeWindow, rangeMin, rangeMax);
        levelPercent = std::clamp(levelPercent, 0.0f, 100.0f);
        windowPercent = std::clamp(windowPercent, minWindowPercent, 100.0f);

        const DirectableSliderResult levelResult = renderDirectableSlider(
            "Level (%)##VolumeLevel",
            "Level (%)##VolumeLevelDirectInput",
            levelPercent,
            0.0f,
            100.0f,
            "%.1f%%",
            "%.4e",
            1);
        const DirectableSliderResult windowResult = renderDirectableSlider(
            "Window (%)##VolumeWindow",
            "Window (%)##VolumeWindowDirectInput",
            windowPercent,
            minWindowPercent,
            100.0f,
            "%.1f%%",
            "%.4e",
            2);

        if (levelResult.changed || windowResult.changed) {
            if (levelResult.directCommitted) {
                setMaximumWindowAroundLevel(volumePercentToValue(levelPercent, rangeMin, rangeMax));
            } else {
                m_UiVolumeLevel = volumePercentToValue(levelPercent, rangeMin, rangeMax);
                m_UiVolumeWindow = volumePercentToWindow(windowPercent, rangeMin, rangeMax);
            }
            handleWindowLevelEdited();
        }
    } else {
        // Value mode exposes the actual scalar units and is useful for precise threshold inspection.
        float levelValue = std::clamp(static_cast<float>(m_UiVolumeLevel),
                                      static_cast<float>(rangeMin),
                                      static_cast<float>(rangeMax));
        float windowValue = std::clamp(m_UiVolumeWindow, minWindowValue, maxWindowValue);

        const DirectableSliderResult levelResult = renderDirectableSlider(
            "Level##VolumeLevelValue",
            "Level##VolumeLevelValueDirectInput",
            levelValue,
            static_cast<float>(rangeMin),
            static_cast<float>(rangeMax),
            "%.4e",
            "%.4e",
            1);
        const DirectableSliderResult windowResult = renderDirectableSlider(
            "Window##VolumeWindowValue",
            "Window##VolumeWindowValueDirectInput",
            windowValue,
            minWindowValue,
            maxWindowValue,
            "%.4e",
            "%.4e",
            2);

        if (levelResult.changed || windowResult.changed) {
            if (levelResult.directCommitted) {
                setMaximumWindowAroundLevel(levelValue);
            } else {
                m_UiVolumeLevel = levelValue;
                m_UiVolumeWindow = windowValue;
            }
            handleWindowLevelEdited();
        }
    }

    const bool showApplyButton = !m_UiVolumeDirectApply && s_HasVolumeWindowLevelChanged;
    const bool canCenterToZero = rangeMin < 0.0 && rangeMax > 0.0;
    const char* modeToggleLabel = m_UiVolumeWindowLevelUsePercent
        ? "value##WindowLevelControlMode"
        : "%##WindowLevelControlMode";
    const ImVec2 applyButtonSize = calcVolumeActionButtonSize("Apply");
    const ImVec2 resetButtonSize = calcVolumeActionButtonSize("Reset");
    const ImVec2 modeToggleButtonSize = calcVolumeActionButtonSize(m_UiVolumeWindowLevelUsePercent ? "value" : "%");
    const ImVec2 midToZeroButtonSize = calcVolumeActionButtonSize("Mid to 0");
    const float actionRowWidth = ImGui::GetContentRegionAvail().x;
    float currentActionLineWidth = 0.0f;

    // Action buttons wrap within the current table cell instead of assuming a fixed desktop-width inspector panel.
    auto prepareActionButton = [&](const ImVec2& buttonSize) {
        if (currentActionLineWidth <= 0.0f) {
            currentActionLineWidth = buttonSize.x;
            return;
        }

        const float nextLineWidth = currentActionLineWidth + baseStyle.ItemSpacing.x + buttonSize.x;
        if (nextLineWidth <= actionRowWidth) {
            ImGui::SameLine();
            currentActionLineWidth = nextLineWidth;
        } else {
            currentActionLineWidth = buttonSize.x;
        }
    };

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, actionButtonPadding);

    if (showApplyButton) {
        prepareActionButton(applyButtonSize);
        if (ImGui::Button("Apply##WindowLevel", applyButtonSize)) {
            applyWindowLevelImmediately(m_UiVolumeWindow, m_UiVolumeLevel);
        }
    }

    prepareActionButton(resetButtonSize);
    if (ImGui::Button("Reset##WindowLevel", resetButtonSize)) {
        double resetMin = rangeMin;
        double resetMax = rangeMax;
        if (resetMin == resetMax) {
            resetMax = resetMin + 1.0;
        }
        double resetWindow = resetMax - resetMin;
        double resetLevel = (resetMin + resetMax) * 0.5;
        m_UiVolumeWindowLevelDirectInputTarget = 0;
        m_UiVolumeWindowLevelDirectInputFocus = false;
        SetUiVolumeWindowLevel(resetWindow, resetLevel);
        applyWindowLevelImmediately(resetWindow, resetLevel);
    }

    prepareActionButton(modeToggleButtonSize);
    if (ImGui::Button(modeToggleLabel, modeToggleButtonSize)) {
        m_UiVolumeWindowLevelUsePercent = !m_UiVolumeWindowLevelUsePercent;
        m_UiVolumeWindowLevelDirectInputTarget = 0;
        m_UiVolumeWindowLevelDirectInputFocus = false;
    }

    prepareActionButton(midToZeroButtonSize);
    if (!canCenterToZero) {
        ImGui::BeginDisabled();
    }
    const bool centerToZeroClicked = ImGui::Button("Mid to 0##WindowLevel", midToZeroButtonSize);
    if (!canCenterToZero) {
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::SetTooltip("Grid data range must include both negative and positive values.");
        }
        ImGui::EndDisabled();
    }
    if (centerToZeroClicked) {
        // Mid-to-0 is only meaningful for signed scalar fields; keep the window symmetric around zero.
        const double centeredLimit = std::min(std::abs(rangeMin), std::abs(rangeMax)) * 2.0;
        const double minCenteredWindow = std::min(static_cast<double>(minWindowValue), centeredLimit);
        const double nextWindow = std::clamp(
            static_cast<double>(m_UiVolumeWindow),
            minCenteredWindow,
            centeredLimit);
        const double nextLevel = 0.0;
        m_UiVolumeWindowLevelDirectInputTarget = 0;
        m_UiVolumeWindowLevelDirectInputFocus = false;
        SetUiVolumeWindowLevel(nextWindow, nextLevel);
        applyWindowLevelImmediately(nextWindow, nextLevel);
    }
    ImGui::PopStyleVar();
    
    ImGui::PopID();
}

void MeshDetail::renderTableRowVolumeQuality(int32_t meshId) {
    ImGui::TableNextColumn();
    ImGui::Text("Quality");
    ImGui::TableNextColumn();
    
    static const char* qualityLabels[] = { "Low", "Medium", "High" };
    constexpr int qualityCount = static_cast<int>(IM_ARRAYSIZE(qualityLabels));

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    int qualityIndex = m_UiVolumeQuality;
    if (qualityIndex < 0) qualityIndex = 0;
    else if (qualityIndex >= qualityCount) qualityIndex = qualityCount - 1;
    
    bool isChanged = ImGui::SliderInt("##VolumeQuality", &qualityIndex, 0, qualityCount - 1);
    ImGui::SameLine();
    ImGui::Text("%s", qualityLabels[qualityIndex]);
    ImGui::PopStyleVar();

    if (isChanged) {
        m_UiVolumeQuality = qualityIndex;
        Mesh::VolumeQuality quality = static_cast<Mesh::VolumeQuality>(qualityIndex);
        if (m_VolumeUseSharedSettings) {
            MeshManager& meshManager = MeshManager::Instance();
            MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
            settings.quality = quality;
            meshManager.SetSharedVolumeDisplaySettings(settings);
        }
        forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
            mesh->SetVolumeQuality(quality);
        });
    }
}

void MeshDetail::renderTableRowVolumeSampleDistance(int32_t meshId) {
    ImGui::TableNextColumn();
    ImGui::Text("Sample Distance");
    ImGui::TableNextColumn();
    
    static const char* ratioLabels[] = { "0.1x", "0.5x", "1.0x", "2.0x", "5.0x", "10.0x" };
    constexpr int ratioCount = static_cast<int>(IM_ARRAYSIZE(ratioLabels));

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    int index = m_UiVolumeSampleDistanceIndex;
    if (index < 0) index = 0;
    else if (index >= ratioCount) index = ratioCount - 1;
    
    bool isChanged = ImGui::SliderInt("##VolumeSampleDistance", &index, 0, ratioCount - 1);
    ImGui::SameLine();
    ImGui::Text("%s", ratioLabels[index]);
    ImGui::PopStyleVar();

    if (isChanged) {
        m_UiVolumeSampleDistanceIndex = index;
        if (m_UiVolumeDirectApply) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.sampleDistanceIndex = m_UiVolumeSampleDistanceIndex;
                meshManager.SetSharedVolumeDisplaySettings(settings);
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeSampleDistanceIndex(m_UiVolumeSampleDistanceIndex);
            });
            s_HasVolumeSampleDistanceChanged = false;
        } else {
            s_HasVolumeSampleDistanceChanged = true;
        }
    }

    if (!m_UiVolumeDirectApply && s_HasVolumeSampleDistanceChanged) {
        float buttonHeight = ImGui::GetTextLineHeightWithSpacing() + (ImGui::GetStyle().FramePadding.y * 2.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, App::TextBaseHeight() * 0.2f));
        if (ImGui::Button("Apply##SampleDistance", ImVec2(App::TextBaseWidth() * 6.0f, buttonHeight))) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.sampleDistanceIndex = m_UiVolumeSampleDistanceIndex;
                meshManager.SetSharedVolumeDisplaySettings(settings);
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeSampleDistanceIndex(m_UiVolumeSampleDistanceIndex);
            });
            s_HasVolumeSampleDistanceChanged = false;
        }
        ImGui::PopStyleVar();
    }
}

void MeshDetail::renderTableRowVolumeRenderOpacityMin(int32_t meshId, double opacity) {
    ImGui::TableNextColumn();
    ImGui::Text("Opacity (Min)");
    ImGui::TableNextColumn();
    
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isChanged = ImGui::DragFloat("##VolumeRenderOpacityMin", &m_UiVolumeRenderOpacityMin, 0.005f, 0.0f, 0.8f);
    if (isChanged) {
        if (m_UiVolumeDirectApply) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.opacityMin = m_UiVolumeRenderOpacityMin;
                if (settings.opacityMin > settings.opacityMax) {
                    settings.opacityMin = settings.opacityMax;
                    m_UiVolumeRenderOpacityMin = static_cast<float>(settings.opacityMin);
                }
                meshManager.SetSharedVolumeDisplaySettings(settings);
            } else if (m_UiVolumeRenderOpacityMin > m_UiVolumeRenderOpacity) {
                m_UiVolumeRenderOpacityMin = m_UiVolumeRenderOpacity;
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeRenderOpacityMin(m_UiVolumeRenderOpacityMin);
            });
            s_HasVolumeRenderOpacityMinChanged = false;
        } else {
            s_HasVolumeRenderOpacityMinChanged = true;
        }
    }
    if (!m_UiVolumeDirectApply && s_HasVolumeRenderOpacityMinChanged) {
        ImGui::SameLine();
        if (ImGui::Button("Apply", ImVec2(App::TextBaseWidth() * 6.0f, App::TextBaseHeight()))) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.opacityMin = m_UiVolumeRenderOpacityMin;
                if (settings.opacityMin > settings.opacityMax) {
                    settings.opacityMin = settings.opacityMax;
                    m_UiVolumeRenderOpacityMin = static_cast<float>(settings.opacityMin);
                }
                meshManager.SetSharedVolumeDisplaySettings(settings);
            } else if (m_UiVolumeRenderOpacityMin > m_UiVolumeRenderOpacity) {
                m_UiVolumeRenderOpacityMin = m_UiVolumeRenderOpacity;
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeRenderOpacityMin(m_UiVolumeRenderOpacityMin);
            });
            s_HasVolumeRenderOpacityMinChanged = false;
        }
    }
    ImGui::PopStyleVar();
}

void MeshDetail::renderTableRowVolumeRenderOpacity(int32_t meshId, double opacity) {
    ImGui::TableNextColumn();
    ImGui::Text("Opacity (Max)");
    ImGui::TableNextColumn();
    
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    bool isChanged = ImGui::DragFloat("##VolumeRenderOpacity", &m_UiVolumeRenderOpacity, 0.005f, 0.0f, 0.8f);
    if (isChanged) {
        if (m_UiVolumeDirectApply) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.opacityMax = m_UiVolumeRenderOpacity;
                if (settings.opacityMax < settings.opacityMin) {
                    settings.opacityMin = settings.opacityMax;
                    m_UiVolumeRenderOpacityMin = static_cast<float>(settings.opacityMin);
                }
                meshManager.SetSharedVolumeDisplaySettings(settings);
            } else if (m_UiVolumeRenderOpacity < m_UiVolumeRenderOpacityMin) {
                m_UiVolumeRenderOpacityMin = m_UiVolumeRenderOpacity;
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeRenderOpacity(m_UiVolumeRenderOpacity);
            });
            s_HasVolumeRenderOpacityMaxChanged = false;
        } else {
            s_HasVolumeRenderOpacityMaxChanged = true;
        }
    }
    if (!m_UiVolumeDirectApply && s_HasVolumeRenderOpacityMaxChanged) {
        ImGui::SameLine();
        if (ImGui::Button("Apply", ImVec2(App::TextBaseWidth() * 6.0f, App::TextBaseHeight()))) {
            if (m_VolumeUseSharedSettings) {
                MeshManager& meshManager = MeshManager::Instance();
                MeshManager::VolumeDisplaySettings settings = meshManager.GetSharedVolumeDisplaySettings();
                settings.opacityMax = m_UiVolumeRenderOpacity;
                if (settings.opacityMax < settings.opacityMin) {
                    settings.opacityMin = settings.opacityMax;
                    m_UiVolumeRenderOpacityMin = static_cast<float>(settings.opacityMin);
                }
                meshManager.SetSharedVolumeDisplaySettings(settings);
            } else if (m_UiVolumeRenderOpacity < m_UiVolumeRenderOpacityMin) {
                m_UiVolumeRenderOpacityMin = m_UiVolumeRenderOpacity;
            }
            forEachTargetVolumeMesh(meshId, [&](Mesh* mesh) {
                mesh->SetVolumeRenderOpacity(m_UiVolumeRenderOpacity);
            });
            s_HasVolumeRenderOpacityMaxChanged = false;
        }
    }
    ImGui::PopStyleVar();
}

// Shared setting sync mirrors MeshManager's snapshot into UI cache while preserving pending deferred edits.
void MeshDetail::syncSharedVolumeUiFromSettings(const MeshManager::VolumeDisplaySettings& settings) {
    m_UiVolumeRenderMode = static_cast<int>(settings.renderMode);
    m_UiVolumeMeshVisibility = settings.volumeVisibility;
    m_UiVolumeColorPreset = static_cast<int>(settings.colorPreset);
    
    if (!s_HasVolumeColorCurveChanged) {
        m_UiVolumeColorMidpoint = static_cast<float>(settings.colorMidpoint);
        m_UiVolumeColorSharpness = static_cast<float>(settings.colorSharpness);
    }
    
    if (!s_HasVolumeWindowLevelChanged) {
        double rangeMin = 0.0;
        double rangeMax = 1.0;
        MeshManager::Instance().GetGlobalVolumeDataRange(rangeMin, rangeMax);
        if (rangeMin == rangeMax) {
            rangeMax = rangeMin + 1.0;
        }
        double windowMax = rangeMax - rangeMin;
        double windowValue = settings.window;
        if (windowValue < 0.0) windowValue = 0.0;
        else if (windowValue > windowMax) windowValue = windowMax;
        
        double levelValue = settings.level;
        if (levelValue < rangeMin) levelValue = rangeMin;
        else if (levelValue > rangeMax) levelValue = rangeMax;
        
        m_UiVolumeWindow = static_cast<float>(windowValue);
        m_UiVolumeLevel = static_cast<float>(levelValue);
    }
    
    if (!s_HasVolumeRenderOpacityMinChanged) {
        m_UiVolumeRenderOpacityMin = static_cast<float>(settings.opacityMin);
    }
    if (!s_HasVolumeRenderOpacityMaxChanged) {
        m_UiVolumeRenderOpacity = static_cast<float>(settings.opacityMax);
    }
    if (!s_HasVolumeSampleDistanceChanged) {
        m_UiVolumeSampleDistanceIndex = settings.sampleDistanceIndex;
    }
    
    m_UiVolumeQuality = static_cast<int>(settings.quality);
    
    if (!s_HasVolumeMeshColorChanged) {
        m_UiVolumeMeshColor[0] = static_cast<float>(settings.meshColor[0]);
        m_UiVolumeMeshColor[1] = static_cast<float>(settings.meshColor[1]);
        m_UiVolumeMeshColor[2] = static_cast<float>(settings.meshColor[2]);
    }
    if (!s_HasVolumeMeshOpacityChanged) {
        m_UiVolumeMeshOpacity = static_cast<float>(settings.meshOpacity);
    }
    if (!s_HasVolumeMeshEdgeColorChanged) {
        m_UiVolumeMeshEdgeColor[0] = static_cast<float>(settings.meshEdgeColor[0]);
        m_UiVolumeMeshEdgeColor[1] = static_cast<float>(settings.meshEdgeColor[1]);
        m_UiVolumeMeshEdgeColor[2] = static_cast<float>(settings.meshEdgeColor[2]);
    }
}

// Setters are used by ModelTree selection sync and external visibility/grid controls to seed MeshDetail UI cache.
void MeshDetail::SetUiEdgeMeshColor(const double* color) {
    if (color == nullptr) return;
    m_UiEdgeMeshColor[0] = static_cast<float>(color[0]);
    m_UiEdgeMeshColor[1] = static_cast<float>(color[1]);
    m_UiEdgeMeshColor[2] = static_cast<float>(color[2]);
}

void MeshDetail::SetUiEdgeMeshOpacity(double opacity) {
    m_UiEdgeMeshOpacity = static_cast<float>(opacity);
}

void MeshDetail::SetUiFaceMeshColor(const double* color) {
    if (color == nullptr) return;
    m_UiFaceMeshColor[0] = static_cast<float>(color[0]);
    m_UiFaceMeshColor[1] = static_cast<float>(color[1]);
    m_UiFaceMeshColor[2] = static_cast<float>(color[2]);
}

void MeshDetail::SetUiFaceMeshOpacity(double opacity) {
    m_UiFaceMeshOpacity = static_cast<float>(opacity);
}

void MeshDetail::SetUiFaceMeshEdgeColor(const double* color) {
    if (color == nullptr) return;
    m_UiFaceMeshEdgeColor[0] = static_cast<float>(color[0]);
    m_UiFaceMeshEdgeColor[1] = static_cast<float>(color[1]);
    m_UiFaceMeshEdgeColor[2] = static_cast<float>(color[2]);
}

void MeshDetail::SetUiVolumeMeshColor(const double* color) {
    if (color == nullptr) return;
    m_UiVolumeMeshColor[0] = static_cast<float>(color[0]);
    m_UiVolumeMeshColor[1] = static_cast<float>(color[1]);
    m_UiVolumeMeshColor[2] = static_cast<float>(color[2]);
}

void MeshDetail::SetUiVolumeMeshOpacity(double opacity) {
    m_UiVolumeMeshOpacity = static_cast<float>(opacity);
}

void MeshDetail::SetUiVolumeMeshEdgeColor(const double* color) {
    if (color == nullptr) return;
    m_UiVolumeMeshEdgeColor[0] = static_cast<float>(color[0]);
    m_UiVolumeMeshEdgeColor[1] = static_cast<float>(color[1]);
    m_UiVolumeMeshEdgeColor[2] = static_cast<float>(color[2]);
}

void MeshDetail::SetUiVolumeWindowLevel(double window, double level) {
    m_UiVolumeWindow = static_cast<float>(window);
    m_UiVolumeLevel = static_cast<float>(level);
}

void MeshDetail::SetUiVolumeRenderOpacity(double opacity) {
    m_UiVolumeRenderOpacity = static_cast<float>(opacity);
}

void MeshDetail::SetUiVolumeRenderOpacityMin(double opacity) {
    m_UiVolumeRenderOpacityMin = static_cast<float>(opacity);
}

void MeshDetail::SetUiVolumeColorCurve(double midpoint, double sharpness) {
    m_UiVolumeColorMidpoint = static_cast<float>(midpoint);
    m_UiVolumeColorSharpness = static_cast<float>(sharpness);
}
