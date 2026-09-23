cmake_minimum_required(VERSION 3.13)

set(PROJECT_NAME "VTK-Workbench")
set(WINDOW_WIDTH 960)
set(WINDOW_HEIGHT 540)

# C++ 17
set(CMAKE_CXX_STANDARD 17)

option(WB_USE_PTHREADS "Build WASM with pthreads enabled" ON)
#option(WB_USE_PTHREADS "Build WASM with pthreads enabled" OFF)

# 64-bit WASM memory model
set(WB_WASM_MEMORY_FLAG "-sMEMORY64=1")
set(WB_PTHREAD_COMPILER_FLAG "")
if (WB_USE_PTHREADS)
  set(WB_PTHREAD_COMPILER_FLAG "-pthread")
endif ()

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${WB_WASM_MEMORY_FLAG} ${WB_PTHREAD_COMPILER_FLAG}")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${WB_WASM_MEMORY_FLAG} ${WB_PTHREAD_COMPILER_FLAG}")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${WB_WASM_MEMORY_FLAG} ${WB_PTHREAD_COMPILER_FLAG}")
# set(CMAKE_STATIC_LINKER_FLAGS "${CMAKE_STATIC_LINKER_FLAGS} ${WB_WASM_MEMORY_FLAG} ${WB_PTHREAD_COMPILER_FLAG}")

# Set project
project(${PROJECT_NAME})

# EMSCRIPTEN only
if (NOT EMSCRIPTEN)
  message("Skipping example: This needs to run inside an Emscripten build environment")
  return ()
endif ()

# Set VTK dependency
find_package(VTK
  COMPONENTS
    # FiltersSources      # VTK pipeline
    InteractionStyle    # Mouse handling
    RenderingOpenGL2    # For Rendering
    RenderingVolume
    RenderingVolumeOpenGL2
    # RenderingUI         # For SDL2 Window
    RenderingAnnotation
    FiltersFlowPaths
    InteractionWidgets  # For OrientationMarkerWidget
)

if (NOT VTK_FOUND)
  message("Skipping example: ${VTK_NOT_FOUND_MESSAGE}")
  return ()
endif ()

# ============================================================================
# Voro++ Configuration
# ============================================================================
set(VOROPP_DIR "${CMAKE_SOURCE_DIR}/webassembly/dependencies/voro++")
set(VOROPP_INCLUDE_DIR "${VOROPP_DIR}/include/voro++")
set(VOROPP_LIB_DIR "${VOROPP_DIR}/lib")
set(VOROPP_LIBRARY "${VOROPP_LIB_DIR}/libvoro++.a")

# ============================================================================
# spglib Configuration
# ============================================================================
# set(SPGLIB_DIR "${CMAKE_SOURCE_DIR}/webassembly/dependencies/spglib")
# set(SPGLIB_INCLUDE_DIR "${SPGLIB_DIR}/include")
# set(SPGLIB_LIB_DIR "${SPGLIB_DIR}/lib")
# set(SPGLIB_LIBRARY "${SPGLIB_LIB_DIR}/libsymspg.a")

