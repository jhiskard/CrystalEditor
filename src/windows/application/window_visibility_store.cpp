/**
 * @file window_visibility_store.cpp
 * @brief Phase 3 기준 window_visibility.ini key 저장/복원을 구현한다.
 */

#include "window_visibility_store.h"

#include <fstream>
#include <string>

namespace windows::application {
namespace {

bool ParseVisibilityValue(const std::string& value, bool& outValue) {
    if (value == "1" || value == "true" || value == "TRUE") {
        outValue = true;
        return true;
    }
    if (value == "0" || value == "false" || value == "FALSE") {
        outValue = false;
        return true;
    }
    return false;
}

} // namespace

bool WindowVisibilityStore::Save(
    const char* filePath,
    const windows::domain::WindowState& windowState) {
    std::ofstream windowFile(filePath, std::ios::out | std::ios::trunc);
    if (!windowFile) {
        return false;
    }

    // Phase 4 계약 보존: legacy group key 이름과 split-window key 순서를 Phase 3와 동일하게 유지한다.
    windowFile << "viewer=" << (windowState.viewer ? 1 : 0) << "\n";
    windowFile << "model_tree=" << (windowState.modelTree ? 1 : 0) << "\n";
    windowFile << "crystal_builder=" << (windowState.AnyBuilderWindowVisible() ? 1 : 0) << "\n";
    windowFile << "crystal_editor=" << (windowState.AnyEditorWindowVisible() ? 1 : 0) << "\n";
    windowFile << "advanced_view=" << (windowState.AnyDataWindowVisible() ? 1 : 0) << "\n";

    windowFile << "periodic_table_window=" << (windowState.periodicTable ? 1 : 0) << "\n";
    windowFile << "crystal_templates_window=" << (windowState.crystalTemplates ? 1 : 0) << "\n";
    windowFile << "brillouin_zone_plot_window=" << (windowState.brillouinZonePlot ? 1 : 0) << "\n";
    windowFile << "lattice_plane_window=" << (windowState.latticePlane ? 1 : 0) << "\n";
    windowFile << "created_atoms_window=" << (windowState.createdAtoms ? 1 : 0) << "\n";
    windowFile << "bonds_management_window=" << (windowState.bondsManagement ? 1 : 0) << "\n";
    windowFile << "cell_information_window=" << (windowState.cellInformation ? 1 : 0) << "\n";
    windowFile << "charge_density_viewer_window=" << (windowState.chargeDensityViewer ? 1 : 0) << "\n";
    windowFile << "slice_viewer_window=" << (windowState.sliceViewer ? 1 : 0) << "\n";
    windowFile << "magnetization_arrow_viewer_window=" << (windowState.magnetizationArrowViewer ? 1 : 0) << "\n";
    return true;
}

bool WindowVisibilityStore::Load(
    const char* filePath,
    windows::domain::WindowState& windowState) {
    std::ifstream windowFile(filePath, std::ifstream::in);
    if (!windowFile) {
        return false;
    }

    std::string line;
    while (std::getline(windowFile, line)) {
        const std::size_t delimiterPos = line.find('=');
        if (delimiterPos == std::string::npos) {
            continue;
        }

        const std::string key = line.substr(0, delimiterPos);
        const std::string value = line.substr(delimiterPos + 1);
        bool parsedValue = false;
        if (!ParseVisibilityValue(value, parsedValue)) {
            continue;
        }

        if (key == "viewer") {
            windowState.viewer = parsedValue;
        }
        else if (key == "model_tree") {
            windowState.modelTree = parsedValue;
        }
        else if (key == "crystal_builder") {
            windowState.periodicTable = parsedValue;
            windowState.crystalTemplates = parsedValue;
            windowState.brillouinZonePlot = parsedValue;
        }
        else if (key == "crystal_editor") {
            windowState.createdAtoms = parsedValue;
            windowState.bondsManagement = parsedValue;
            windowState.cellInformation = parsedValue;
        }
        else if (key == "advanced_view") {
            windowState.chargeDensityViewer = parsedValue;
            windowState.sliceViewer = parsedValue;
        }
        else if (key == "periodic_table_window") {
            windowState.periodicTable = parsedValue;
        }
        else if (key == "crystal_templates_window") {
            windowState.crystalTemplates = parsedValue;
        }
        else if (key == "brillouin_zone_plot_window") {
            windowState.brillouinZonePlot = parsedValue;
        }
        else if (key == "lattice_plane_window") {
            windowState.latticePlane = parsedValue;
        }
        else if (key == "created_atoms_window") {
            windowState.createdAtoms = parsedValue;
        }
        else if (key == "bonds_management_window") {
            windowState.bondsManagement = parsedValue;
        }
        else if (key == "cell_information_window") {
            windowState.cellInformation = parsedValue;
        }
        else if (key == "charge_density_viewer_window") {
            windowState.chargeDensityViewer = parsedValue;
        }
        else if (key == "slice_viewer_window") {
            windowState.sliceViewer = parsedValue;
        }
        else if (key == "magnetization_arrow_viewer_window") {
            windowState.magnetizationArrowViewer = parsedValue;
        }
    }

    return true;
}

void WindowVisibilityStore::ApplyDefaultVisibility(windows::domain::WindowState& windowState) {
    windowState.ResetToDefaultVisibility();
}

} // namespace windows::application
