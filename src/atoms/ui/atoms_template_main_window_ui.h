#pragma once

#include <memory>

// 전역 AtomsTemplate로 고정 (네임스페이스 불일치 방지)
class AtomsTemplate;

namespace ui::utilities {
class BZPlotUI;
} // namespace ui::utilities

namespace atoms::ui {

/**
 * @brief AtomsTemplate의 최상위 ImGui 창/레이아웃을 전담하는 UI 파사드.
 *
 * - ImGui::Begin/End, CollapsingHeader 등 레이아웃 관리
 * - 하위 UI 모듈(AtomEditorUI/BondUI/...) 호출
 *
 * NOTE:
 * - parent 타입을 ::AtomsTemplate* 로 고정하여
 *   (atoms::AtomsTemplate* vs ::AtomsTemplate*) 네임스페이스 불일치로 인한 빌드 블로커를 제거.
 */
class AtomsTemplateMainWindowUI {
public:
    explicit AtomsTemplateMainWindowUI(::AtomsTemplate* parent);
    ~AtomsTemplateMainWindowUI();

    AtomsTemplateMainWindowUI(const AtomsTemplateMainWindowUI&) = delete;
    AtomsTemplateMainWindowUI& operator=(const AtomsTemplateMainWindowUI&) = delete;
    AtomsTemplateMainWindowUI(AtomsTemplateMainWindowUI&&) = delete;
    AtomsTemplateMainWindowUI& operator=(AtomsTemplateMainWindowUI&&) = delete;

    /// 기존 AtomsTemplate::Render(...) 역할을 대체
    void render(bool* openWindow = nullptr);

private:
    ::AtomsTemplate* m_parent = nullptr;

    std::unique_ptr<::ui::utilities::BZPlotUI> m_bzPlotUI;
};

} // namespace atoms::ui
