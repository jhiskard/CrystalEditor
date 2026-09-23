# Interface inventory after Phase 2

| Interface or domain type | File | Boundary note |
| --- | --- | --- |
| IRenderInvalidator | `src/viewer/application/render_invalidator.h` | No concrete viewer include. |
| ISceneActorGateway | `src/viewer/application/scene_actor_gateway.h` | VTK types are forward declared; no VTK header include. |
| IProgressReporter | `src/windows/application/progress_reporter.h` | Standard string only. |
| IWindowController | `src/windows/application/window_controller.h` | Depends on domain WindowId only. |
| WindowId | `src/windows/domain/window_id.h` | Domain enum only. |
| ISettingsStore | `src/settings/application/settings_store.h` | Standard optional/string only. |
| StructureExportFormat | `src/file/domain/structure_export_format.h` | Domain enum independent from FileLoader. |
| IFileDialog | `src/file/application/file_dialog.h` | No host-specific include. |
| IStructureImportService | `src/file/application/structure_import_service.h` | Standard string only. |
| IStructureExportService | `src/file/application/structure_export_service.h` | Depends on file domain enum only. |