# Set source files
add_executable(${PROJECT_NAME}
  webassembly/src/main.cpp

  # Phase 0 refactoring helpers keep build/host policy explicit while App UI is split.
  webassembly/src/platform/build_profile.h
  webassembly/src/platform/host_capabilities.h

  # Phase 1 refactoring: platform and file infrastructure adapters own host bridge code.
  webassembly/src/platform/vscode_webview_bridge.cpp
  webassembly/src/platform/vscode_webview_bridge.h
  webassembly/src/ui/menu/menu_visibility_policy.cpp
  webassembly/src/ui/menu/menu_visibility_policy.h
  webassembly/src/file/infrastructure/host_export_bridge.cpp
  webassembly/src/file/infrastructure/host_export_bridge.h
  webassembly/src/file/infrastructure/host_import_bridge.cpp
  webassembly/src/file/infrastructure/host_import_bridge.h

  # Phase 2 리팩터링: 아키텍처 골격 interface와 legacy adapter를 추가한다.
  webassembly/src/file/domain/structure_export_format.h
  webassembly/src/file/application/file_dialog.h
  webassembly/src/file/application/structure_import_service.h
  webassembly/src/file/application/structure_export_service.h
  webassembly/src/file/infrastructure/legacy_file_action_handlers.cpp
  webassembly/src/file/infrastructure/legacy_file_action_handlers.h
  webassembly/src/file/infrastructure/legacy_file_loader_adapter.cpp
  webassembly/src/file/infrastructure/legacy_file_loader_adapter.h
  webassembly/src/file/infrastructure/file_loader_runtime_adapter.cpp
  webassembly/src/file/infrastructure/file_loader_runtime_adapter.h
  webassembly/src/viewer/application/render_invalidator.h
  webassembly/src/viewer/application/camera_command.h
  webassembly/src/viewer/application/camera_state.h
  webassembly/src/common/picking_result.h
  webassembly/src/common/screen_rect.h
  webassembly/src/common/atom_scene_actions.h
  webassembly/src/common/model_tree_structure_actions.h
  webassembly/src/viewer/application/viewer_camera_gateway.h
  webassembly/src/viewer/application/viewer_camera_service.cpp
  webassembly/src/viewer/application/viewer_camera_service.h
  webassembly/src/viewer/application/viewer_input_dispatcher.cpp
  webassembly/src/viewer/application/viewer_input_dispatcher.h
  webassembly/src/viewer/application/viewer_gateway_factory.h
  webassembly/src/viewer/application/viewer_actions.cpp
  webassembly/src/viewer/application/viewer_actions.h
  webassembly/src/viewer/infrastructure/legacy_vtk_viewer_adapter.cpp
  webassembly/src/viewer/infrastructure/legacy_vtk_viewer_adapter.h
  webassembly/src/viewer/infrastructure/vtk_scene_gateway.h
  webassembly/src/viewer/infrastructure/vtk_scene_gateway_factory.cpp
  webassembly/src/viewer/infrastructure/vtk_scene_gateway_factory.h
  webassembly/src/viewer/infrastructure/vtk_viewer_runtime_adapter.cpp
  webassembly/src/viewer/infrastructure/vtk_viewer_runtime_adapter.h
  webassembly/src/viewer/infrastructure/viewer_gateway_factory.cpp
  webassembly/src/windows/domain/window_id.h
  webassembly/src/settings/application/settings_store.h

  # Phase 5 리팩터링: File import/export/dialog/routing 책임 분리, host/export 계약 보존.
  webassembly/src/file/domain/structure_file_kind.h
  webassembly/src/file/domain/import_request.h
  webassembly/src/file/domain/import_error.h
  webassembly/src/file/domain/export_request.h
  webassembly/src/file/application/file_actions.cpp
  webassembly/src/file/application/file_actions.h
  webassembly/src/file/application/file_format_registry.cpp
  webassembly/src/file/application/file_format_registry.h
  webassembly/src/file/application/structure_import_coordinator.cpp
  webassembly/src/file/application/structure_import_coordinator.h
  webassembly/src/file/application/structure_export_coordinator.cpp
  webassembly/src/file/application/structure_export_coordinator.h
  webassembly/src/file/application/structure_export_formatter.cpp
  webassembly/src/file/application/structure_export_formatter.h
  webassembly/src/file/infrastructure/legacy_structure_export_scene_gateway.cpp
  webassembly/src/file/infrastructure/legacy_structure_export_scene_gateway.h
  webassembly/src/ui/file/structure_import_dialogs.cpp
  webassembly/src/ui/file/structure_import_dialogs.h
  webassembly/src/ui/file/export_warning_dialog.cpp
  webassembly/src/ui/file/export_warning_dialog.h

  # Phase 6 리팩터링: Build/Edit menu, window, legacy gateway 책임 분리.
  webassembly/src/build/domain/build_section.h
  webassembly/src/build/domain/build_result.h
  webassembly/src/build/domain/bravais_lattice_command.h
  webassembly/src/build/application/build_atoms_gateway.h
  webassembly/src/build/application/build_gateway_factory.h
  webassembly/src/build/application/build_service.cpp
  webassembly/src/build/application/build_service.h
  webassembly/src/build/application/build_window_controller.cpp
  webassembly/src/build/application/build_window_controller.h
  webassembly/src/build/application/build_actions.cpp
  webassembly/src/build/application/build_actions.h
  webassembly/src/build/application/build_atoms_view_model.h
  webassembly/src/edit/domain/edit_section.h
  webassembly/src/edit/domain/edit_result.h
  webassembly/src/edit/domain/atom_edit_command.h
  webassembly/src/edit/domain/bond_edit_command.h
  webassembly/src/edit/domain/cell_edit_command.h
  webassembly/src/edit/application/edit_atoms_gateway.h
  webassembly/src/edit/application/edit_gateway_factory.h
  webassembly/src/edit/application/atom_edit_service.cpp
  webassembly/src/edit/application/atom_edit_service.h
  webassembly/src/edit/application/bond_edit_service.cpp
  webassembly/src/edit/application/bond_edit_service.h
  webassembly/src/edit/application/cell_edit_service.cpp
  webassembly/src/edit/application/cell_edit_service.h
  webassembly/src/edit/application/edit_window_controller.cpp
  webassembly/src/edit/application/edit_window_controller.h
  webassembly/src/edit/application/edit_actions.cpp
  webassembly/src/edit/application/edit_actions.h
  webassembly/src/edit/application/atom_edit_view_model.h
  webassembly/src/edit/application/bond_edit_view_model.h
  webassembly/src/edit/application/cell_edit_view_model.h

  # Phase 7 책임 분리: Measurement domain/application/infrastructure/UI 경계를 빌드 대상에 포함한다.
  webassembly/src/measurement/domain/measurement_mode.cpp
  webassembly/src/measurement/domain/measurement_mode.h
  webassembly/src/measurement/domain/measurement_type.cpp
  webassembly/src/measurement/domain/measurement_type.h
  webassembly/src/measurement/domain/measurement_item.h
  webassembly/src/measurement/domain/measurement_style.h
  webassembly/src/measurement/domain/measurement_geometry.h
  webassembly/src/measurement/domain/measurement_calculator.cpp
  webassembly/src/measurement/domain/measurement_calculator.h
  webassembly/src/measurement/application/measurement_scene_gateway.h
  webassembly/src/measurement/application/measurement_service.cpp
  webassembly/src/measurement/application/measurement_service.h
  webassembly/src/measurement/application/measurement_actions.cpp
  webassembly/src/measurement/application/measurement_actions.h
  webassembly/src/measurement/infrastructure/atoms_scene_measurement_gateway.cpp
  webassembly/src/measurement/infrastructure/atoms_scene_measurement_gateway.h
  webassembly/src/measurement/infrastructure/vtk_measurement_actor_factory.cpp
  webassembly/src/measurement/infrastructure/vtk_measurement_actor_factory.h
  webassembly/src/measurement/infrastructure/vtk_measurement_overlay_renderer.cpp
  webassembly/src/measurement/infrastructure/vtk_measurement_overlay_renderer.h
  webassembly/src/measurement/infrastructure/vtk_measurement_overlay_session.cpp
  webassembly/src/measurement/infrastructure/vtk_measurement_overlay_session.h
  webassembly/src/ui/measurement/measurement_menu_mapper.cpp
  webassembly/src/ui/measurement/measurement_menu_mapper.h
  webassembly/src/ui/measurement/measurement_overlay_panel.cpp
  webassembly/src/ui/measurement/measurement_overlay_panel.h

  # Phase 8 책임 분리: Data domain/application/infrastructure/UI 경계를 빌드 대상에 포함한다.
  webassembly/src/data/domain/data_menu_request.h
  webassembly/src/data/domain/charge_density_grid.h
  webassembly/src/data/domain/grid_data_entry.h
  webassembly/src/data/domain/grid_display_settings.h
  webassembly/src/data/domain/slice_display_settings.h
  webassembly/src/data/domain/magnetization_arrow_item.h
  webassembly/src/data/domain/volume_display_settings.h
  webassembly/src/data/application/data_atoms_gateway.h
  webassembly/src/data/application/data_gateway_factory.h
  webassembly/src/data/application/data_window_controller.cpp
  webassembly/src/data/application/data_window_controller.h
  webassembly/src/data/application/charge_density_service.cpp
  webassembly/src/data/application/charge_density_service.h
  webassembly/src/data/application/slice_view_service.cpp
  webassembly/src/data/application/slice_view_service.h
  webassembly/src/data/application/magnetization_arrow_service.cpp
  webassembly/src/data/application/magnetization_arrow_service.h
  webassembly/src/data/application/charge_density_window_controller.h
  webassembly/src/data/application/data_actions.cpp
  webassembly/src/data/application/data_actions.h
  webassembly/src/data/infrastructure/data_gateway_factory.cpp
  webassembly/src/data/infrastructure/charge_density_window_controller.cpp
  webassembly/src/data/infrastructure/atoms_scene_data_gateway.cpp
  webassembly/src/data/infrastructure/atoms_scene_data_gateway.h
  webassembly/src/data/infrastructure/charge_density_renderer.cpp
  webassembly/src/data/infrastructure/charge_density_renderer.h
  webassembly/src/data/infrastructure/slice_png_export_bridge.cpp
  webassembly/src/data/infrastructure/slice_png_export_bridge.h
  webassembly/src/data/infrastructure/magnetization_arrow_renderer.cpp
  webassembly/src/data/infrastructure/magnetization_arrow_renderer.h
  webassembly/src/ui/data/data_menu_mapper.cpp
  webassembly/src/ui/data/data_menu_mapper.h
  webassembly/src/ui/data/charge_density_toolbar_panel.cpp
  webassembly/src/ui/data/charge_density_toolbar_panel.h
  webassembly/src/ui/data/charge_density_window.cpp
  webassembly/src/ui/data/charge_density_window.h
  webassembly/src/mesh/application/mesh_volume_settings_gateway.h
  webassembly/src/mesh/application/volume_display_settings_service.cpp
  webassembly/src/mesh/application/volume_display_settings_service.h
  webassembly/src/mesh/infrastructure/legacy_mesh_volume_settings_gateway.cpp
  webassembly/src/mesh/infrastructure/legacy_mesh_volume_settings_gateway.h

  # Phase 9 책임 분리: Utilities/BZ domain/application/infrastructure/UI 경계를 빌드 대상에 포함한다.
  webassembly/src/utilities/application/utilities_menu_request.h
  webassembly/src/utilities/brillouin_zone/brillouin_zone_options.h
  webassembly/src/utilities/brillouin_zone/brillouin_zone_mode_state.h
  webassembly/src/utilities/brillouin_zone/brillouin_zone_cell_info.h
  webassembly/src/utilities/brillouin_zone/brillouin_zone_calculator.cpp
  webassembly/src/utilities/brillouin_zone/brillouin_zone_calculator.h
  webassembly/src/utilities/brillouin_zone/special_points.h
  webassembly/src/utilities/application/brillouin_zone_controller.cpp
  webassembly/src/utilities/application/brillouin_zone_controller.h
  webassembly/src/utilities/application/brillouin_zone_scene_gateway.h
  webassembly/src/utilities/application/brillouin_zone_visibility_gateway.h
  webassembly/src/utilities/application/utilities_scene_gateway.h
  webassembly/src/utilities/application/brillouin_zone_service.cpp
  webassembly/src/utilities/application/brillouin_zone_service.h
  webassembly/src/utilities/application/utilities_window_controller.cpp
  webassembly/src/utilities/application/utilities_window_controller.h
  webassembly/src/utilities/application/utilities_gateway_factory.h
  webassembly/src/utilities/application/utilities_actions.cpp
  webassembly/src/utilities/application/utilities_actions.h
  webassembly/src/utilities/brillouin_zone/atoms_scene_utilities_gateway.cpp
  webassembly/src/utilities/brillouin_zone/atoms_scene_utilities_gateway.h
  webassembly/src/utilities/brillouin_zone/utilities_gateway_factory.cpp
  webassembly/src/utilities/brillouin_zone/vtk_brillouin_zone_plot_session.cpp
  webassembly/src/utilities/brillouin_zone/vtk_brillouin_zone_plot_session.h
  webassembly/src/utilities/lattice_plane/lattice_plane.cpp
  webassembly/src/utilities/lattice_plane/lattice_plane.h
  webassembly/src/utilities/lattice_plane/vtk_lattice_plane_session.cpp
  webassembly/src/utilities/lattice_plane/vtk_lattice_plane_session.h
  webassembly/src/ui/utilities/utilities_menu_mapper.cpp
  webassembly/src/ui/utilities/utilities_menu_mapper.h
  webassembly/src/ui/utilities/bz_plot_ui.cpp
  webassembly/src/ui/utilities/bz_plot_ui.h
  webassembly/src/ui/utilities/lattice_plane_ui.cpp
  webassembly/src/ui/utilities/lattice_plane_ui.h

  webassembly/src/ui/build/build_windows.cpp
  webassembly/src/ui/build/build_windows.h
  webassembly/src/ui/edit/edit_windows.cpp
  webassembly/src/ui/edit/edit_windows.h

  # Phase 4 리팩터링: App UI shell, menu, dialogs, window state, layout/focus, settings 책임 분리.
  webassembly/src/ui/menu/main_menu_bar.cpp
  webassembly/src/ui/menu/main_menu_bar.h
  webassembly/src/ui/widgets/ui_metrics.cpp
  webassembly/src/ui/widgets/ui_metrics.h
  webassembly/src/ui/dialogs/about_dialog.cpp
  webassembly/src/ui/dialogs/about_dialog.h
  webassembly/src/ui/dialogs/progress_popup.cpp
  webassembly/src/ui/dialogs/progress_popup.h
  webassembly/src/ui/app_shell/app_runtime.cpp
  webassembly/src/ui/app_shell/app_runtime.h
  webassembly/src/ui/app_shell/dockspace_shell.cpp
  webassembly/src/ui/app_shell/dockspace_shell.h
  webassembly/src/ui/app_shell/focus_shell.cpp
  webassembly/src/ui/app_shell/focus_shell.h
  webassembly/src/ui/app_shell/layout_preset_shell.cpp
  webassembly/src/ui/app_shell/layout_preset_shell.h
  webassembly/src/ui/app_shell/layout_bar.cpp
  webassembly/src/ui/app_shell/layout_bar.h
  webassembly/src/windows/domain/window_state.h
  webassembly/src/windows/application/focus_service.cpp
  webassembly/src/windows/application/focus_service.h
  webassembly/src/windows/application/layout_preset_service.cpp
  webassembly/src/windows/application/layout_preset_service.h
  webassembly/src/windows/application/window_visibility_store.cpp
  webassembly/src/windows/application/window_visibility_store.h
  webassembly/src/settings/application/default_ui_settings_provider.cpp
  webassembly/src/settings/application/default_ui_settings_provider.h

  webassembly/src/viewer/infrastructure/mouse_interactor_style.cpp  webassembly/src/viewer/infrastructure/mouse_interactor_style.h
  webassembly/src/ui/fonts/font_manager.cpp   webassembly/src/ui/fonts/font_manager.h
  webassembly/src/bind_function.cpp
  webassembly/src/mesh/domain/lcrs_tree.cpp                         webassembly/src/mesh/domain/lcrs_tree.h
  webassembly/src/mesh/domain/volume_render_settings.h
  webassembly/src/mesh/infrastructure/mesh.cpp                      webassembly/src/mesh/infrastructure/mesh.h
  webassembly/src/mesh/infrastructure/mesh_scene_runtime.cpp        webassembly/src/mesh/infrastructure/mesh_scene_runtime.h
  webassembly/src/mesh/application/mesh_manager.cpp                 webassembly/src/mesh/application/mesh_manager.h
  webassembly/src/mesh/application/mesh_ui_actions.h
  webassembly/src/mesh/infrastructure/mesh_ui_actions.cpp
  webassembly/src/ui/windows/model_tree_window.cpp                  webassembly/src/ui/windows/model_tree_window.h
  webassembly/src/ui/widgets/custom_ui.cpp    webassembly/src/ui/widgets/custom_ui.h
  webassembly/src/ui/widgets/image.cpp        webassembly/src/ui/widgets/image.h
  webassembly/src/ui/widgets/texture.cpp      webassembly/src/ui/widgets/texture.h
  webassembly/src/ui/viewer/toolbar.cpp       webassembly/src/ui/viewer/toolbar.h
  webassembly/src/ui/viewer/viewer_window.cpp webassembly/src/ui/viewer/viewer_window.h
  webassembly/src/ui/windows/mesh_detail_window.cpp                 webassembly/src/ui/windows/mesh_detail_window.h
  webassembly/src/mesh/infrastructure/unv_reader.cpp              webassembly/src/mesh/infrastructure/unv_reader.h
  webassembly/src/common/string_utils.cpp     webassembly/src/common/string_utils.h
  webassembly/src/common/colormap.cpp         webassembly/src/common/colormap.h
  webassembly/src/mesh/infrastructure/mesh_group.cpp                webassembly/src/mesh/infrastructure/mesh_group.h
  webassembly/src/ui/windows/mesh_group_detail_window.cpp           webassembly/src/ui/windows/mesh_group_detail_window.h

  # Atoms
  webassembly/src/atoms/infrastructure/atoms_scene_runtime.cpp
  webassembly/src/atoms/infrastructure/atoms_scene_runtime.h
  webassembly/src/atoms/infrastructure/atom_scene_actions.cpp
  webassembly/src/atoms/infrastructure/model_tree_structure_actions.cpp
  webassembly/src/atoms/infrastructure/build_atoms_view_model.cpp
  webassembly/src/atoms/infrastructure/atom_edit_view_model.cpp
  webassembly/src/atoms/infrastructure/bond_edit_view_model.cpp
  webassembly/src/atoms/infrastructure/cell_edit_view_model.cpp
  webassembly/src/atoms/infrastructure/batch_update_system.cpp 
  webassembly/src/atoms/infrastructure/batch_update_system.h 
  webassembly/src/atoms/infrastructure/bond_renderer.cpp
  webassembly/src/atoms/infrastructure/bond_renderer.h
  webassembly/src/atoms/infrastructure/build_gateway_factory.cpp
  webassembly/src/atoms/infrastructure/edit_gateway_factory.cpp
  webassembly/src/atoms/infrastructure/atoms_scene_build_gateway.cpp
  webassembly/src/atoms/infrastructure/atoms_scene_build_gateway.h
  webassembly/src/atoms/infrastructure/atoms_scene_edit_gateway.cpp
  webassembly/src/atoms/infrastructure/atoms_scene_edit_gateway.h
  webassembly/src/atoms/infrastructure/vtk_renderer.cpp 
  webassembly/src/atoms/infrastructure/vtk_renderer.h 
  webassembly/src/atoms/infrastructure/file_io_manager.cpp 
  webassembly/src/atoms/infrastructure/file_io_manager.h 
  webassembly/src/atoms/infrastructure/atom_manager.cpp
  webassembly/src/atoms/infrastructure/atom_manager.h
  webassembly/src/atoms/domain/atom_domain_runtime_port.h
  webassembly/src/atoms/infrastructure/bond_manager.cpp
  webassembly/src/atoms/infrastructure/bond_manager.h
  webassembly/src/atoms/infrastructure/cell_manager.cpp
  webassembly/src/atoms/infrastructure/cell_manager.h
  webassembly/src/atoms/domain/element_database.cpp 
  webassembly/src/atoms/domain/element_database.h 
  webassembly/src/atoms/domain/structure_registry.cpp
  webassembly/src/atoms/domain/structure_registry.h
  webassembly/src/atoms/domain/surrounding_atom_manager.cpp
  webassembly/src/atoms/domain/surrounding_atom_manager.h
  webassembly/src/atoms/domain/crystal_system.cpp
  webassembly/src/atoms/domain/crystal_system.h
  webassembly/src/atoms/domain/crystal_structure.cpp
  webassembly/src/atoms/domain/crystal_structure.h
  webassembly/src/atoms/domain/color.h 
  webassembly/src/ui/build/periodic_table_ui.cpp
  webassembly/src/ui/build/periodic_table_ui.h
  webassembly/src/ui/widgets/ui_color_utils.h
  webassembly/src/ui/build/bravais_lattice_ui.cpp
  webassembly/src/ui/build/bravais_lattice_ui.h
  webassembly/src/ui/edit/atom_editor_ui.cpp
  webassembly/src/ui/edit/atom_editor_ui.h
  webassembly/src/ui/edit/bond_ui.cpp
  webassembly/src/ui/edit/bond_ui.h
  webassembly/src/ui/edit/cell_info_ui.cpp
  webassembly/src/ui/edit/cell_info_ui.h
  # Charge Density 관련 파일 추가
  webassembly/src/atoms/infrastructure/chgcar_parser.cpp
  webassembly/src/atoms/domain/charge_density.cpp
  # Charge Density 관련 파일 추가 v2 260617
  # POSCAR / VASP parser
  webassembly/src/atoms/infrastructure/vasp_structure_parser.cpp
  webassembly/src/atoms/infrastructure/poscar_parser.cpp
  # xsf bug fix & add iso value func. button v0.0.4 260706
  webassembly/src/atoms/infrastructure/fdf_structure_parser.cpp
  webassembly/src/atoms/infrastructure/fdf_structure_parser.h
)

