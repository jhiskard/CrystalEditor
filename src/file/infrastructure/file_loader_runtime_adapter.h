/**
 * @file file_loader_runtime_adapter.h
 * @brief CrystalViewer의 legacy 파일 facade와 embind 호환 entry를 선언한다.
 *
 * @details Phase 5 책임 분리 후 FileLoader는 App/embind 호환 facade와 parser apply callback
 * glue를 유지한다. File menu action은 file/application/FileActions로, structure dialog host 호출은
 * file/infrastructure로, format 판별과 import 요청 결정은 file/application으로, popup 렌더링은
 * ui/file로, export text 생성과 host 전달은 file/application 및 file/infrastructure로 분리된다.
 * 대형 mesh streaming과 parser thread slot, replace import rollback snapshot은 기존 public API와
 * runtime callback 계약 보존을 위해 이 facade 안에 남긴다.
 *
 * @warning 파일 로딩 경로를 수정할 때는 bind_function.cpp의 embind 이름, app/workbench/page.tsx의
 * WASM FS 적재 흐름, progress popup, background thread에서 main runtime thread로 돌아오는 apply
 * callback, replace transaction rollback을 함께 확인해야 한다.
 */
#pragma once

#include "macro/singleton_macro.h"
#include "atoms/infrastructure/file_io_manager.h"

// Standard library
#include <memory>
#include <string>
#include <unordered_map>
#include <thread>
#include <vector>

// VTK
#include <vtkSmartPointer.h>

class vtkObject;
class vtkCallbackCommand;
class Mesh;

/**
 * @brief 파일 import/export public API와 legacy parser apply 상태를 보존하는 singleton.
 *
 * @details 브라우저 file input 또는 JS에서 넘긴 MemFS 파일명을 받아 일반 mesh 파일과 atomistic
 * structure 파일을 서로 다른 파이프라인으로 분기한다. Phase 5에서 menu facade, format registry,
 * import coordinator, export coordinator, ui/file popup renderer가 분리되었고, 이 singleton은
 * embind 이름과 main runtime thread Apply... callback ownership을 보존한다.
 *
 * @note 포맷별 문법 파싱, atom/bond/cell 생성, VTK primitive 생성의 최종 책임은 각각 parser,
 * AtomsSceneRuntime, MeshManager, VtkViewer에 있다.
 * @warning 새 파일 포맷이나 JS 노출 API를 추가하면 routeStructureFileInBackground(),
 * process...InBackground(), Apply...ParseResult(), bind_function.cpp, TypeScript VtkModule 타입을
 * 함께 맞춰야 한다.
 */
class FileLoader {
    DECLARE_SINGLETON(FileLoader)

public:
    /**
     * @brief 현재 structure를 text로 내보낼 때 사용할 export format.
     *
     * @details embind/menu compatibility 때문에 이름을 유지한다. 내부에서는
     * file::domain::StructureExportFormat으로 변환한 뒤 application coordinator에 위임한다.
     */
    enum class ExportFormat {
        XSF, ///< XCrySDen Structure File text.
        CIF, ///< Crystallographic Information File text.
        MOL ///< MDL MOL V2000 text.
    };

    /**
     * @brief 일반 mesh 파일(.vtk/.vtu/.unv)을 고르는 browser file input을 연다.
     *
     * @param[in] useMainThread true이면 JS callback에서 즉시 LoadArrayBuffer()를 호출하고,
     * false이면 processFileInBackground()를 통해 pthread 빌드에서 background loading을 시도한다.
     *
     * @pre Emscripten module과 VtkModule.FS가 준비되어 있어야 한다.
     * @post 선택된 파일은 MemFS root에 생성되고 mesh loading 경로로 전달된다.
     */
    void OpenFileBrowser(bool useMainThread = true);

    /**
     * @brief File System Access API를 사용해 일반 mesh 파일을 chunk 단위로 읽는다.
     *
     * @param[in] useMainThread true이면 close 후 즉시 LoadArrayBuffer()를 호출하고,
     * false이면 processFileInBackground()로 전달한다.
     *
     * @details 큰 `.vtk/.vtu/.unv` 파일을 JS heap에 한 번에 올리지 않고 WriteChunk()로 streaming
     * 저장한 뒤 일반 mesh loader 경로를 재사용한다.
     */
    void OpenFileStreamingBrowser(bool useMainThread = true);

