# Legacy adapter inventory after Phase 2

| Adapter | Implements | Concrete dependency location | Wiring status | Limitations |
| --- | --- | --- | --- | --- |
| LegacyVtkViewerAdapter | IRenderInvalidator, ISceneActorGateway | `legacy_vtk_viewer_adapter.cpp` includes `vtk_viewer.h` and calls `VtkViewer::Instance()` | Added, not wired into existing callers | Mirrors current VtkViewer actor/volume API. |
| LegacyAppWindowController | IWindowController, IProgressReporter | `legacy_app_window_controller.cpp` includes `app.h` and calls App public wrappers | Added, not wired into existing callers | Show supports PeriodicTable, CreatedAtoms, ChargeDensityViewer, SliceViewer, MagnetizationArrowViewer. Focus supports ChargeDensityViewer, SliceViewer, MagnetizationArrowViewer. Other WindowId values return false because App has no public wrapper in Phase 2. |
| LegacyFileLoaderAdapter | IFileDialog, IStructureImportService, IStructureExportService | `legacy_file_loader_adapter.cpp` includes `file_loader.h` and maps `StructureExportFormat` to `FileLoader::ExportFormat` | Added, not wired into existing callers | Keeps FileLoader import/export flow unchanged. |