# Add dependencies
set(DEP_INCLUDE_DIR)
set(DEP_LIB_DIR)
set(DEP_LIBS)

include(Dependency.cmake)

target_include_directories(${PROJECT_NAME}
  PRIVATE
    ${CMAKE_SOURCE_DIR}/webassembly/src
    ${CMAKE_SOURCE_DIR}/webassembly/src/viewer/infrastructure
    ${DEP_INCLUDE_DIR}
    ${VOROPP_INCLUDE_DIR}
    # ${SPGLIB_INCLUDE_DIR}
)
target_link_directories(${PROJECT_NAME}
  PRIVATE
    ${DEP_LIB_DIR}
    # ${SPGLIB_LIBRARY}
)
target_link_libraries(${PROJECT_NAME}
  PRIVATE
    ${DEP_LIBS}
    ${VTK_LIBRARIES}
    ${VOROPP_LIBRARY}
    ${CMAKE_SOURCE_DIR}/webassembly/dependencies/VTK/Release/lib/libvtkRenderingVolumeOpenGL2.a
)

# Declare emscripten option variables
set(EMSCRIPTEN_COMPILE_OPTIONS)
set(EMSCRIPTEN_LINK_OPTIONS)
set(EMSCRIPTEN_OPTIMIZATIONS)
set(EMSCRIPTEN_DEBUG_OPTIONS)