    /**
     * @brief 구조 파일 import를 요청하고 기존 scene이 있으면 교체 확인 popup을 예약한다.
     *
     * @post scene이 비어 있으면 OpenStructureFileBrowser()가 바로 호출되고, scene 데이터가 있으면
     * m_ShowStructureReplacePopup이 설정된다.
     * @note Phase 5 계약 보존: 결정 흐름은 file::application::StructureImportCoordinator에 위임한다.
     */
    void RequestOpenStructureImport();

    /**
     * @brief 구조 파일용 browser file input을 열고 선택 파일을 handleStructureFile()로 전달한다.
     *
     * @details accept filter를 비워 CHGCAR, POSCAR, CONTCAR처럼 확장자가 없거나 파일명 관례로
     * 구분되는 파일도 선택할 수 있게 한다.
     */
    void OpenStructureFileBrowser();

    /**
     * @brief XSF 구조 파일을 선택하는 legacy browser entry를 연다.
     *
     * @note 현재 통합 구조 import의 주 경로는 HandleStructureFile()이며, 이 함수는 XSF 전용
     * UI 흐름을 유지하기 위한 보조 entry이다.
     */
    void OpenXSFFileBrowser();

    /**
     * @brief XSF DATAGRID_3D 파일을 선택하는 browser file input을 연다.
     *
     * @post 선택 파일은 MemFS에 생성되고 HandleXSFGridFile()로 전달된다.
     */
    void OpenXSFGridFileBrowser();

    /**
     * @brief MemFS에 올라간 일반 mesh 파일 또는 XSF 파일을 읽는다.
     *
     * @param[in] fileName MemFS root 기준 파일명.
     * @param[in] deleteFile true이면 loading 후 임시 파일을 삭제한다.
     *
     * @details `.vtk`, `.vtu`, `.unv`는 VTK/UNV reader로 Mesh를 만들고, `.xsf`는 XSF 구조 import
     * 경로로 위임한다.
     * @post 성공한 mesh는 main runtime thread에서 VtkViewer에 actor로 등록된다.
     */
    static void LoadArrayBuffer(const std::string& fileName, bool deleteFile);

    /**
     * @brief JS에서 전달한 heap buffer 조각을 C FILE* 기반 임시 파일에 쓴다.
     *
     * @param[in] fileName streaming 대상 MemFS 파일명.
     * @param[in] offset 파일 내 쓰기 위치.
     * @param[in] data WASM heap 안의 byte buffer pointer.
     * @param[in] length 쓸 byte 수.
     *
     * @post s_FileMap에 파일 handle이 열리거나 기존 handle 위치가 offset으로 이동해 데이터가 기록된다.
     * @warning JS error 경로에서도 CloseFile()이 호출되어 handle이 닫히는지 함께 확인해야 한다.
     */
    static void WriteChunk(
        const std::string& fileName,
        int32_t offset,
        uintptr_t data,
        int32_t length
    );

    /**
     * @brief WriteChunk()로 열린 streaming 파일 handle을 닫고 s_FileMap에서 제거한다.
     *
     * @param[in] fileName 닫을 MemFS 파일명.
     */
    static void CloseFile(const std::string& fileName);

    /**
     * @brief JS embind에서 XSF DATAGRID_3D import를 호출하기 위한 static wrapper.
     *
     * @param[in] fileName MemFS root 기준 파일명.
     */
    static void HandleXSFGridFile(const std::string& fileName);

    /**
     * @brief JS embind에서 구조 파일 자동 판별 import를 호출하기 위한 static wrapper.
     *
     * @param[in] fileName MemFS root 기준 파일명.
     *
     * @details 예외를 popup과 rollback 경로로 변환해 browser callback이 C++ 예외를 직접 받지 않게 한다.
     */
    static void HandleStructureFile(const std::string& fileName);

    /**
     * @brief JS embind에서 일반 mesh background loading을 호출하기 위한 static wrapper.
     *
     * @param[in] fileName MemFS root 기준 파일명.
     * @param[in] deleteFile loading 후 임시 파일 삭제 여부.
     */
    static void ProcessFileInBackground(
        const std::string& fileName,
        bool deleteFile
    );

    /**
     * @brief XSF 구조 파일을 parser thread 경로로 전달한다.
     *
     * @param[in] fileName MemFS root 기준 파일명.
     */
    void handleXSFFile(const std::string& fileName);

    /**
     * @brief XSF DATAGRID_3D 파일을 parser thread 경로로 전달한다.
     *
     * @param[in] fileName MemFS root 기준 파일명.
     */
    void handleXSFGridFile(const std::string& fileName);

