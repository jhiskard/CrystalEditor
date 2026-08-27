#include "atoms_template_main_window_ui.h"

#include <imgui.h>

// 하위 UI 모듈
#include "../../ui/utilities/bz_plot_ui.h"
#include "../../ui/build/build_windows.h"
#include "../../ui/edit/edit_windows.h"

// 선택: 로깅을 쓰고 있다면 유지, 아니면 제거 가능
// #include "../config/log_config.h"

namespace atoms::ui {

AtomsTemplateMainWindowUI::AtomsTemplateMainWindowUI(::AtomsTemplate* parent)
    : m_parent(parent)
{
    // Phase 6 책임 분리: Build/Edit UI 소유권은 ui/build, ui/edit wrapper가 가진다.
    m_bzPlotUI = std::make_unique<::ui::utilities::BZPlotUI>();
}

AtomsTemplateMainWindowUI::~AtomsTemplateMainWindowUI() = default;

void AtomsTemplateMainWindowUI::render(bool* openWindow)
{
    if (openWindow != nullptr) {
        if (!*openWindow) {
            return;
        }

        if (ImGui::Begin("Atomistic model builder", openWindow)) {

            if (ImGui::CollapsingHeader("Created Atoms")) {
                ui::edit::EditWindows::RenderCreatedAtomsContent(*m_parent);
            }

            if (ImGui::CollapsingHeader("Bonds Management")) {
                ui::edit::EditWindows::RenderBondsManagementContent(*m_parent);
            }

            if (ImGui::CollapsingHeader("Cell Information")) {
                ui::edit::EditWindows::RenderCellInformationContent(*m_parent);
            }

            if (ImGui::CollapsingHeader("Brillouin Zone Plot")) {
                if (m_bzPlotUI) m_bzPlotUI->render();
            }

            if (ImGui::CollapsingHeader("Periodic Table")) {
                ui::build::BuildWindows::RenderPeriodicTableContent(*m_parent);
            }

            if (ImGui::CollapsingHeader("Crystal Templates")) {
                ui::build::BuildWindows::RenderCrystalTemplatesContent(*m_parent);
            }
        }

        ImGui::End();
        return;
    }

    // openWindow == nullptr 인 경우 (기존 동작 유지용)
    if (ImGui::Begin("Atoms Template")) {
        // placeholder
    }
    ImGui::End();
}

} // namespace atoms::ui