list(APPEND EMSCRIPTEN_COMPILE_OPTIONS
  "SHELL:-flto"
)

if (WB_USE_PTHREADS)
  list(APPEND EMSCRIPTEN_COMPILE_OPTIONS
    "SHELL:-sSHARED_MEMORY=1"
  )
endif ()

list(APPEND EMSCRIPTEN_LINK_OPTIONS
  "SHELL:--bind"
  "SHELL:-lidbfs.js"                # IndexedDB file system support
  "SHELL:-lworkerfs.js"             # Worker file system support
  "SHELL:-sWASM=1"
  "SHELL:-sENVIRONMENT=web,worker"
  "SHELL:-sUSE_WEBGL2=1"
  "SHELL:-sUSE_GLFW=3"
  "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/webassembly/resources/@/resources/"
  # "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/webassembly/src/imgui.ini@/defaults/imgui.ini"
  "SHELL:-sINITIAL_MEMORY=256MB"
  "SHELL:-sALLOW_MEMORY_GROWTH=1"
  "SHELL:-sMAXIMUM_MEMORY=16GB"
  "SHELL:-sNO_EXIT_RUNTIME=1"
  "SHELL:-sWASM_BIGINT=1"           # Use BigInt for 64-bit integers
  "SHELL:-sSTACK_SIZE=1MB"          # Default stack size is 64KB.
  "SHELL:-flto"                     # Link time optimization
)