    /**
     * @brief 구조 파일 import transaction 상태를 확인한 뒤 format routing을 시작한다.
     *
     * @param[in] fileName MemFS root 기준 파일명.
     *
     * @post 기존 scene 교체가 필요한 경우 deferred 파일명과 확인 popup 상태가 설정될 수 있다.
     */
    void handleStructureFile(const std::string& fileName);

    /**
     * @brief 구조 import 관련 modal popup들을 렌더링한다.
     *
     * @details 기존 scene 교체 확인, 구조 import 실패, XSF grid atoms/cell 적용 확인, cell vector
     * warning popup을 한 프레임 흐름 안에서 소비한다.
     * @note Phase 5 책임 분리: 실제 ImGui modal rendering은 ui/file renderer에 위임한다.
     */
    void RenderXsfGridImportPopups();

    /**
     * @brief export/integrate 제한 사항을 안내하는 modal popup을 렌더링한다.
     *
     * @note Phase 5 책임 분리: 실제 ImGui modal rendering은 ui/file renderer에 위임한다.
     */
    void RenderExportWarningPopup();

    /**
     * @brief CHGCAR 전용 browser file input을 연다.
     *
     * @note 현재 통합 구조 import에서도 CHGCAR를 판별할 수 있으므로, 이 함수는 전용 메뉴나 legacy
     * 호출 경로를 위한 보조 entry이다.
     */
    void OpenChgcarFileBrowser();

    /**
     * @brief JS embind에서 CHGCAR parser 경로를 직접 호출하기 위한 static wrapper.
     *
     * @param[in] filename MemFS root 기준 파일명.
     */
    static void LoadChgcarFile(const std::string& filename);

    /**
     * @brief 현재 선택된 단일 structure를 XSF/CIF/MOL text로 export한다.
     *
     * @param[in] format 생성할 export format.
     *
     * @post 유효한 structure가 하나이면 file application export coordinator를 거쳐 host export
     * adapter로 전달하고, 그렇지 않으면 export warning popup 상태를 설정한다.
     */
    void ExportStructure(ExportFormat format);

    /**
     * @brief 현재 선택된 단일 structure를 XSF text로 만들어 integrate API bridge에 전송한다.
     *
     * @post WebAssembly build에서는 export coordinator가 file infrastructure host export adapter를 호출하고,
     * 단일 structure 조건을 만족하지 않으면 export warning popup 상태를 설정한다.
     * @warning 이 API를 React/Next.js에서 직접 쓰려면 bind_function.cpp와 TypeScript VtkModule
     * 타입에 같은 이름이 노출되어 있는지 확인해야 한다.
     */
    void IntegrateXSF();

private:
    /**
     * @brief XSF DATAGRID_3D 안의 ATOMS/cell payload를 popup 결정 이후까지 보관하는 임시 구조.
     */
    struct XsfGridAtomsPayload {
        std::string structureName; ///< atoms payload를 붙일 structure 표시 이름.
        int32_t structureId = -1; ///< grid import 중 이미 등록한 structure id. 없으면 적용 시 새로 등록한다.

        std::vector<atoms::infrastructure::FileIOManager::AtomData> atoms; ///< XSF ATOMS block에서 파싱된 Cartesian atom 목록.

        float cellVectors[3][3] {
            {1.0f, 0.0f, 0.0f},
            {0.0f, 1.0f, 0.0f},
            {0.0f, 0.0f, 1.0f}
        }; ///< ATOMS payload와 함께 적용할 cell vector. 없으면 identity 기본값이다.

        bool hasCellVectors = false; ///< cell vector가 file에서 명시되었는지 여부.
        bool cellVectorsConsistent = true; ///< 여러 grid block의 cell vector가 일관적인지 여부.
    };

    /// @name Streaming file handles
    /// @{
    static std::unordered_map<std::string, FILE*> s_FileMap; ///< WriteChunk()/CloseFile() 사이에 열린 MemFS FILE* handle map.
    /// @}

    /// @name Progress and thread state
    /// @{
    vtkSmartPointer<vtkCallbackCommand> m_ProgressCallback; ///< VTK reader progress를 App progress popup으로 전달하는 callback.

    std::thread m_LoadingThread; ///< 일반 mesh file loading thread.
    std::thread m_StructureRoutingThread; ///< 구조 파일 format 판별 thread.
    std::thread m_XsfLoadingThread; ///< XSF structure parser thread.
    std::thread m_XsfGridLoadingThread; ///< XSF DATAGRID_3D parser thread.
    std::thread m_ChgcarLoadingThread; ///< CHGCAR parser thread.
    std::thread m_PoscarLoadingThread; ///< POSCAR/CONTCAR 및 현재 CIF/MOL 공통 parser thread.
    std::thread m_FdfLoadingThread; ///< FDF parser thread.
    /// @}

