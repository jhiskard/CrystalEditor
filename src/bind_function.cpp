#include "ui/app_shell/app_runtime.h"
#include "file/infrastructure/file_loader_runtime_adapter.h"
#include "mesh/application/mesh_manager.h"

// Emscripten
#include <emscripten/bind.h>

#include <cstdint>
#include <string>

namespace {
namespace host_api {

void InitIdbfs() {
    App::InitIdbfs();
}

void SaveImGuiIniFile() {
    App::SaveImGuiIniFile();
}

void LoadImGuiIniFile() {
    App::LoadImGuiIniFile();
}

void LoadArrayBuffer(const std::string& fileName, bool deleteFile) {
    FileLoader::LoadArrayBuffer(fileName, deleteFile);
}

void LoadChgcarFile(const std::string& fileName) {
    FileLoader::LoadChgcarFile(fileName);
}

void HandleXSFGridFile(const std::string& fileName) {
    FileLoader::HandleXSFGridFile(fileName);
}

void HandleStructureFile(const std::string& fileName) {
    FileLoader::HandleStructureFile(fileName);
}

#ifdef DEBUG_BUILD
void PrintMeshTree() {
    MeshManager::PrintMeshTree();
}
#endif

void WriteChunk(
    const std::string& fileName,
    int32_t offset,
    uintptr_t data,
    int32_t length
) {
    FileLoader::WriteChunk(fileName, offset, data, length);
}

void CloseFile(const std::string& fileName) {
    FileLoader::CloseFile(fileName);
}

void ProcessFileInBackground(const std::string& fileName, bool deleteFile) {
    FileLoader::ProcessFileInBackground(fileName, deleteFile);
}

void ShowProgressPopup(bool show) {
    App::ShowProgressPopup(show);
}

void SetProgressPopupText(const std::string& title, const std::string& text) {
    App::SetProgressPopupText(title, text);
}

} // namespace host_api
} // namespace

EMSCRIPTEN_BINDINGS(Constant) {
    emscripten::function("initIdbfs", &host_api::InitIdbfs);
    emscripten::function("saveImGuiIniFile", &host_api::SaveImGuiIniFile);
    emscripten::function("loadImGuiIniFile", &host_api::LoadImGuiIniFile);
    emscripten::function("loadArrayBuffer", &host_api::LoadArrayBuffer);
    // CHGCAR 파일 로더 바인딩
    emscripten::function("loadChgcarFile", &host_api::LoadChgcarFile);
    // XSF 그리드 파일 핸들러 바인딩
    emscripten::function("handleXSFGridFile", &host_api::HandleXSFGridFile);
    emscripten::function("handleStructureFile", &host_api::HandleStructureFile);
#ifdef DEBUG_BUILD
    emscripten::function("printMeshTree", &host_api::PrintMeshTree);
#endif
    emscripten::function("writeChunk", &host_api::WriteChunk);
    emscripten::function("closeFile", &host_api::CloseFile);
    emscripten::function("processFileInBackground", &host_api::ProcessFileInBackground);
    emscripten::function("showProgressPopup", &host_api::ShowProgressPopup);
    emscripten::function("setProgressPopupText", &host_api::SetProgressPopupText);
}