if (WB_USE_PTHREADS)
  # Phase 3 계약 보호: web build는 Next.js workbench의 createViewer bootstrap을 유지한다.
  # public host bootstrap에 callMain을 추가하지 않고 FS/WORKERFS runtime method만 export한다.
  list(APPEND EMSCRIPTEN_LINK_OPTIONS
    "SHELL:-sUSE_PTHREADS=1"
    "SHELL:-sPTHREAD_POOL_SIZE=5"
    "SHELL:-Wno-pthreads-mem-growth"
    "SHELL:-sSHARED_MEMORY=1"
    "SHELL:-sEXPORTED_FUNCTIONS=['_main','_malloc','_free']" # old version before vscode    
    "SHELL:-sEXPORTED_RUNTIME_METHODS=['FS','WORKERFS']" # old version before vscode
    "SHELL:-sMODULARIZE=1" # SHOULD keep @ multiple threads build
    "SHELL:-sEXPORT_NAME='createViewer'"  # SHOULD keep @ multiple threads build
  )
else ()
  # Phase 3 계약 보호: vscode build는 non-modular callMain bootstrap과
  # VSCode/WebView host가 호출하는 _onBrowserResize export 이름을 유지한다.
  list(APPEND EMSCRIPTEN_LINK_OPTIONS
    "SHELL:-sUSE_PTHREADS=0"
    "SHELL:-sEXPORTED_FUNCTIONS=_main,_malloc,_free,_onBrowserResize" #for vscode    
    "SHELL:-sEXPORTED_RUNTIME_METHODS=FS,WORKERFS,callMain" # for vscode
  )