    /// @name Structure import popup and rollback state
    /// @{
    std::unique_ptr<XsfGridAtomsPayload> m_PendingXsfGridAtoms; ///< XSF grid ATOMS 적용 confirm popup까지 보관하는 payload.

    bool m_ShowStructureReplacePopup = false; ///< 기존 scene 교체 확인 popup을 다음 RenderXsfGridImportPopups()에서 열지 여부.
    bool m_ReplaceSceneOnNextStructureImport = false; ///< 다음 구조 import를 replace transaction으로 시작할지 여부.
    bool m_ReplaceSceneImportTransactionActive = false; ///< import 성공 확정 또는 실패 rollback 전까지 유지되는 transaction 상태.

    std::string m_DeferredStructureFileName; ///< replace 확인 전 이미 MemFS에 올라온 구조 파일명.

    bool m_ShowStructureImportErrorPopup = false; ///< 구조 import 실패 popup을 다음 render에서 열지 여부.
    std::string m_StructureImportErrorTitle; ///< 구조 import 실패 popup title override.
    std::string m_StructureImportErrorMessage; ///< 구조 import 실패 popup 본문 메시지.

    std::vector<int32_t> m_PreImportRootMeshIds; ///< replace transaction 전 root mesh id snapshot.
    int32_t m_PreImportCurrentStructureId = -1; ///< replace transaction 전 current structure id.
    int32_t m_PreImportChargeDensityStructureId = -1; ///< replace transaction 전 charge density structure id.
    std::string m_PreImportLoadedFileName; ///< replace transaction 전 AtomsSceneRuntime loaded file name.

    bool m_ShowXsfGridReplacePopup = false; ///< XSF grid ATOMS/cell replacement popup 표시 여부.
    bool m_ShowXsfGridCellWarningPopup = false; ///< XSF grid cell vector warning popup 표시 여부.
    std::string m_XsfGridCellWarningText; ///< XSF grid cell warning 본문 메시지.

    bool m_ShowExportWarningPopup = false; ///< export/integrate warning popup 표시 여부.
    std::string m_ExportWarningText; ///< export/integrate warning popup 본문 메시지.
    /// @}

    /**
     * @brief VTK legacy 파일을 MeshManager에 등록 가능한 Mesh로 읽는다.
     */
    Mesh* readVtkFile(const std::string& fileName);

    /**
     * @brief VTU unstructured grid 파일을 MeshManager에 등록 가능한 Mesh로 읽는다.
     */
    Mesh* readVtuFile(const std::string& fileName);

    /**
     * @brief UNV reader로 edge/face/volume mesh와 mesh group을 읽는다.
     */
    Mesh* readUnvFile(const std::string& fileName);

    /**
     * @brief VTK reader ProgressEvent를 App progress popup 값으로 변환한다.
     */
    static void progressCallback(
        vtkObject* caller,
        long unsigned int eventId,
        void* clientData,
        void* callData
    );

    /**
     * @brief 일반 mesh file loading을 build target에 맞게 동기 또는 background thread로 실행한다.
     */
    void processFileInBackground(
        const std::string& fileName,
        bool deleteFile
    );

    /**
     * @brief 구조 파일 format routing을 build target에 맞게 동기 또는 background thread로 실행한다.
     *
     * @note Phase 5 책임 분리: routing switch와 detector는 StructureImportCoordinator와
     * FileFormatRegistry에 위임한다.
     */
    void processStructureFileInBackground(const std::string& fileName);

    /**
     * @brief XSF structure parser를 실행하고 ApplyXSFParseResult() payload를 예약한다.
     */
    void processXSFFileInBackground(const std::string& fileName);

    /**
     * @brief XSF DATAGRID_3D parser를 실행하고 ApplyXSFGridParseResult() payload를 예약한다.
     */
    void processXSFGridFileInBackground(const std::string& fileName);

    /**
     * @brief CHGCAR parser를 실행하고 ApplyChgcarParseResult() payload를 예약한다.
     */
    void processChgcarFileInBackground(const std::string& fileName);

    /**
     * @brief POSCAR/CONTCAR parser를 실행하고 ApplyPOSCARParseResult() payload를 예약한다.
     */
    void processPOSCARFileInBackground(const std::string& fileName);

