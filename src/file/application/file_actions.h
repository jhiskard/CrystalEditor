/**
 * @file file_actions.h
 * @brief File menu에서 호출할 application facade를 선언한다.
 *
 * @details Phase 5 책임 분리: `ui::menu::MainMenuBar`와 `App` 메뉴 wiring이 legacy
 * FileLoader singleton을 직접 알지 않도록 File 기능 entry를 작게 모은다.
 */
#pragma once

#include "../domain/structure_export_format.h"

#include <functional>

namespace file::application {

/**
 * @brief File action facade가 호출할 application-level handler 묶음.
 */
struct FileActionHandlers {
    std::function<void()> requestOpenStructureImport;
    std::function<void(file::domain::StructureExportFormat)> exportStructure;
    std::function<void()> integrateXsf;
    std::function<void()> renderFileDialogs;
};

/**
 * @brief File menu action facade.
 */
class FileActions {
public:
    /**
     * @brief composition root 또는 infrastructure adapter가 concrete handler를 설치한다.
     */
    static void Configure(FileActionHandlers handlers);

    /**
     * @brief browser/host structure import 요청을 시작한다.
     */
    static void OpenStructureFile();

    /**
     * @brief 현재 단일 structure를 XSF text로 export한다.
     */
    static void ExportXsf();

    /**
     * @brief 현재 단일 structure를 CIF text로 export한다.
     */
    static void ExportCif();

    /**
     * @brief 현재 단일 structure를 MOL text로 export한다.
     */
    static void ExportMol();

    /**
     * @brief 현재 단일 structure를 XSF text로 만들어 integrate bridge로 보낸다.
     */
    static void IntegrateXsf();

    /**
     * @brief File import/export 관련 modal dialog를 렌더링한다.
     *
     * @note Phase 5 계약 보존: render frame 순서는 App 기존 위치를 유지하고,
     * 실제 ImGui popup drawing은 ui/file renderer가 담당한다.
     */
    static void RenderFileDialogs();
};

/**
 * @brief default runtime file action handlers를 설치한다.
 *
 * @details UI app shell은 application entry만 호출하고, concrete legacy
 * FileLoader 연결은 infrastructure translation unit이 소유한다.
 */
void InstallDefaultFileActionHandlers();

} // namespace file::application