endif ()

target_compile_definitions(${PROJECT_NAME}
  PRIVATE
    WINDOW_NAME="${WINDOW_NAME}"
    WINDOW_WIDTH=${WINDOW_WIDTH}
    WINDOW_HEIGHT=${WINDOW_HEIGHT}
    SHOW_IMGUI_DEMO  # Show ImGui demo window. Comment this for production build
    # SHOW_FONT_ICONS  # Show font icons. Comment this for production build
)

if (WB_USE_PTHREADS)
  target_compile_definitions(${PROJECT_NAME}
    PRIVATE
      WB_USE_PTHREADS=1
      WB_VSCODE_EXTENSION=0
  )
else ()
  target_compile_definitions(${PROJECT_NAME}
    PRIVATE
      WB_USE_PTHREADS=0
      WB_VSCODE_EXTENSION=1
  )
endif ()

if (CMAKE_BUILD_TYPE STREQUAL "Release")
  message(STATUS "Build type: Release mode")
  list(APPEND EMSCRIPTEN_OPTIMIZATIONS "-O3")
  list(APPEND EMSCRIPTEN_DEBUG_OPTIONS "-g0")
  # list(APPEND EMSCRIPTEN_LINK_OPTIONS
  #   "SHELL:--memoryprofiler"  # If this option turns on, resizing does not work properly.
  # )