    /**
     * @brief CIF parser를 실행한다.
     *
     * @note 현재 구현은 공통 ParseResult를 ApplyPOSCARParseResult()로 전달한다.
     */
    void processCIFFileInBackground(const std::string& fileName);

    /**
     * @brief MOL parser를 실행한다.
     *
     * @note 현재 구현은 공통 ParseResult를 ApplyPOSCARParseResult()로 전달한다.
     */
    void processMOLFileInBackground(const std::string& fileName);

    /**
     * @brief FDF parser를 실행하고 ApplyFDFParseResult() payload를 예약한다.
     */
    void processFDFFileInBackground(const std::string& fileName);

    /**
     * @brief 파일 내용과 파일명을 기준으로 구조 format을 판별하고 포맷별 parser 경로로 분기한다.
     */
    void routeStructureFileInBackground(const std::string& fileName);

    /**
     * @brief main runtime thread에서 새 mesh actor를 VtkViewer에 등록한다.
     */
    static void DisplayNewMesh(int dummy, const void* mesh);

    /**
     * @brief main runtime thread에서 XSF parse 결과를 structure scene에 적용한다.
     */
    static void ApplyXSFParseResult(int dummy, const void* data);

    /**
     * @brief main runtime thread에서 XSF DATAGRID_3D parse 결과를 mesh/grid/atoms 상태에 적용한다.
     */
    static void ApplyXSFGridParseResult(int dummy, const void* data);

    /**
     * @brief main runtime thread에서 CHGCAR parse 결과를 structure와 charge density 상태에 적용한다.
     */
    static void ApplyChgcarParseResult(int dummy, const void* data);

    /**
     * @brief main runtime thread에서 POSCAR 계열 공통 ParseResult를 structure scene에 적용한다.
     */
    static void ApplyPOSCARParseResult(int dummy, const void* data);

    /**
     * @brief main runtime thread에서 CIF parse 결과를 structure scene에 적용하는 별도 callback.
     *
     * @note 현재 processCIFFileInBackground()는 이 callback 대신 ApplyPOSCARParseResult()를 사용한다.
     */
    static void ApplyCIFParseResult(int dummy, const void* data);

    /**
     * @brief main runtime thread에서 MOL parse 결과를 structure scene에 적용하는 별도 callback.
     *
     * @note 현재 processMOLFileInBackground()는 이 callback 대신 ApplyPOSCARParseResult()를 사용한다.
     */
    static void ApplyMOLParseResult(int dummy, const void* data);

    /**
     * @brief main runtime thread에서 FDF parse 결과를 structure scene에 적용한다.
     */
    static void ApplyFDFParseResult(int dummy, const void* data);

    /**
     * @brief main runtime thread에서 format routing 실패를 popup과 cleanup으로 변환한다.
     */
    static void ApplyStructureImportError(int dummy, const void* data);

    /**
     * @brief XSF grid 안의 ATOMS/cell payload를 AtomsSceneRuntime 구조 적용 경로로 반영한다.
     *
     * @param[in] payload 적용할 ATOMS/cell payload.
     * @param[in] renderCell true이면 payload cell vector로 unit cell도 렌더링한다.
     * @return 적용 성공 여부.
     */
    bool applyXsfGridAtomsPayload(
        const XsfGridAtomsPayload& payload,
        bool renderCell
    );

    /**
     * @brief 새 구조 import 전에 사용자 확인이 필요한 scene 데이터가 있는지 판정한다.
     */
    bool hasSceneDataForStructureImport() const;

    /**
     * @brief MeshManager tree root 바로 아래의 mesh id snapshot을 수집한다.
     */
    std::vector<int32_t> collectRootMeshIds() const;

    /**
     * @brief replace import 실패 rollback을 위해 현재 scene 기준 상태를 snapshot한다.
     */
    void beginReplaceSceneImportTransaction();

    /**
     * @brief replace import transaction 및 snapshot 상태를 초기화한다.
     */
    void clearReplaceSceneImportTransaction();

    /**
     * @brief replace import 성공 후 이전 scene root mesh와 unassigned data를 제거한다.
     */
    void finalizeReplaceSceneImportSuccess(int32_t importedStructureId);

    /**
     * @brief replace import 실패 시 새로 등록된 structure를 제거하고 이전 selection 상태를 복원한다.
     */
    void rollbackFailedStructureImport(int32_t importedStructureId);

    /**
     * @brief 구조 import 실패 popup 상태와 표시 메시지를 설정한다.
     */
    void showStructureImportErrorPopup(
        const std::string& title,
        const std::string& message
    );
};