elseif (CMAKE_BUILD_TYPE STREQUAL "Debug")
  message(STATUS "Build type: Debug mode")
  list(APPEND EMSCRIPTEN_OPTIMIZATIONS "-O0")
  list(APPEND EMSCRIPTEN_DEBUG_OPTIONS "-g3")
  list(APPEND EMSCRIPTEN_LINK_OPTIONS
    "SHELL:-sASSERTIONS=1"
    # "SHELL:--memoryprofiler"  # If this option turns on, resizing does not work properly.
    "SHELL:-sSAFE_HEAP=0"
  )
  target_compile_definitions(${PROJECT_NAME}
    PRIVATE
      DEBUG_BUILD
  )
endif()

target_compile_options(${PROJECT_NAME}
  PRIVATE
    ${EMSCRIPTEN_COMPILE_OPTIONS}
    ${EMSCRIPTEN_OPTIMIZATIONS}
    ${EMSCRIPTEN_DEBUG_OPTIONS}
)

target_link_options(${PROJECT_NAME}
  PRIVATE
    ${EMSCRIPTEN_LINK_OPTIONS}
    ${EMSCRIPTEN_OPTIMIZATIONS}
    ${EMSCRIPTEN_DEBUG_OPTIONS}
)

# Copy wasm files to public folder
if (EMSCRIPTEN)
  install(
    FILES
      ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.data
      ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.wasm
      ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.js
    DESTINATION "${CMAKE_SOURCE_DIR}/public/wasm"
  ) 
endif()

# if DEP_LIST is not empty, add dependencies
if (DEP_LIST)
  add_dependencies(${PROJECT_NAME} ${DEP_LIST})
endif()

# VTK modules initialization
vtk_module_autoinit(
  TARGETS ${PROJECT_NAME}
  MODULES ${VTK_LIBRARIES}
)
