/**
 * @file file_loader.cpp
 * @brief FileLoader singleton의 WASM 파일 입력, format routing, parser thread, scene apply, export bridge를 구현한다.
 *
 * @details App 메뉴와 JS embind에서 들어온 파일 요청을 MemFS 파일, background parser, main runtime
 * thread apply callback으로 연결하는 구현부이다. 일반 mesh 파일은 VTK/UNV reader를 거쳐
 * MeshManager/VtkViewer로 전달하고, 구조 파일은 XSF/XSF grid/CHGCAR/POSCAR/CIF/MOL/FDF 판별 후
 * AtomsTemplate과 ChargeDensityUI 상태에 적용한다. 헤더에는 FileLoader의 API 계약과 상태 의미를
 * 기록하고, 이 파일에는 WebAssembly bridge, namespace-local helper, 긴 import 함수의 처리 단계를
 * 별도로 설명한다.
 */
#include "file_loader.h"
#include "config/log_config.h"
#include "mesh_manager.h"
#include "vtk_viewer.h"
#include "app.h"
#include "common/string_utils.h"
#include "unv_reader.h"
#include "atoms/atoms_template.h"
#include "atoms/infrastructure/file_io_manager.h"
#include "atoms/domain/atom_manager.h"
#include "atoms/domain/element_database.h"
#include "atoms/domain/cell_manager.h"
#include "atoms/ui/charge_density_ui.h"
#include "atoms/infrastructure/poscar_parser.h"
#include "atoms/infrastructure/vasp_structure_parser.h"
#include "atoms/infrastructure/fdf_structure_parser.h"

// Emscripten
#include <emscripten/emscripten.h>
#include <emscripten/threading.h>

// ImGui
#include <imgui.h>

// Standard library
#include <algorithm>
#include <array>
#include <cfloat>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>

// VTK
#include <vtkGenericDataObjectReader.h>
#include <vtkDataSet.h>
#include <vtkXMLUnstructuredGridReader.h>
#include <vtkUnstructuredGrid.h>
#include <vtkCallbackCommand.h>
#include <vtkCommand.h>
#include <vtkFloatArray.h>
#include <vtkImageData.h>
#include <vtkPointData.h>
#include <vtkPoints.h>
#include <vtkResampleToImage.h>
#include <vtkStructuredGrid.h>

#include "atoms/infrastructure/chgcar_parser.h"

#ifdef __EMSCRIPTEN__
/**
 * @brief WebAssembly heap의 text buffer를 host 환경에 맞게 파일 download 요청으로 전달한다.
 *
 * @details VS Code WebView에서는 extension host가 저장 dialog를 처리할 수 있도록 window.vscodeApi에
 * postMessage를 우선 보내고, 일반 browser/Next.js host에서는 Blob URL과 download link fallback을
 * 사용한다.
 */
EM_JS(void, download_text_file,
      (const char* filename, int nameLength, const char* content, int contentLength), {
    const heap = (typeof HEAPU8 !== 'undefined') ? HEAPU8 :
                 ((typeof Module !== 'undefined' && Module.HEAPU8) ? Module.HEAPU8 :
                 ((typeof VtkModule !== 'undefined' && VtkModule.HEAPU8) ? VtkModule.HEAPU8 : null));

    if (!heap) {
        console.error("HEAPU8 is not available for file download.");
        return;
    }

    const namePtr = (typeof filename === 'bigint') ? Number(filename) : filename;
    const nameLen = Number(nameLength);
    const dataPtr = (typeof content === 'bigint') ? Number(content) : content;
    const dataLen = Number(contentLength);

    if (!namePtr || !Number.isFinite(namePtr)) {
        console.error("Invalid filename for file download.");
        return;
    }

    if (!dataPtr || !Number.isFinite(dataPtr) || !Number.isFinite(dataLen) || dataLen <= 0) {
        console.error("Invalid content for file download.");
        return;
    }

    let nameEnd = namePtr;
    if (Number.isFinite(nameLen) && nameLen > 0) {
        nameEnd = Math.min(namePtr + nameLen, heap.length);
    } else {
        const maxScan = Math.min(namePtr + 1024, heap.length);
        while (nameEnd < maxScan && heap[nameEnd] !== 0) {
            nameEnd++;
        }
    }

    const dataEnd = Math.min(dataPtr + dataLen, heap.length);
    const nameBytes = heap.subarray(namePtr, nameEnd);
    const dataBytes = heap.subarray(dataPtr, dataEnd);

    let name = 'structure.txt';
    let decoded = "";

    try {
        decoded = new TextDecoder('utf-8').decode(nameBytes);
    } catch (e) {}

    if (!decoded && typeof UTF8ToString === 'function') {
        try {
            decoded = UTF8ToString(namePtr);
        } catch (e) {}
    }

    if (decoded) {
        name = decoded;
    }

    const dataCopy = new Uint8Array(dataBytes);
    console.log("[export] nameLength:", nameLength, "decodedName:", name, "bytes:", dataCopy.length);

    // VS Code Webview / code-server extension 환경
    // acquireVsCodeApi()를 여기서 다시 호출하지 말고,
    // extension.js에서 window.vscodeApi로 노출한 객체를 사용한다.
    if (window.vscodeApi && typeof window.vscodeApi.postMessage === 'function') {
        try {
            const text = new TextDecoder('utf-8').decode(dataCopy);

            window.vscodeApi.postMessage({
                type: 'exportFile',
                fileName: name,
                content: text
            });

            console.log("[export] sent to VS Code extension host:", name);
            return;
        } catch (e) {
            console.error("[export] failed to postMessage to VS Code extension host.", e);
        }
    }

    // 일반 브라우저 / Node.js web 배포 fallback
    try {
        const blob = new Blob([dataCopy], { type: 'text/plain;charset=utf-8' });
        const link = document.createElement('a');
        const url = URL.createObjectURL(blob);

        link.href = url;
        link.download = name;
        link.style.display = 'none';

        document.body.appendChild(link);
        link.click();
        document.body.removeChild(link);

        setTimeout(() => URL.revokeObjectURL(url), 1000);
        console.log("[export] browser download triggered:", name);
    } catch (e) {
        console.error("[export] browser download failed.", e);
    }
});

/**
 * @brief 생성된 XSF text를 Next.js integrate bridge route로 POST한다.
 *
 * @details C++ export 상태를 browser fetch로 넘겨 /api/integrate-xsf가 parent/opener window에
 * postMessage할 수 있게 한다. 실제 route와 message origin 정책은 Next.js 쪽 구현과 함께 맞춰야 한다.
 */
EM_JS(void, post_xsf_to_api,
      (const char* filename, int nameLength, const char* content, int contentLength), {
    const heap = (typeof HEAPU8 !== 'undefined') ? HEAPU8 :
                 ((typeof Module !== 'undefined' && Module.HEAPU8) ? Module.HEAPU8 :
                 ((typeof VtkModule !== 'undefined' && VtkModule.HEAPU8) ? VtkModule.HEAPU8 : null));
    if (!heap) {
        console.error("HEAPU8 is not available for integrate request.");
        return;
    }
    const namePtr = (typeof filename === 'bigint') ? Number(filename) : filename;
    const nameLen = Number(nameLength);
    const dataPtr = (typeof content === 'bigint') ? Number(content) : content;
    const dataLen = Number(contentLength);
    if (!dataPtr || !Number.isFinite(dataPtr) || !Number.isFinite(dataLen) || dataLen <= 0) {
        console.error("Invalid XSF content for integrate request.");
        return;
    }
    let nameEnd = namePtr;
    if (Number.isFinite(nameLen) && nameLen > 0 && namePtr) {
        nameEnd = Math.min(namePtr + nameLen, heap.length);
    } else if (namePtr) {
        const maxScan = Math.min(namePtr + 1024, heap.length);
        while (nameEnd < maxScan && heap[nameEnd] !== 0) {
            nameEnd++;
        }
    }
    const dataEnd = Math.min(dataPtr + dataLen, heap.length);
    const nameBytes = (namePtr && nameEnd > namePtr) ? heap.subarray(namePtr, nameEnd) : null;
    const dataBytes = heap.subarray(dataPtr, dataEnd);
    let name = "structure.xsf";
    let decodedName = "";
    if (nameBytes) {
        try {
            decodedName = new TextDecoder('utf-8').decode(nameBytes);
        } catch (e) {}
    }
    if (!decodedName && typeof UTF8ToString === 'function' && namePtr) {
        try {
            decodedName = UTF8ToString(namePtr);
        } catch (e) {}
    }
    if (decodedName) {
        name = decodedName;
    }
    let text = "";
    try {
        const dataCopy = new Uint8Array(dataBytes);
        text = new TextDecoder('utf-8').decode(dataCopy);
    } catch (e) {
        console.error("Failed to decode XSF text for integrate request.", e);
        return;
    }
    console.log("[integrate] POST /api/integrate-xsf name=", name, "bytes=", dataLen);
    fetch("/api/integrate-xsf", {
        method: "POST",
        headers: {
            "Content-Type": "text/plain; charset=utf-8",
            "X-File-Name": name
        },
        body: text
    }).then((res) => {
        if (!res.ok) {
            throw new Error(`HTTP ${res.status}`);
        }
        return res.text();
    }).then((body) => {
        console.log("[integrate] success", body);
    }).catch((err) => {
        console.error("[integrate] failed", err);
    });
});
#endif


std::unordered_map<std::string, FILE*> FileLoader::s_FileMap;

namespace {

/**
 * @brief XSF structure parser 결과를 background thread에서 main runtime thread로 전달하는 payload.
 */
struct XsfParseTask {
    atoms::infrastructure::FileIOManager::ParseResult result;
    std::string filePath;
};

/**
 * @brief XSF DATAGRID_3D parser 결과를 main runtime thread apply callback으로 넘기는 payload.
 */
struct XsfGridParseTask {
    atoms::infrastructure::FileIOManager::Grid3DParseResult result;
    std::string filePath;
};

/**
 * @brief CHGCAR parser 결과와 임시 파일 경로를 함께 보관하는 apply payload.
 */
struct ChgcarParseTask {
    atoms::infrastructure::ChgcarParser::ParseResult result;
    std::string filePath;
};

/**
 * @brief POSCAR/CONTCAR 계열 공통 ParseResult apply payload.
 */
struct PoscarParseTask {
    atoms::infrastructure::FileIOManager::ParseResult result;
    std::string filePath;
};

/**
 * @brief CIF 전용 apply callback용 payload.
 */
struct CifParseTask {
    atoms::infrastructure::FileIOManager::ParseResult result;
    std::string filePath;
};

/**
 * @brief MOL 전용 apply callback용 payload.
 */
struct MolParseTask {
    atoms::infrastructure::FileIOManager::ParseResult result;
    std::string filePath;
};

/**
 * @brief FDF parser 결과를 main runtime thread apply callback으로 넘기는 payload.
 */
struct FdfParseTask {
    atoms::infrastructure::FileIOManager::ParseResult result;
    std::string filePath;
};

/**
 * @brief format routing 단계에서 발생한 실패를 main runtime thread popup으로 전달하는 payload.
 */
struct StructureImportErrorTask {
    std::string title;
    std::string message;
    std::string filePath;
};

/**
 * @brief export text를 만들 때 필요한 atom symbol과 Cartesian position snapshot.
 */
struct ExportAtom {
    std::string symbol;
    float position[3] {0.0f, 0.0f, 0.0f};
};

/**
 * @brief XSF/CIF/MOL export formatter가 공유하는 단일 structure snapshot.
 */
struct ExportData {
    std::string name;
    int32_t structureId = -1;
    float cell[3][3] {
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f}
    };
    bool hasCell = false;
    std::vector<ExportAtom> atoms;
};

/**
 * @brief export 대상 structure id와 기본 파일명을 함께 전달하는 선택 결과.
 */
struct StructureSelection {
    int32_t id = -1;
    std::string name;
};

std::string trimExtension(const std::string& name);

/**
 * @brief 현재 AtomsTemplate selection이 export 가능한 단일 structure인지 확인한다.
 */
bool resolveSingleStructure(StructureSelection& out) {
    const AtomsTemplate& atomsTemplate = AtomsTemplate::Instance();
    const int32_t id = atomsTemplate.GetCurrentStructureId();

    if (id < 0) {
        SPDLOG_WARN("ExportStructure: no current structure id");
        return false;
    }

    out.id = id;
    out.name = atomsTemplate.GetLoadedFileName();

    if (out.name.empty()) {
        out.name = "structure";
    }

    out.name = trimExtension(out.name);

    return true;
}

/**
 * @brief path separator 뒤의 확장자만 제거해 export 기본 파일명을 만든다.
 */
std::string trimExtension(const std::string& name) {
    if (name.empty()) {
        return name;
    }
    const size_t slashPos = name.find_last_of("/\\");
    const size_t dotPos = name.find_last_of('.');
    if (dotPos == std::string::npos) {
        return name;
    }
    if (slashPos != std::string::npos && dotPos < slashPos) {
        return name;
    }
    return name.substr(0, dotPos);
}

/**
 * @brief 확장자 앞 점 유무와 빈 기본명을 보정해 최종 export 파일명을 만든다.
 */
std::string makeExportFileName(const std::string& baseName, const char* extension) {
    std::string trimmed = baseName;
    if (trimmed.empty()) {
        trimmed = "structure";
    }
    std::string ext = extension ? extension : "";
    if (!ext.empty() && ext.front() != '.') {
        ext = "." + ext;
    }
    return trimmed + ext;
}

/**
 * @brief domain 전역 atom/cell 상태에서 export formatter용 structure snapshot을 수집한다.
 */
bool collectExportData(const StructureSelection& selection, ExportData& out) {
    AtomsTemplate& atomsTemplate = AtomsTemplate::Instance();
    out.structureId = selection.id;
    out.name = selection.name;

    out.hasCell = atoms::domain::hasUnitCell();

    if (out.hasCell) {
        atoms::domain::getCellMatrix(out.cell);
    }

    for (const auto& atom : atoms::domain::createdAtoms) {
        if (atom.atomType != atoms::domain::AtomType::ORIGINAL) {
            continue;
        }
        if (out.structureId >= 0 && atom.structureId != out.structureId) {
            continue;
        }
        ExportAtom exportAtom;
        exportAtom.symbol = atom.symbol;
        exportAtom.position[0] = atom.position[0];
        exportAtom.position[1] = atom.position[1];
        exportAtom.position[2] = atom.position[2];
        out.atoms.push_back(std::move(exportAtom));
    }

    return !out.atoms.empty();
}

/**
 * @brief ExportData를 XSF CRYSTAL/PRIMVEC/PRIMCOORD text로 직렬화한다.
 */
std::string buildXSFContent(const ExportData& data) {
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    oss << "CRYSTAL\n";
    oss << "PRIMVEC\n";
    for (int i = 0; i < 3; ++i) {
        oss << std::setprecision(8)
            << data.cell[i][0] << " "
            << data.cell[i][1] << " "
            << data.cell[i][2] << "\n";
    }
    oss << "PRIMCOORD\n";
    oss << data.atoms.size() << " 1\n";

    const auto& elementDB = atoms::domain::ElementDatabase::getInstance();
    for (const auto& atom : data.atoms) {
        int atomicNumber = elementDB.getAtomicNumber(atom.symbol);
        if (atomicNumber < 0) {
            atomicNumber = 0;
        }
        oss << atomicNumber << " "
            << std::setprecision(8)
            << atom.position[0] << " "
            << atom.position[1] << " "
            << atom.position[2] << "\n";
    }
    return oss.str();
}

/**
 * @brief float[3] vector 길이를 double precision으로 계산한다.
 */
double vectorLength(const float v[3]) {
    return std::sqrt(static_cast<double>(v[0]) * v[0] +
                     static_cast<double>(v[1]) * v[1] +
                     static_cast<double>(v[2]) * v[2]);
}

/**
 * @brief 두 float[3] vector의 dot product를 double precision으로 계산한다.
 */
double vectorDot(const float a[3], const float b[3]) {
    return static_cast<double>(a[0]) * b[0] +
           static_cast<double>(a[1]) * b[1] +
           static_cast<double>(a[2]) * b[2];
}

constexpr double kPi = 3.14159265358979323846;

/**
 * @brief 두 lattice vector 사이의 각도를 degree 단위로 계산한다.
 */
double angleDeg(const float a[3], const float b[3]) {
    const double lenA = vectorLength(a);
    const double lenB = vectorLength(b);
    if (lenA <= 0.0 || lenB <= 0.0) {
        return 90.0;
    }
    double cosTheta = vectorDot(a, b) / (lenA * lenB);
    cosTheta = std::clamp(cosTheta, -1.0, 1.0);
    return std::acos(cosTheta) * 180.0 / kPi;
}

/**
 * @brief ExportData를 minimal P1 CIF text로 직렬화한다.
 */
std::string buildCIFContent(const ExportData& data) {
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    const double aLen = vectorLength(data.cell[0]);
    const double bLen = vectorLength(data.cell[1]);
    const double cLen = vectorLength(data.cell[2]);
    const double alpha = angleDeg(data.cell[1], data.cell[2]);
    const double beta = angleDeg(data.cell[0], data.cell[2]);
    const double gamma = angleDeg(data.cell[0], data.cell[1]);

    std::string name = data.name.empty() ? "structure" : data.name;
    oss << "data_" << name << "\n";
    oss << "_symmetry_space_group_name_H-M    'P 1'\n";
    oss << "_cell_length_a    " << std::setprecision(6) << aLen << "\n";
    oss << "_cell_length_b    " << std::setprecision(6) << bLen << "\n";
    oss << "_cell_length_c    " << std::setprecision(6) << cLen << "\n";
    oss << "_cell_angle_alpha " << std::setprecision(6) << alpha << "\n";
    oss << "_cell_angle_beta  " << std::setprecision(6) << beta << "\n";
    oss << "_cell_angle_gamma " << std::setprecision(6) << gamma << "\n";
    oss << "loop_\n";
    oss << "_atom_site_label\n";
    oss << "_atom_site_type_symbol\n";
    oss << "_atom_site_fract_x\n";
    oss << "_atom_site_fract_y\n";
    oss << "_atom_site_fract_z\n";

    float inv[3][3];
    atoms::domain::calculateInverseMatrix(data.cell, inv);
    int index = 1;
    for (const auto& atom : data.atoms) {
        float frac[3] = {0.0f, 0.0f, 0.0f};
        atoms::domain::cartesianToFractional(atom.position, frac, inv);
        oss << atom.symbol << index << " " << atom.symbol << " "
            << std::setprecision(6)
            << frac[0] << " " << frac[1] << " " << frac[2] << "\n";
        ++index;
    }

    return oss.str();
}

/**
 * @brief ExportData를 bond 정보가 없는 MDL MOL V2000 text로 직렬화한다.
 */
std::string buildMOLContent(const ExportData& data) {
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    std::string name = data.name.empty() ? "structure" : data.name;
    oss << name << "\n";
    oss << "Crystal-Viewer\n\n";

    const int atomCount = static_cast<int>(data.atoms.size());
    oss << std::setw(3) << atomCount
        << std::setw(3) << 0
        << "  0  0  0  0  0  0  0  0  0  0999 V2000\n";

    for (const auto& atom : data.atoms) {
        oss << std::setw(10) << std::setprecision(4) << atom.position[0]
            << std::setw(10) << std::setprecision(4) << atom.position[1]
            << std::setw(10) << std::setprecision(4) << atom.position[2]
            << " " << std::setw(2) << atom.symbol
            << " 0  0  0  0  0  0  0  0  0  0  0  0\n";
    }
    oss << "M  END\n";
    return oss.str();
}


/**
 * @brief pthread build에서는 main runtime thread에 동기 실행을 요청하고, non-pthread build에서는 즉시 실행한다.
 */
inline void runInMainRuntimeThreadSync(void (*fn)(int, const void*), const void* data) {
#if defined(__EMSCRIPTEN_PTHREADS__)
    emscripten_sync_run_in_main_runtime_thread(
        EM_FUNC_SIG_VIP,
        fn,
        0,
        const_cast<void*>(data));
#else
    fn(0, data);
#endif
}

/**
 * @brief pthread build에서는 main runtime thread에 비동기 실행을 요청하고, non-pthread build에서는 즉시 실행한다.
 */
inline void runInMainRuntimeThreadAsync(void (*fn)(int, const void*), const void* data) {
#if defined(__EMSCRIPTEN_PTHREADS__)
    emscripten_async_run_in_main_runtime_thread(
        EM_FUNC_SIG_VIP,
        fn,
        0,
        const_cast<void*>(data));
#else
    fn(0, data);
#endif
}

/**
 * @brief grid vector가 VTK image data로 표현 가능한 축 정렬 형태인지 확인한다.
 */
bool isAxisAlignedGrid(const float vectors[3][3]) {
    const float eps = 1e-6f;
    return std::fabs(vectors[0][1]) < eps &&
           std::fabs(vectors[0][2]) < eps &&
           std::fabs(vectors[1][0]) < eps &&
           std::fabs(vectors[1][2]) < eps &&
           std::fabs(vectors[2][0]) < eps &&
           std::fabs(vectors[2][1]) < eps;
}

/**
 * @brief GridCoordinateConvention에 맞춰 index를 cell 내부 normalized coordinate로 변환한다.
 */
float normalizedGridCoordinate(
    int index,
    int dim,
    atoms::infrastructure::GridCoordinateConvention convention) {
    const int safeDim = std::max(dim, 1);
    switch (convention) {
    case atoms::infrastructure::GridCoordinateConvention::EndpointPoint:
        if (safeDim > 1) {
            return static_cast<float>(index) / static_cast<float>(safeDim - 1);
        }
        return 0.0f;
    case atoms::infrastructure::GridCoordinateConvention::CellCentered:
        return (static_cast<float>(index) + 0.5f) / static_cast<float>(safeDim);
    case atoms::infrastructure::GridCoordinateConvention::PeriodicPoint:
    default:
        return static_cast<float>(index) / static_cast<float>(safeDim);
    }
}

/**
 * @brief cell-centered grid의 origin offset을 normalized 단위로 계산한다.
 */
double normalizedGridOrigin(
    int dim,
    atoms::infrastructure::GridCoordinateConvention convention) {
    if (convention == atoms::infrastructure::GridCoordinateConvention::CellCentered) {
        return 0.5 / static_cast<double>(std::max(dim, 1));
    }
    return 0.0;
}

/**
 * @brief grid convention에 맞춰 VTK image spacing의 normalized 간격을 계산한다.
 */
double normalizedGridSpacing(
    int dim,
    atoms::infrastructure::GridCoordinateConvention convention) {
    const int safeDim = std::max(dim, 1);
    if (convention == atoms::infrastructure::GridCoordinateConvention::EndpointPoint && safeDim > 1) {
        return 1.0 / static_cast<double>(safeDim - 1);
    }
    return 1.0 / static_cast<double>(safeDim);
}

/**
 * @brief 비축정렬 XSF grid를 실제 lattice 좌표를 가진 vtkStructuredGrid로 만든다.
 */
vtkSmartPointer<vtkStructuredGrid> createStructuredGrid(
    const atoms::infrastructure::FileIOManager::Grid3DResult& grid) {
    vtkSmartPointer<vtkStructuredGrid> structuredGrid = vtkSmartPointer<vtkStructuredGrid>::New();
    structuredGrid->SetDimensions(grid.dims[0], grid.dims[1], grid.dims[2]);

    const size_t total = grid.values.size();
    vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
    points->SetNumberOfPoints(static_cast<vtkIdType>(total));

    size_t idx = 0;
    for (int k = 0; k < grid.dims[2]; ++k) {
        const float tz = normalizedGridCoordinate(k, grid.dims[2], grid.coordinateConvention);
        for (int j = 0; j < grid.dims[1]; ++j) {
            const float ty = normalizedGridCoordinate(j, grid.dims[1], grid.coordinateConvention);
            for (int i = 0; i < grid.dims[0]; ++i) {
                const float tx = normalizedGridCoordinate(i, grid.dims[0], grid.coordinateConvention);
                const float x = grid.origin[0]
                    + tx * grid.vectors[0][0]
                    + ty * grid.vectors[1][0]
                    + tz * grid.vectors[2][0];
                const float y = grid.origin[1]
                    + tx * grid.vectors[0][1]
                    + ty * grid.vectors[1][1]
                    + tz * grid.vectors[2][1];
                const float z = grid.origin[2]
                    + tx * grid.vectors[0][2]
                    + ty * grid.vectors[1][2]
                    + tz * grid.vectors[2][2];
                points->SetPoint(static_cast<vtkIdType>(idx), x, y, z);
                ++idx;
            }
        }
    }

    vtkSmartPointer<vtkFloatArray> scalars = vtkSmartPointer<vtkFloatArray>::New();
    scalars->SetName(grid.label.c_str());
    scalars->SetNumberOfComponents(1);
    scalars->SetNumberOfTuples(static_cast<vtkIdType>(total));
    for (size_t i = 0; i < total; ++i) {
        scalars->SetValue(static_cast<vtkIdType>(i), grid.values[i]);
    }

    structuredGrid->SetPoints(points);
    structuredGrid->GetPointData()->SetScalars(scalars);
    return structuredGrid;
}

/**
 * @brief 축 정렬 XSF grid를 vtkImageData로 만들어 volume rendering 경로에 바로 전달한다.
 */
vtkSmartPointer<vtkImageData> createImageData(
    const atoms::infrastructure::FileIOManager::Grid3DResult& grid) {
    vtkSmartPointer<vtkImageData> image = vtkSmartPointer<vtkImageData>::New();
    image->SetDimensions(grid.dims[0], grid.dims[1], grid.dims[2]);

    double spacing[3] = { 1.0, 1.0, 1.0 };
    double origin[3] = {
        static_cast<double>(grid.origin[0]) +
            normalizedGridOrigin(grid.dims[0], grid.coordinateConvention) *
                static_cast<double>(grid.vectors[0][0]),
        static_cast<double>(grid.origin[1]) +
            normalizedGridOrigin(grid.dims[1], grid.coordinateConvention) *
                static_cast<double>(grid.vectors[1][1]),
        static_cast<double>(grid.origin[2]) +
            normalizedGridOrigin(grid.dims[2], grid.coordinateConvention) *
                static_cast<double>(grid.vectors[2][2])
    };
    spacing[0] = std::fabs(static_cast<double>(grid.vectors[0][0])) *
        normalizedGridSpacing(grid.dims[0], grid.coordinateConvention);
    spacing[1] = std::fabs(static_cast<double>(grid.vectors[1][1])) *
        normalizedGridSpacing(grid.dims[1], grid.coordinateConvention);
    spacing[2] = std::fabs(static_cast<double>(grid.vectors[2][2])) *
        normalizedGridSpacing(grid.dims[2], grid.coordinateConvention);
    image->SetOrigin(origin);
    image->SetSpacing(spacing);

    const size_t total = grid.values.size();
    vtkSmartPointer<vtkFloatArray> scalars = vtkSmartPointer<vtkFloatArray>::New();
    scalars->SetName(grid.label.c_str());
    scalars->SetNumberOfComponents(1);
    scalars->SetNumberOfTuples(static_cast<vtkIdType>(total));
    for (size_t i = 0; i < total; ++i) {
        scalars->SetValue(static_cast<vtkIdType>(i), grid.values[i]);
    }
    image->GetPointData()->SetScalars(scalars);
    return image;
}

/**
 * @brief vtkStructuredGrid를 volume renderer가 쓰기 쉬운 vtkImageData로 resample한다.
 */
vtkSmartPointer<vtkImageData> resampleStructuredGridToImage(
    vtkSmartPointer<vtkStructuredGrid> grid, const int dims[3]) {
    if (!grid) {
        return nullptr;
    }
    vtkNew<vtkResampleToImage> resample;
    resample->SetInputDataObject(grid);
    resample->SetSamplingDimensions(dims[0], dims[1], dims[2]);
    double bounds[6];
    grid->GetBounds(bounds);
    resample->SetSamplingBounds(bounds);
    resample->Update();
    return resample->GetOutput();
}

/**
 * @brief 자동 구조 import routing에서 사용하는 내부 파일 종류.
 */
enum class StructureFileKind {
    XsfGrid,
    Chgcar,
    Xsf,
    Poscar,
    Cif,
    Mol,
    Fdf,
    Unknown
};

/**
 * @brief format detector에서 한 줄 단위 token 검사를 위해 양끝 공백을 제거한다.
 */
std::string trimCopy(const std::string& value) {
    const size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

/**
 * @brief 공백 기준 token vector를 만든다.
 */
std::vector<std::string> splitTokens(const std::string& value) {
    std::vector<std::string> tokens;
    std::istringstream iss(value);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

/**
 * @brief 파일명 확장자를 lower-case로 추출한다.
 */
std::string fileExtensionLower(const std::string& fileName) {
    const size_t dot = fileName.find_last_of('.');
    if (dot == std::string::npos || dot + 1 >= fileName.size()) {
        return "";
    }
    std::string extension = fileName.substr(dot + 1);
    StringUtils::ToLower(extension);
    return extension;
}

/**
 * @brief POSCAR/CHGCAR grid shape 판별용 signed integer token 여부를 검사한다.
 */
bool isIntegerToken(const std::string& token) {
    if (token.empty()) {
        return false;
    }
    size_t i = 0;
    if (token[0] == '-' || token[0] == '+') {
        i = 1;
    }
    if (i >= token.size()) {
        return false;
    }
    for (; i < token.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(token[i]))) {
            return false;
        }
    }
    return true;
}

/**
 * @brief VASP volumetric grid dimension line인지 확인한다.
 */
bool isVaspGridShapeLine(const std::string& line) {
    const auto tokens = splitTokens(line);
    if (tokens.size() != 3) {
        return false;
    }
    if (!isIntegerToken(tokens[0]) || !isIntegerToken(tokens[1]) || !isIntegerToken(tokens[2])) {
        return false;
    }
    try {
        return std::stoi(tokens[0]) > 0 &&
               std::stoi(tokens[1]) > 0 &&
               std::stoi(tokens[2]) > 0;
    } catch (...) {
        return false;
    }
}

/**
 * @brief XSF DATAGRID_3D token 포함 여부를 빠르게 확인한다.
 */
bool containsDatagrid3d(const std::string& filePath) {
    std::ifstream fin(filePath);
    if (!fin) {
        return false;
    }
    std::string line;
    while (std::getline(fin, line)) {
        if (line.find("DATAGRID_3D") != std::string::npos) {
            return true;
        }
    }
    return false;
}

/**
 * @brief VASP 구조 block 뒤에 volumetric grid shape가 이어지는 CHGCAR 계열 파일인지 추정한다.
 */
bool looksLikeChgcar(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    auto structure = atoms::infrastructure::VaspStructureParser::parse(file);
    if (!structure.success) {
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        const std::string trimmed = trimCopy(line);
        if (trimmed.empty()) {
            continue;
        }
        return isVaspGridShapeLine(trimmed);
    }
    return false;
}

/**
 * @brief 확장자가 없더라도 PRIMVEC와 PRIMCOORD/ATOMS token으로 XSF 구조 파일인지 추정한다.
 */
bool looksLikeXsfStructure(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    bool hasPrimvec = false;
    bool hasPrimcoordOrAtoms = false;
    std::string token;
    while (file >> token) {
        if (token == "PRIMVEC") {
            hasPrimvec = true;
        } else if (token == "PRIMCOORD" || token == "ATOMS") {
            hasPrimcoordOrAtoms = true;
        }
        if (hasPrimvec && hasPrimcoordOrAtoms) {
            return true;
        }
    }
    return false;
}

/**
 * @brief 파일 내용과 파일명 관례를 함께 사용해 구조 파일 format을 결정한다.
 */
StructureFileKind detectStructureFileKind(const std::string& filePath, const std::string& fileName) {
    if (containsDatagrid3d(filePath)) {
        return StructureFileKind::XsfGrid;
    }

    const std::string extension = fileExtensionLower(fileName);
    if (extension == "xsf") {
        return StructureFileKind::Xsf;
    }

    if (extension == "cif") {
        return StructureFileKind::Cif;
    }

    if (extension == "mol") {
        return StructureFileKind::Mol;
    }

    if (extension == "fdf") {
        return StructureFileKind::Fdf;
    }

    if (looksLikeChgcar(filePath)) {
        return StructureFileKind::Chgcar;
    }

    if (looksLikeXsfStructure(filePath)) {
        return StructureFileKind::Xsf;
    }

    if (atoms::infrastructure::FdfStructureParser::looksLikeFdfStructureFile(filePath)) {
        return StructureFileKind::Fdf;
    }

    std::string fileLower = fileName;
    StringUtils::ToLower(fileLower);
    if (fileLower == "poscar" || fileLower == "contcar" ||
        fileLower.find("poscar") != std::string::npos ||
        fileLower.find("contcar") != std::string::npos ||
        atoms::infrastructure::VaspStructureParser::looksLikePoscarFile(filePath)) {
        return StructureFileKind::Poscar;
    }

    return StructureFileKind::Unknown;
}

/**
 * @brief token 배열에서 연속된 세 float 값을 읽는다.
 */
bool parseFloat3(const std::vector<std::string>& tokens,
                 size_t start,
                 float out[3]) {
    if (tokens.size() < start + 3) {
        return false;
    }

    try {
        out[0] = std::stof(tokens[start + 0]);
        out[1] = std::stof(tokens[start + 1]);
        out[2] = std::stof(tokens[start + 2]);
        return true;
    } catch (...) {
        return false;
    }
}

/**
 * @brief ParseResult cell vector를 identity cell로 초기화한다.
 */
void setIdentityCell(atoms::infrastructure::FileIOManager::ParseResult& result) {
    result.cellVectors[0][0] = 1.0f;
    result.cellVectors[0][1] = 0.0f;
    result.cellVectors[0][2] = 0.0f;

    result.cellVectors[1][0] = 0.0f;
    result.cellVectors[1][1] = 1.0f;
    result.cellVectors[1][2] = 0.0f;

    result.cellVectors[2][0] = 0.0f;
    result.cellVectors[2][1] = 0.0f;
    result.cellVectors[2][2] = 1.0f;
}


} // namespace

FileLoader::FileLoader() :
    m_ProgressCallback(vtkSmartPointer<vtkCallbackCommand>::New()) {
    // VTK reader는 ProgressEvent만 알려주므로 FileLoader instance를 clientData로 연결해
    // App progress popup의 0.0~1.0 진행률로 변환한다.
    m_ProgressCallback->SetClientData(this);
    m_ProgressCallback->SetCallback(FileLoader::progressCallback);
}

FileLoader::~FileLoader() {
    // 생성된 thread가 남아 있으면 singleton 종료 전에 합류한다. 일반 흐름에서는 대부분 detach되지만,
    // build target이나 예외 시점에 따라 joinable 상태가 남을 수 있다.
    if (m_LoadingThread.joinable()) {
        m_LoadingThread.join();
    }
    if (m_StructureRoutingThread.joinable()) {
        m_StructureRoutingThread.join();
    }
    if (m_XsfLoadingThread.joinable()) {
        m_XsfLoadingThread.join();
    }
    if (m_XsfGridLoadingThread.joinable()) {
        m_XsfGridLoadingThread.join();
    }
    if (m_ChgcarLoadingThread.joinable()) {
        m_ChgcarLoadingThread.join();
    }
    if (m_PoscarLoadingThread.joinable()) {
        m_PoscarLoadingThread.join();
    }
    if (m_FdfLoadingThread.joinable()) {
        m_FdfLoadingThread.join();
    }
}

void FileLoader::RequestOpenStructureImport() {
    // 이전에 취소된 replace import 요청의 one-shot 상태를 먼저 지운다.
    m_ReplaceSceneOnNextStructureImport = false;
    m_DeferredStructureFileName.clear();

    // scene이 비어 있으면 확인 없이 바로 파일 선택으로 들어가고, 기존 mesh/atoms/grid가 있으면
    // 다음 RenderXsfGridImportPopups()에서 사용자 확인을 받는다.
    if (!hasSceneDataForStructureImport()) {
        OpenStructureFileBrowser();
        return;
    }
    m_ShowStructureReplacePopup = true;
}

bool FileLoader::hasSceneDataForStructureImport() const {
    // Mesh tree root 아래에 등록된 일반 mesh 또는 structure mesh가 있으면 scene 교체 확인이 필요하다.
    if (!collectRootMeshIds().empty()) {
        return true;
    }

    // AtomsTemplate와 atoms domain 전역 상태는 mesh tree가 비어 있어도 cell, atom, charge density를
    // 보유할 수 있으므로 별도로 검사한다.
    const AtomsTemplate& atomsTemplate = AtomsTemplate::Instance();
    if (atomsTemplate.HasStructures()) {
        return true;
    }
    if (!atoms::domain::createdAtoms.empty() || !atoms::domain::surroundingAtoms.empty()) {
        return true;
    }
    if (atomsTemplate.hasUnitCell()) {
        return true;
    }
    if (atomsTemplate.HasChargeDensity()) {
        return true;
    }

    return false;
}

std::vector<int32_t> FileLoader::collectRootMeshIds() const {
    std::vector<int32_t> rootMeshIds;

    // MeshManager의 LCRS tree에서 root child만 snapshot한다. replace 성공 시 이 목록을 기준으로
    // 이전 scene의 top-level mesh를 제거한다.
    const LcrsTreeUPtr& meshTree = MeshManager::Instance().GetMeshTree();
    if (!meshTree) {
        return rootMeshIds;
    }
    const TreeNode* root = meshTree->GetRoot();
    if (!root) {
        return rootMeshIds;
    }

    const TreeNode* child = root->GetLeftChild();
    while (child != nullptr) {
        rootMeshIds.push_back(child->GetId());
        child = child->GetRightSibling();
    }
    return rootMeshIds;
}

void FileLoader::beginReplaceSceneImportTransaction() {
    // 새 구조 import가 성공하기 전까지 기존 scene 선택 상태를 되돌릴 수 있도록 snapshot한다.
    m_ReplaceSceneImportTransactionActive = true;
    m_PreImportRootMeshIds = collectRootMeshIds();

    const AtomsTemplate& atomsTemplate = AtomsTemplate::Instance();
    m_PreImportCurrentStructureId = atomsTemplate.GetCurrentStructureId();
    m_PreImportChargeDensityStructureId = atomsTemplate.GetChargeDensityStructureId();
    m_PreImportLoadedFileName = atomsTemplate.GetLoadedFileName();
}

void FileLoader::clearReplaceSceneImportTransaction() {
    // 성공 확정 또는 실패 rollback 뒤에는 one-shot flag와 snapshot을 함께 지워 다음 import에
    // 이전 상태가 섞이지 않게 한다.
    m_ReplaceSceneOnNextStructureImport = false;
    m_ReplaceSceneImportTransactionActive = false;
    m_DeferredStructureFileName.clear();
    m_PreImportRootMeshIds.clear();
    m_PreImportCurrentStructureId = -1;
    m_PreImportChargeDensityStructureId = -1;
    m_PreImportLoadedFileName.clear();
}

void FileLoader::showStructureImportErrorPopup(const std::string& title, const std::string& message) {
    // apply callback이나 routing thread에서 직접 ImGui를 건드리지 않고, 다음 UI frame에서 열 popup
    // 상태만 남긴다.
    m_StructureImportErrorTitle = title.empty() ? "Import Structure Failed" : title;
    if (message.empty()) {
        m_StructureImportErrorMessage = "The selected structure file could not be imported.";
    } else {
        m_StructureImportErrorMessage = message;
    }
    m_ShowStructureImportErrorPopup = true;
}

void FileLoader::finalizeReplaceSceneImportSuccess(int32_t importedStructureId) {
    MeshManager& meshManager = MeshManager::Instance();
    AtomsTemplate& atomsTemplate = AtomsTemplate::Instance();

    // 새로 import된 structure를 제외한 transaction 이전 root mesh를 제거한다.
    for (int32_t rootMeshId : m_PreImportRootMeshIds) {
        if (rootMeshId == importedStructureId) {
            continue;
        }

        const Mesh* mesh = meshManager.GetMeshById(rootMeshId);
        if (!mesh) {
            continue;
        }

        if (mesh->IsXsfStructure()) {
            atomsTemplate.RemoveStructure(rootMeshId);
            meshManager.DeleteXsfStructure(rootMeshId);
        } else {
            meshManager.DeleteMesh(rootMeshId);
        }
    }

    // old scene과 연결이 끊어진 atoms/charge density 보조 데이터를 정리하고 current structure를
    // 새 import 결과로 확정한다.
    atomsTemplate.RemoveUnassignedData();
    if (importedStructureId >= 0 && meshManager.GetMeshById(importedStructureId) != nullptr) {
        atomsTemplate.SetCurrentStructureId(importedStructureId);
    }

    clearReplaceSceneImportTransaction();
}

void FileLoader::rollbackFailedStructureImport(int32_t importedStructureId) {
    MeshManager& meshManager = MeshManager::Instance();
    AtomsTemplate& atomsTemplate = AtomsTemplate::Instance();

    // parser는 성공했지만 AtomsTemplate 적용 중 실패한 경우 새 structure mesh가 이미 생겼을 수 있다.
    // replace 실패 시에는 그 새 항목을 먼저 제거한다.
    if (importedStructureId >= 0) {
        const Mesh* importedMesh = meshManager.GetMeshById(importedStructureId);
        if (importedMesh != nullptr) {
            if (importedMesh->IsXsfStructure()) {
                atomsTemplate.RemoveStructure(importedStructureId);
                meshManager.DeleteXsfStructure(importedStructureId);
            } else {
                meshManager.DeleteMesh(importedStructureId);
            }
        }
    }

    // 표시 파일명과 선택 structure id를 transaction 시작 전 snapshot으로 되돌린다.
    atomsTemplate.SetLoadedFileName(m_PreImportLoadedFileName);

    const auto isValidStructureId = [&meshManager](int32_t structureId) {
        if (structureId < 0) {
            return false;
        }
        const Mesh* mesh = meshManager.GetMeshById(structureId);
        return mesh != nullptr && mesh->IsXsfStructure();
    };

    if (isValidStructureId(m_PreImportCurrentStructureId)) {
        atomsTemplate.SetCurrentStructureId(m_PreImportCurrentStructureId);
    } else {
        atomsTemplate.SetCurrentStructureId(-1);
    }

    if (isValidStructureId(m_PreImportChargeDensityStructureId)) {
        atomsTemplate.SetChargeDensityStructureId(m_PreImportChargeDensityStructureId);
    } else {
        atomsTemplate.SetChargeDensityStructureId(-1);
    }

    // rollback 완료 후에는 다음 import가 독립적으로 시작되도록 transaction 상태를 닫는다.
    clearReplaceSceneImportTransaction();
}

void FileLoader::OpenFileBrowser(bool useMainThread) {
    // 일반 mesh loader는 확장자로 .vtk/.vtu/.unv만 제한한다. 구조 파일은
    // OpenStructureFileBrowser()의 자동 format routing 경로를 사용한다.
    EM_ASM({
        let fileInput = document.createElement('input');
        fileInput.type = 'file';
        fileInput.multiple = false;
        fileInput.accept = '.vtk, .vtu, .unv';
        fileInput.onchange = () => {
            if (fileInput.files.length == 0) {
                return;
            }
            const file = fileInput.files[0];
            
            VtkModule.setProgressPopupText("Loading file", `File(${file.name}) is loading, please wait...`);
            VtkModule.showProgressPopup(true);

            // 선택 파일은 먼저 MemFS root에 올린 뒤 C++ loader에 파일명만 전달한다.
            const reader = new FileReader();
            reader.readAsArrayBuffer(file);
            reader.onload = () => {
                try {
                    const data = new Uint8Array(reader.result);
                    VtkModule.FS.createDataFile('/', file.name, data, true, false, true);

                    const useMainThread = $0;
                    if (useMainThread === 1) {
                        VtkModule.loadArrayBuffer(file.name, true);
                        VtkModule.showProgressPopup(false);
                    }
                    else if (useMainThread === 0) {
                        VtkModule.processFileInBackground(file.name, true);
                    }
                }
                catch (e) {
                    console.error("File loading error", e);
                }
            };
            reader.onerror = (e) => {
                console.error("File reading error", e);
            };
        };
        fileInput.click();
    }, useMainThread);
}

void FileLoader::OpenStructureFileBrowser() {
    // 구조 파일은 확장자가 없거나 파일명 관례(POSCAR, CHGCAR)만 있는 경우가 많아 JS accept filter를
    // 비워 두고 C++ content detector에서 최종 format을 판별한다.
    EM_ASM({
        let fileInput = document.createElement('input');
        fileInput.type = 'file';
        fileInput.multiple = false;
        // accept attribute는 CHGCAR 같은 filename substring을 필터링할 수 없다.
        // 확장자가 없는 CHGCAR/POSCAR variants가 picker에 보이도록 비워 둔다.
        fileInput.accept = "";
        fileInput.onchange = () => {
            if (fileInput.files.length == 0) {
                return;
            }
            const file = fileInput.files[0];

            VtkModule.setProgressPopupText("Loading structure file", `File(${file.name}) is loading, please wait...`);
            VtkModule.showProgressPopup(true);

            // 같은 이름의 MemFS 파일이 이미 있으면 unlink 후 새 bytes를 올려 stale data를 피한다.
            const reader = new FileReader();
            reader.readAsArrayBuffer(file);
            reader.onload = () => {
                try {
                    const data = new Uint8Array(reader.result);
                    const memfsPath = '/' + file.name;
                    try {
                        if (VtkModule.FS.analyzePath(memfsPath).exists) {
                            VtkModule.FS.unlink(memfsPath);
                        }
                    } catch (_) {
                    }
                    VtkModule.FS.createDataFile('/', file.name, data, true, false, true);
                    VtkModule.handleStructureFile(file.name);
                }
                catch (e) {
                    console.error("Structure file loading error", e);
                    VtkModule.showProgressPopup(false);
                }
            };
            reader.onerror = (e) => {
                console.error("File reading error", e);
                VtkModule.showProgressPopup(false);
            };
        };
        fileInput.click();
    });
}

void FileLoader::OpenXSFFileBrowser() {
    // XSF 전용 legacy entry이다. 일반 구조 import에서는 handleStructureFile()이 XSF를 자동 판별한다.
    EM_ASM({
        let fileInput = document.createElement('input');
        fileInput.type = 'file';
        fileInput.multiple = false;
        fileInput.accept = '.xsf';
        fileInput.onchange = () => {
            if (fileInput.files.length == 0) {
                return;
            }
            const file = fileInput.files[0];
            
            VtkModule.setProgressPopupText("Loading XSF file", `File(${file.name}) is loading, please wait...`);
            VtkModule.showProgressPopup(true);

            // 현재 구현은 .xsf를 LoadArrayBuffer()로 넘기고, C++에서 다시 XSF structure 경로로 분기한다.
            const reader = new FileReader();
            reader.readAsArrayBuffer(file);
            reader.onload = () => {
                try {
                    const data = new Uint8Array(reader.result);
                    VtkModule.FS.createDataFile('/', file.name, data, true, false, true);
                    VtkModule.loadArrayBuffer(file.name, true);
                }
                catch (e) {
                    console.error("XSF file loading error", e);
                    VtkModule.showProgressPopup(false);
                }
            };
            reader.onerror = (e) => {
                console.error("File reading error", e);
                VtkModule.showProgressPopup(false);
            };
        };
        fileInput.click();
    });
}

void FileLoader::OpenXSFGridFileBrowser() {
    // DATAGRID_3D 전용 entry는 XSF 구조 import와 달리 grid mesh와 ChargeDensityUI entry 생성을
    // 우선하는 ApplyXSFGridParseResult() 경로로 보낸다.
    EM_ASM({
        let fileInput = document.createElement('input');
        fileInput.type = 'file';
        fileInput.multiple = false;
        fileInput.accept = '.xsf';
        fileInput.onchange = () => {
            if (fileInput.files.length == 0) {
                return;
            }
            const file = fileInput.files[0];

            VtkModule.setProgressPopupText("Loading XSF grid file", `File(${file.name}) is loading, please wait...`);
            VtkModule.showProgressPopup(true);

            const reader = new FileReader();
            reader.readAsArrayBuffer(file);
            reader.onload = () => {
                try {
                    const data = new Uint8Array(reader.result);
                    VtkModule.FS.createDataFile('/', file.name, data, true, false, true);
                    VtkModule.handleXSFGridFile(file.name);
                }
                catch (e) {
                    console.error("XSF grid file loading error", e);
                    VtkModule.showProgressPopup(false);
                }
            };
            reader.onerror = (e) => {
                console.error("File reading error", e);
                VtkModule.showProgressPopup(false);
            };
        };
        fileInput.click();
    });
}

void FileLoader::handleXSFFile(const std::string& fileName) {
    processXSFFileInBackground(fileName);
}

void FileLoader::HandleXSFGridFile(const std::string& fileName) {
    Instance().handleXSFGridFile(fileName);
}

void FileLoader::HandleStructureFile(const std::string& fileName) {
    // JS/embind entry에서는 C++ 예외가 browser boundary로 전파되지 않도록 popup, rollback,
    // 임시 파일 cleanup으로 변환한다.
    try {
        Instance().handleStructureFile(fileName);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error handling structure file {}: {}", fileName, e.what());
        FileLoader& loader = Instance();
        loader.showStructureImportErrorPopup("Import Structure Failed", e.what());
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(-1);
        }
        std::remove(("/" + fileName).c_str());
        App::Instance().ShowProgressPopup(false);
    } catch (...) {
        SPDLOG_ERROR("Unknown error handling structure file {}", fileName);
        FileLoader& loader = Instance();
        loader.showStructureImportErrorPopup(
            "Import Structure Failed",
            "Unexpected error while importing the selected structure file.");
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(-1);
        }
        std::remove(("/" + fileName).c_str());
        App::Instance().ShowProgressPopup(false);
    }
}

void FileLoader::handleXSFGridFile(const std::string& fileName) {
    processXSFGridFileInBackground(fileName);
}

void FileLoader::handleStructureFile(const std::string& fileName) {
    // 외부 메시지나 file input으로 이미 MemFS에 올라온 파일도 replace 확인 전에는 parsing을 시작하지
    // 않고 deferred 상태로 보관한다.
    if (!m_ReplaceSceneOnNextStructureImport && hasSceneDataForStructureImport()) {
        m_DeferredStructureFileName = fileName;
        m_ShowStructureReplacePopup = true;
        App::Instance().ShowProgressPopup(false);
        return;
    }

    // 사용자가 기존 scene 교체를 승인한 경우 새 import 성공/실패에 맞춰 finalize 또는 rollback할 수
    // 있도록 transaction snapshot을 시작한다.
    if (m_ReplaceSceneOnNextStructureImport) {
        beginReplaceSceneImportTransaction();
        m_ReplaceSceneOnNextStructureImport = false;
    }

    // 실제 format 판별과 parser 선택은 thread 사용 여부에 따라 processStructureFileInBackground()가 처리한다.
    processStructureFileInBackground(fileName);
}

void FileLoader::LoadArrayBuffer(const std::string& fileName, bool deleteFile) {
    // 일반 mesh loader는 확장자 기반으로 VTK/VTU/UNV reader를 고른다. 확장자가 없는 구조 파일은
    // HandleStructureFile() 쪽으로 들어와야 한다.
    std::string::size_type dotIndex = fileName.rfind('.');
    if (dotIndex == std::string::npos) {
        SPDLOG_ERROR("File name does not have an extension: {}", fileName);
        return;
    }

    std::string extension = fileName.substr(dotIndex + 1);
    if (extension.empty()) {
        SPDLOG_ERROR("File name does not have an extension: {}", fileName);
        return;
    }
    StringUtils::ToLower(extension);

    // 과거 XSF entry와 호환하기 위해 .xsf가 이 경로로 들어오면 구조 parser로 다시 위임한다.
    if (extension == "xsf") {
        try {
            SPDLOG_INFO("Processing XSF file: {}", fileName);
            Instance().handleXSFFile(fileName);
        }
        catch (const std::exception& e) {
            SPDLOG_ERROR("Error handling XSF file: {}: {}", fileName, e.what());
        }
        return;
    }

    Mesh* newMesh = nullptr;
    if (extension == "vtk") {
        newMesh = Instance().readVtkFile(fileName);
    }
    else if (extension == "vtu") {
        newMesh = Instance().readVtuFile(fileName);
    }
    else if (extension == "unv") {
        newMesh = Instance().readUnvFile(fileName);
    }

    // JS streaming handle과 MemFS 임시 파일은 reader가 데이터를 읽은 뒤 정리한다.
    Instance().CloseFile(fileName);
    if (deleteFile) {
        std::remove(fileName.c_str());
    }

    if (newMesh == nullptr) {
        SPDLOG_ERROR("Failed to load file: {}", fileName);
        return;
    }

    // VTK scene 접근은 main runtime thread에서 수행해야 하므로 DisplayNewMesh()로 되돌린다.
    runInMainRuntimeThreadSync(DisplayNewMesh, newMesh);
}

Mesh* FileLoader::readVtkFile(const std::string& fileName) {
    // legacy VTK reader progress를 App popup에 연결하고, output은 MeshManager의 volume mesh로 등록한다.
    vtkNew<vtkGenericDataObjectReader> genericReader;
    genericReader->SetFileName(fileName.c_str());
    genericReader->AddObserver(vtkCommand::ProgressEvent, m_ProgressCallback);
    genericReader->Update();

    vtkSmartPointer<vtkDataSet> volumeDataSet = vtkDataSet::SafeDownCast(genericReader->GetOutput());
    if (!volumeDataSet) {
        SPDLOG_ERROR("Failed to load file: {}", fileName);
        return nullptr;
    }
    
    const std::string fileNameOnly = fileName.substr(0, fileName.rfind('.'));
    Mesh* newMesh = MeshManager::Instance().InsertMesh(fileNameOnly.c_str(), nullptr, nullptr, volumeDataSet);
    return newMesh;
}

Mesh* FileLoader::readVtuFile(const std::string& fileName) {
    // VTU는 vtkXMLUnstructuredGridReader output을 그대로 volume dataset으로 사용한다.
    vtkNew<vtkXMLUnstructuredGridReader> reader;
    reader->SetFileName(fileName.c_str());    
    reader->AddObserver(vtkCommand::ProgressEvent, m_ProgressCallback);
    reader->Update();

    vtkSmartPointer<vtkUnstructuredGrid> volumeDataSet = reader->GetOutput();
    if (!volumeDataSet) {
        SPDLOG_ERROR("Failed to load file: {}", fileName);
        return nullptr;
    }

    const std::string fileNameOnly = fileName.substr(0, fileName.rfind('.'));
    Mesh* newMesh = MeshManager::Instance().InsertMesh(fileNameOnly.c_str(), nullptr, nullptr, volumeDataSet);
    return newMesh;
}

Mesh* FileLoader::readUnvFile(const std::string& fileName) {
    // UNV reader는 edge/face/volume grid와 group 정보를 함께 만들기 때문에 MeshGroup도 이동한다.
    UnvReaderUPtr unvReader = UnvReader::New(fileName.c_str());
    if (!unvReader) {
        SPDLOG_ERROR("Failed to create UNV reader: {}", fileName);
        return nullptr;
    }

    if (!unvReader->ReadUnvFile()) {
        SPDLOG_ERROR("Failed to read UNV file: {}", fileName);
        return nullptr;
    }

    const std::string fileNameOnly = fileName.substr(0, fileName.rfind('.'));
    Mesh* newMesh = MeshManager::Instance().InsertMesh(fileNameOnly.c_str(), 
        unvReader->GetEdgeMesh(), unvReader->GetFaceMesh(), unvReader->GetVolumeMesh());

    if (unvReader->GetMeshGroupCount() > 0) {
        newMesh->SetMeshGroups(unvReader->MoveMeshGroups());
    }

    return newMesh;
}

void FileLoader::OpenFileStreamingBrowser(bool useMainThread) {
    // File System Access API를 지원하는 browser에서는 파일 stream을 직접 읽어 WASM heap buffer와
    // WriteChunk()를 반복 호출한다.
    EM_ASM({
        (async () => {
            try {
                const [fileHandle] = await window.showOpenFilePicker({
                    types: [
                      {
                        description: "Mesh files",
                        accept: {
                          "application/octet-stream": [".vtk", ".vtu", ".unv"],
                          "text/plain": [".vtk", ".vtu", ".unv"]
                        }
                      }
                    ],
                    excludeAcceptAllOption: true,
                    multiple: false
                });
                const file = await fileHandle.getFile();
                const stream = file.stream();
                const reader = stream.getReader();
                
                VtkModule.setProgressPopupText("Loading file", `File(${file.name}) is loading, please wait...`);
                VtkModule.showProgressPopup(true);

                // JS chunk -> WASM heap -> C FILE* 순서로 복사한 뒤 즉시 heap buffer를 해제한다.
                let offset = 0;
                while (true) {
                    const { done, value } = await reader.read();
                    if (done) {
                        break;
                    }
                    
                    const buffer = VtkModule._malloc(value.length);
                    VtkModule.HEAPU8.set(value, buffer);
                    VtkModule.writeChunk(file.name, offset, buffer, value.length);
                    VtkModule._free(buffer);

                    offset += value.length;
                    console.log(`Read ${offset} bytes from file: ${file.name} - ${(offset/file.size * 100).toFixed(2)}%`);
                }

                const useMainThread = $0;
                if (useMainThread === 1) {
                    VtkModule.loadArrayBuffer(file.name, true);
                    VtkModule.showProgressPopup(false);
                }
                else if (useMainThread === 0) {
                    VtkModule.processFileInBackground(file.name, true);
                }
            } catch (e) {
                console.error("File reading error:", e);
            }
        })();
    }, useMainThread);
}

void FileLoader::WriteChunk(const std::string& fileName, int32_t offset, uintptr_t data, int32_t length) {
    // 파일별 handle은 첫 chunk에서 열고 CloseFile()까지 재사용한다.
    FILE*& file = s_FileMap[fileName];
    
    if (!file) {
        file = fopen(fileName.c_str(), "wb+");
        if (!file) {
            SPDLOG_ERROR("Failed to open file: {}", fileName);
            return;
        }
    }

    if (fseek(file, offset, SEEK_SET) != 0) {
        SPDLOG_ERROR("Failed to seek file: {}", fileName);
        return;
    }

    // JS에서 넘긴 pointer는 WASM heap 내부 주소이므로 C FILE*에 그대로 byte copy한다.
    size_t written = fwrite(reinterpret_cast<void*>(data), 1, length, file);
    if (written != static_cast<size_t>(length)) {
        SPDLOG_ERROR("Failed to write data to file: {}", fileName);
    }

    fflush(file);
}

void FileLoader::CloseFile(const std::string& fileName) {
    // 누락된 close는 다음 같은 이름 import와 browser memory 사용량에 영향을 주므로 명시적으로 map에서 제거한다.
    auto it = s_FileMap.find(fileName);
    if (it != s_FileMap.end()) {
        fclose(it->second);
        s_FileMap.erase(it);
    }
}

void FileLoader::progressCallback(vtkObject* caller, long unsigned int eventId, void* clientData, void* callData) {
    // VTK reader progress는 0.0~1.0 double이며 App popup과 log에 동시에 반영한다.
    vtkAlgorithm* reader = static_cast<vtkAlgorithm*>(caller);
    FileLoader* fileLoader = static_cast<FileLoader*>(clientData);

    double progress = reader->GetProgress();
    App::Instance().SetProgress(static_cast<float>(progress));
    SPDLOG_INFO("Loading object - Progress: {:.2f}%", progress * 100.0);
}

void FileLoader::ProcessFileInBackground(const std::string& fileName, bool deleteFile) {
    FileLoader::Instance().processFileInBackground(fileName, deleteFile);
}

void FileLoader::processFileInBackground(const std::string& fileName, bool deleteFile) {
#if !defined(__EMSCRIPTEN_PTHREADS__)
    // VS Code/WebView non-pthread build에서는 별도 worker thread가 없으므로 현재 runtime thread에서
    // loading을 끝내고 progress popup을 닫는다.
    try {
        LoadArrayBuffer(fileName, deleteFile);
        App::Instance().ShowProgressPopup(false);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error loading file: {}", e.what());
        App::Instance().ShowProgressPopup(false);
    }
    return;
#endif

    // pthread build에서는 이전 mesh loading thread가 남아 있으면 합류한 뒤 새 loading을 시작한다.
    if (m_LoadingThread.joinable()) {
        m_LoadingThread.join();
    }
    
    // reader 작업은 background에서 수행하고, Mesh actor 등록은 LoadArrayBuffer() 내부의
    // runInMainRuntimeThreadSync()가 main runtime thread로 되돌린다.
    m_LoadingThread = std::thread([this, fileName, deleteFile]() {
        try {
            LoadArrayBuffer(fileName, deleteFile);
            App::Instance().ShowProgressPopup(false);
        } catch (const std::exception& e) {
            SPDLOG_ERROR("Error loading file: {}", e.what());
            App::Instance().ShowProgressPopup(false);
        }
    });
    
    m_LoadingThread.detach();
}

void FileLoader::processStructureFileInBackground(const std::string& fileName) {
#if !defined(__EMSCRIPTEN_PTHREADS__)
    // non-pthread build에서는 routing과 parsing이 모두 현재 thread에서 이어진다.
    routeStructureFileInBackground(fileName);
    return;
#endif

    // pthread build에서는 format detector가 파일 내용을 읽을 수 있으므로 routing 자체도 background로 보낸다.
    if (m_StructureRoutingThread.joinable()) {
        m_StructureRoutingThread.join();
    }

    m_StructureRoutingThread = std::thread([this, fileName]() {
        routeStructureFileInBackground(fileName);
    });

    m_StructureRoutingThread.detach();
}

void FileLoader::routeStructureFileInBackground(const std::string& fileName) {
    const std::string filePath = "/" + fileName;
    try {
        // 확장자보다 content marker를 우선해 XSF grid, CHGCAR, no-extension POSCAR 같은 파일을
        // 일반 구조 import entry 하나에서 처리한다.
        const StructureFileKind kind = detectStructureFileKind(filePath, fileName);

        // parser는 format별 process...InBackground()가 담당하고, 여기서는 routing 실패만 popup payload로 변환한다.
        switch (kind) {
            case StructureFileKind::XsfGrid:
                SPDLOG_INFO("Detected DATAGRID_3D in structure file: {}", fileName);
                processXSFGridFileInBackground(fileName);
                return;
            case StructureFileKind::Chgcar:
                SPDLOG_INFO("Detected CHGCAR structure file: {}", fileName);
                processChgcarFileInBackground(fileName);
                return;
            case StructureFileKind::Xsf:
                SPDLOG_INFO("Detected XSF structure file: {}", fileName);
                processXSFFileInBackground(fileName);
                return;
            case StructureFileKind::Poscar:
                SPDLOG_INFO("Detected POSCAR/CONTCAR structure file: {}", fileName);
                processPOSCARFileInBackground(fileName);
                return;
            case StructureFileKind::Cif:
                SPDLOG_INFO("Detected CIF structure file: {}", fileName);
                processCIFFileInBackground(fileName);
                return;
            case StructureFileKind::Mol:
                SPDLOG_INFO("Detected MOL structure file: {}", fileName);
                processMOLFileInBackground(fileName);
                return;
            case StructureFileKind::Fdf:
                SPDLOG_INFO("Detected FDF structure file: {}", fileName);
                processFDFFileInBackground(fileName);
                return;
            case StructureFileKind::Unknown:
                break;
        }

        // 어느 detector에도 걸리지 않으면 main runtime thread에서 error popup과 임시 파일 삭제를 처리한다.
        auto* task = new StructureImportErrorTask{
            "Import Structure Failed",
            "Unsupported structure file format. Expected XSF, XSF DATAGRID_3D, CHGCAR, POSCAR, CONTCAR, CIF, MOL, or FDF.",
            filePath
        };
        runInMainRuntimeThreadAsync(ApplyStructureImportError, task);
    } catch (const std::exception& e) {
        // format detector가 file stream이나 parser preview에서 예외를 던진 경우도 UI thread popup으로 통일한다.
        SPDLOG_ERROR("Error routing structure file {}: {}", fileName, e.what());
        auto* task = new StructureImportErrorTask{
            "Import Structure Failed",
            e.what(),
            filePath
        };
        runInMainRuntimeThreadAsync(ApplyStructureImportError, task);
    } catch (...) {
        // 알 수 없는 예외는 상세 정보 없이도 replace transaction rollback과 progress popup close가 보장되도록 한다.
        SPDLOG_ERROR("Unknown error routing structure file {}", fileName);
        auto* task = new StructureImportErrorTask{
            "Import Structure Failed",
            "Unexpected error while routing the selected structure file.",
            filePath
        };
        runInMainRuntimeThreadAsync(ApplyStructureImportError, task);
    }
}

void FileLoader::processXSFFileInBackground(const std::string& fileName) {
#if !defined(__EMSCRIPTEN_PTHREADS__)
    // non-pthread build에서는 parser를 즉시 실행하고 apply callback도 runInMainRuntimeThreadAsync()에서
    // 직접 호출된다.
    SPDLOG_INFO("Starting XSF file processing (single-thread): {}", fileName);
    std::string filePath = "/" + fileName;

    atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
    loader.SetProgressCallback([](float progress) {
        App::Instance().SetProgress(progress);
    });

    auto result = loader.loadXSFFile(filePath);
    auto* task = new XsfParseTask { std::move(result), filePath };
    runInMainRuntimeThreadAsync(ApplyXSFParseResult, task);
    return;
#endif

    // XSF parser는 FileIOManager 공통 ParseResult를 만들고, scene 적용은 ApplyXSFParseResult()에 위임한다.
    if (m_XsfLoadingThread.joinable()) {
        m_XsfLoadingThread.join();
    }

    m_XsfLoadingThread = std::thread([this, fileName]() {
        SPDLOG_INFO("Starting XSF file processing (background): {}", fileName);
        std::string filePath = "/" + fileName;

        atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
        loader.SetProgressCallback([](float progress) {
            App::Instance().SetProgress(progress);
        });

        auto result = loader.loadXSFFile(filePath);
        auto* task = new XsfParseTask { std::move(result), filePath };

        runInMainRuntimeThreadAsync(ApplyXSFParseResult, task);
    });

    m_XsfLoadingThread.detach();
}

void FileLoader::processXSFGridFileInBackground(const std::string& fileName) {
#if !defined(__EMSCRIPTEN_PTHREADS__)
    // XSF grid는 DATAGRID_3D values가 커질 수 있지만 non-pthread build에서는 현재 runtime thread에서 처리한다.
    SPDLOG_INFO("Starting XSF grid file processing (single-thread): {}", fileName);
    std::string filePath = "/" + fileName;

    atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
    loader.SetProgressCallback([](float progress) {
        App::Instance().SetProgress(progress);
    });

    auto result = loader.load3DGridXSFFile(filePath);
    auto* task = new XsfGridParseTask { std::move(result), filePath };
    runInMainRuntimeThreadAsync(ApplyXSFGridParseResult, task);
    return;
#endif

    // pthread build에서는 grid parsing과 downsample result 구성을 background thread로 분리한다.
    if (m_XsfGridLoadingThread.joinable()) {
        m_XsfGridLoadingThread.join();
    }

    m_XsfGridLoadingThread = std::thread([this, fileName]() {
        SPDLOG_INFO("Starting XSF grid file processing (background): {}", fileName);
        std::string filePath = "/" + fileName;

        atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
        loader.SetProgressCallback([](float progress) {
            App::Instance().SetProgress(progress);
        });

        auto result = loader.load3DGridXSFFile(filePath);
        auto* task = new XsfGridParseTask { std::move(result), filePath };

        runInMainRuntimeThreadAsync(ApplyXSFGridParseResult, task);
    });

    m_XsfGridLoadingThread.detach();
}

void FileLoader::processChgcarFileInBackground(const std::string& fileName) {
#if !defined(__EMSCRIPTEN_PTHREADS__)
    // CHGCAR는 구조 block과 volumetric block을 함께 파싱하며 parser progress를 App popup에 전달한다.
    SPDLOG_INFO("Starting CHGCAR file processing (single-thread): {}", fileName);
    const std::string filePath = "/" + fileName;

    auto result = atoms::infrastructure::ChgcarParser::parse(
        filePath,
        [](float progress) {
            App::Instance().SetProgress(progress);
        });

    auto* task = new ChgcarParseTask{std::move(result), filePath};
    runInMainRuntimeThreadAsync(ApplyChgcarParseResult, task);
    return;
#endif

    // density/magnetization vector가 큰 경우가 많아 pthread build에서는 별도 thread에서 parser를 실행한다.
    if (m_ChgcarLoadingThread.joinable()) {
        m_ChgcarLoadingThread.join();
    }

    m_ChgcarLoadingThread = std::thread([fileName]() {
        SPDLOG_INFO("Starting CHGCAR file processing (background): {}", fileName);
        const std::string filePath = "/" + fileName;

        auto result = atoms::infrastructure::ChgcarParser::parse(
            filePath,
            [](float progress) {
                App::Instance().SetProgress(progress);
            });

        auto* task = new ChgcarParseTask{std::move(result), filePath};
        runInMainRuntimeThreadAsync(ApplyChgcarParseResult, task);
    });

    m_ChgcarLoadingThread.detach();
}

void FileLoader::processPOSCARFileInBackground(const std::string& fileName) {
#if !defined(__EMSCRIPTEN_PTHREADS__)
    // POSCAR/CONTCAR는 공통 ParseResult만 만들고 적용은 XSF 계열과 유사한 structure 등록 경로를 탄다.
    SPDLOG_INFO("Starting POSCAR file processing (single-thread): {}", fileName);
    const std::string filePath = "/" + fileName;

    atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
    auto result = loader.loadPOSCARFile(filePath);
    App::Instance().SetProgress(1.0f);

    auto* task = new PoscarParseTask{std::move(result), filePath};
    runInMainRuntimeThreadAsync(ApplyPOSCARParseResult, task);
    return;
#endif

    // POSCAR parser thread는 m_PoscarLoadingThread를 사용한다. 현재 CIF/MOL 경로도 이 thread slot을 공유한다.
    if (m_PoscarLoadingThread.joinable()) {
        m_PoscarLoadingThread.join();
    }

    m_PoscarLoadingThread = std::thread([fileName]() {
        SPDLOG_INFO("Starting POSCAR file processing (background): {}", fileName);
        const std::string filePath = "/" + fileName;

        atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
        auto result = loader.loadPOSCARFile(filePath);
        App::Instance().SetProgress(1.0f);

        auto* task = new PoscarParseTask{std::move(result), filePath};
        runInMainRuntimeThreadAsync(ApplyPOSCARParseResult, task);
    });

    m_PoscarLoadingThread.detach();
}

void FileLoader::processMOLFileInBackground(const std::string& fileName) {
#if !defined(__EMSCRIPTEN_PTHREADS__)
    // MOL parser 결과는 공통 ParseResult라 현재 POSCAR apply callback을 재사용한다.
    SPDLOG_INFO("Starting MOL file processing (single-thread): {}", fileName);
    const std::string filePath = "/" + fileName;

    atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
    auto result = loader.loadMOLFile(filePath);
    App::Instance().SetProgress(1.0f);

    auto* task = new PoscarParseTask{std::move(result), filePath};
    runInMainRuntimeThreadAsync(ApplyPOSCARParseResult, task);
    return;
#endif

    // 별도 MolParseTask/ApplyMOLParseResult가 존재하지만 현재 routing은 POSCAR 공통 callback으로 연결되어 있다.
    if (m_PoscarLoadingThread.joinable()) {
        m_PoscarLoadingThread.join();
    }

    m_PoscarLoadingThread = std::thread([fileName]() {
        const std::string filePath = "/" + fileName;

        atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
        auto result = loader.loadMOLFile(filePath);
        App::Instance().SetProgress(1.0f);

        auto* task = new PoscarParseTask{std::move(result), filePath};
        runInMainRuntimeThreadAsync(ApplyPOSCARParseResult, task);
    });

    m_PoscarLoadingThread.detach();
}

void FileLoader::processCIFFileInBackground(const std::string& fileName) {
#if !defined(__EMSCRIPTEN_PTHREADS__)
    // CIF parser 결과는 공통 ParseResult라 현재 POSCAR apply callback을 재사용한다.
    SPDLOG_INFO("Starting CIF file processing (single-thread): {}", fileName);
    const std::string filePath = "/" + fileName;

    atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
    auto result = loader.loadCIFFile(filePath);

    App::Instance().SetProgress(1.0f);

    auto* task = new PoscarParseTask{std::move(result), filePath};
    runInMainRuntimeThreadAsync(ApplyPOSCARParseResult, task);
    return;
#endif

    // 별도 CifParseTask/ApplyCIFParseResult가 존재하지만 현재 routing은 POSCAR 공통 callback으로 연결되어 있다.
    if (m_PoscarLoadingThread.joinable()) {
        m_PoscarLoadingThread.join();
    }

    m_PoscarLoadingThread = std::thread([fileName]() {
        const std::string filePath = "/" + fileName;

        atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
        auto result = loader.loadCIFFile(filePath);
        App::Instance().SetProgress(1.0f);

        auto* task = new PoscarParseTask{std::move(result), filePath};
        runInMainRuntimeThreadAsync(ApplyPOSCARParseResult, task);
    });

    m_PoscarLoadingThread.detach();
}

void FileLoader::processFDFFileInBackground(const std::string& fileName) {
#if !defined(__EMSCRIPTEN_PTHREADS__)
    // FDF는 SIESTA 구조를 공통 ParseResult로 정규화한 뒤 POSCAR 적용 경로를 재사용한다.
    SPDLOG_INFO("Starting FDF file processing (single-thread): {}", fileName);
    const std::string filePath = "/" + fileName;

    atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
    auto result = loader.loadFDFFile(filePath);
    App::Instance().SetProgress(1.0f);

    auto* task = new FdfParseTask{std::move(result), filePath};
    runInMainRuntimeThreadAsync(ApplyFDFParseResult, task);
    return;
#endif

    // FDF parser는 POSCAR/CIF/MOL과 별도 thread slot을 사용해 동시에 남은 작업을 명확히 구분한다.
    if (m_FdfLoadingThread.joinable()) {
        m_FdfLoadingThread.join();
    }

    m_FdfLoadingThread = std::thread([fileName]() {
        SPDLOG_INFO("Starting FDF file processing (background): {}", fileName);
        const std::string filePath = "/" + fileName;

        atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
        auto result = loader.loadFDFFile(filePath);
        App::Instance().SetProgress(1.0f);

        auto* task = new FdfParseTask{std::move(result), filePath};
        runInMainRuntimeThreadAsync(ApplyFDFParseResult, task);
    });

    m_FdfLoadingThread.detach();
}

void FileLoader::DisplayNewMesh(int dummy, const void* mesh) {
    // LoadArrayBuffer()가 만든 Mesh는 VTK actor 등록만 main runtime thread에서 수행한다.
    const Mesh* newMesh = static_cast<const Mesh*>(mesh);
    VtkViewer::Instance().AddActor(newMesh->GetVolumeMeshActor(), true);
}

void FileLoader::ApplyXSFParseResult(int dummy, const void* data) {
    // background parser가 new로 넘긴 payload는 main runtime thread에서 unique_ptr로 회수한다.
    std::unique_ptr<XsfParseTask> task(static_cast<XsfParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    // 모든 성공/실패 경로에서 MemFS 임시 파일과 progress popup을 정리한다.
    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary XSF file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

    // parser 실패는 scene 상태를 만들기 전이므로 popup과 replace transaction rollback만 처리한다.
    FileLoader& loader = FileLoader::Instance();
    if (!task->result.success) {
        SPDLOG_ERROR("Failed to parse XSF file: {}", task->result.errorMessage);
        loader.showStructureImportErrorPopup("Import Structure Failed", task->result.errorMessage);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(-1);
        }
        finishWithCleanup();
        return;
    }

    // MemFS absolute path에서 표시용 파일명만 추출한다.
    std::string fileNameOnly = task->filePath;
    size_t lastSlash = fileNameOnly.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        fileNameOnly = fileNameOnly.substr(lastSlash + 1);
    }
    if (fileNameOnly.empty()) {
        fileNameOnly = "XSF";
    }

    // 구조 mesh id를 먼저 등록한 뒤 AtomsTemplate가 atom, bond, cell renderer 상태를 구성한다.
    int32_t structureId = -1;
    bool applySuccess = false;
    std::string failureReason;
    try {
        structureId = MeshManager::Instance().RegisterXsfStructure(fileNameOnly);
        if (structureId < 0) {
            throw std::runtime_error("Failed to register XSF structure");
        }
        AtomsTemplate::Instance().SetCurrentStructureId(structureId);
        AtomsTemplate::Instance().RegisterStructure(structureId, fileNameOnly);
        AtomsTemplate::Instance().SetLoadedFileName(fileNameOnly);
        applySuccess = AtomsTemplate::Instance().LoadXSFParsedData(task->result);
    }
    catch (const std::exception& e) {
        SPDLOG_ERROR("Error applying XSF data: {}", e.what());
        failureReason = e.what();
        applySuccess = false;
    }

    // structure 등록 후 apply가 실패하면 새 structure를 제거하거나 replace transaction을 rollback한다.
    if (!applySuccess) {
        if (failureReason.empty()) {
            failureReason = "Failed to apply parsed XSF data.";
        }
        loader.showStructureImportErrorPopup("Import Structure Failed", failureReason);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(structureId);
        } else if (structureId >= 0) {
            AtomsTemplate::Instance().RemoveStructure(structureId);
            MeshManager::Instance().DeleteXsfStructure(structureId);
        }
        finishWithCleanup();
        return;
    }

    // replace import가 성공했으면 이전 scene을 제거하고, 새 structure 기준으로 camera를 초기화한다.
    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}

void FileLoader::ApplyXSFGridParseResult(int dummy, const void* data) {
    // XSF grid payload는 grid vector가 클 수 있으므로 ownership 이전을 즉시 끝낸다.
    std::unique_ptr<XsfGridParseTask> task(static_cast<XsfGridParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    // grid import는 여러 중간 객체를 만들기 때문에 성공/실패 모든 경로에서 임시 파일과 popup을 정리한다.
    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary XSF grid file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

    // DATAGRID_3D parser 자체가 실패한 경우 아직 structure mesh가 없으므로 rollback 대상 id는 없다.
    FileLoader& loader = FileLoader::Instance();
    if (!task->result.success) {
        SPDLOG_ERROR("Failed to parse XSF grid file: {}", task->result.errorMessage);
        loader.showStructureImportErrorPopup("Import Structure Failed", task->result.errorMessage);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(-1);
        }
        finishWithCleanup();
        return;
    }

    // 표시 이름과 structure id를 먼저 준비한다. 이후 grid mesh들은 이 structure 아래에 등록된다.
    std::string fileNameOnly = task->filePath;
    size_t lastSlash = fileNameOnly.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        fileNameOnly = fileNameOnly.substr(lastSlash + 1);
    }
    if (fileNameOnly.empty()) {
        fileNameOnly = "XSF Grid";
    }
    int32_t structureId = -1;
    bool applySuccess = true;
    std::string failureReason;

    try {
        // XSF grid 전체를 대표하는 structure를 등록하고 현재 structure/loaded file 상태를 갱신한다.
        structureId = MeshManager::Instance().RegisterXsfStructure(fileNameOnly);
        if (structureId < 0) {
            throw std::runtime_error("Failed to register XSF grid structure");
        }

        AtomsTemplate::Instance().SetCurrentStructureId(structureId);
        AtomsTemplate::Instance().RegisterStructure(structureId, fileNameOnly);
        AtomsTemplate::Instance().SetLoadedFileName(fileNameOnly);

        MeshManager& meshManager = MeshManager::Instance();
        std::vector<atoms::ui::ChargeDensityUI::GridDataEntry> gridEntries;
        int gridIndex = 1;
        for (auto& gridSet : task->result.grids) {
            // high/medium/low grid 중 UI entry로 넘길 원본 값을 고른다. 고해상도 값이 비어 있으면
            // downsampled fallback을 사용한다.
            auto& gridHigh = gridSet.high;
            auto& gridMedium = gridSet.medium;
            auto& gridLow = gridSet.low;
            atoms::infrastructure::FileIOManager::Grid3DResult* simpleSource = &gridHigh;
            if (simpleSource->values.empty() && gridSet.hasMedium) {
                simpleSource = &gridMedium;
            }
            if (simpleSource->values.empty() && gridSet.hasLow) {
                simpleSource = &gridLow;
            }
            // label이 없는 DATAGRID block은 mesh tree와 UI list에서 구분되도록 순번 기반 이름을 부여한다.
            if (gridHigh.label.empty()) {
                std::string label = "noname_";
                if (gridIndex < 10) {
                    label += "0";
                }
                label += std::to_string(gridIndex);
                gridHigh.label = label;
                gridMedium.label = label;
                gridLow.label = label;
            }
            vtkSmartPointer<vtkDataSet> highDataSet;
            vtkSmartPointer<vtkDataSet> mediumDataSet;
            vtkSmartPointer<vtkDataSet> lowDataSet;
            vtkSmartPointer<vtkDataSet> highVolumeDataSet;
            vtkSmartPointer<vtkDataSet> mediumVolumeDataSet;
            vtkSmartPointer<vtkDataSet> lowVolumeDataSet;
            // 축 정렬 grid는 vtkImageData로 직접 쓰고, 기울어진 cell grid는 vtkStructuredGrid로 보존한 뒤
            // volume rendering용 image data를 별도로 resample한다.
            if (isAxisAlignedGrid(gridHigh.vectors)) {
                highDataSet = createImageData(gridHigh);
                if (gridSet.hasMedium && !gridMedium.values.empty()) {
                    mediumDataSet = createImageData(gridMedium);
                }
                if (gridSet.hasLow && !gridLow.values.empty()) {
                    lowDataSet = createImageData(gridLow);
                }
                highVolumeDataSet = highDataSet;
                mediumVolumeDataSet = mediumDataSet;
                lowVolumeDataSet = lowDataSet;
            }
            else {
                vtkSmartPointer<vtkStructuredGrid> highStructured = createStructuredGrid(gridHigh);
                highDataSet = highStructured;
                if (gridSet.hasMedium && !gridMedium.values.empty()) {
                    vtkSmartPointer<vtkStructuredGrid> mediumStructured = createStructuredGrid(gridMedium);
                    mediumDataSet = mediumStructured;
                    mediumVolumeDataSet = resampleStructuredGridToImage(mediumStructured, gridMedium.dims);
                }
                if (gridSet.hasLow && !gridLow.values.empty()) {
                    vtkSmartPointer<vtkStructuredGrid> lowStructured = createStructuredGrid(gridLow);
                    lowDataSet = lowStructured;
                    lowVolumeDataSet = resampleStructuredGridToImage(lowStructured, gridLow.dims);
                }
                highVolumeDataSet = resampleStructuredGridToImage(highStructured, gridHigh.dims);
            }
            Mesh* mesh = meshManager.InsertMesh(gridHigh.label.c_str(), nullptr, nullptr, highDataSet, structureId);
            if (mesh == nullptr) {
                failureReason = "Failed to create mesh from DATAGRID_3D data.";
                applySuccess = false;
                break;
            }
            // Mesh tree의 surface/volume 품질 데이터와 ChargeDensityUI의 raw grid entry는 서로 다른
            // 소비자를 갖기 때문에 둘 다 같은 import 단계에서 구성한다.
            mesh->SetVolumeQualityDataSets(highDataSet, mediumDataSet, lowDataSet,
                highVolumeDataSet, mediumVolumeDataSet, lowVolumeDataSet);
            mesh->SetVolumeMeshVisibility(true);
            if (simpleSource && !simpleSource->values.empty()) {
                atoms::ui::ChargeDensityUI::GridDataEntry entry;
                entry.name = simpleSource->label;
                entry.dims = { simpleSource->dims[0], simpleSource->dims[1], simpleSource->dims[2] };
                entry.origin[0] = simpleSource->origin[0];
                entry.origin[1] = simpleSource->origin[1];
                entry.origin[2] = simpleSource->origin[2];
                for (int i = 0; i < 3; ++i) {
                    for (int j = 0; j < 3; ++j) {
                        entry.vectors[i][j] = simpleSource->vectors[i][j];
                    }
                }
                entry.coordinateConvention = simpleSource->coordinateConvention;
                entry.values = std::move(simpleSource->values);
                gridEntries.push_back(std::move(entry));
            }
            ++gridIndex;
        }

        // ChargeDensityUI에는 grid raw values를 넘기고, ModelTree advanced surface/volume visibility는
        // import 직후 모두 숨김으로 초기화한다.
        if (!gridEntries.empty()) {
            if (auto* cdUI = AtomsTemplate::Instance().chargeDensityUI()) {
                cdUI->setGridDataEntries(std::move(gridEntries));
            }

            // XSF grid import 초기 상태: Isosurface 첫 번째 데이터만 표시되도록
            // Advanced(Surface/Volume) visibility 상태는 모두 숨김으로 초기화한다.
            AtomsTemplate::Instance().SetAllChargeDensityAdvancedGridVisible(
                structureId, false, false);
            AtomsTemplate::Instance().SetAllChargeDensityAdvancedGridVisible(
                structureId, true, false);
        }

        // DATAGRID_3D 파일에 ATOMS/cell payload가 있으면 같은 structure에 atomistic scene도 함께 적용한다.
        if (applySuccess && !task->result.atoms.empty()) {
            auto payload = std::make_unique<XsfGridAtomsPayload>();
            payload->structureName = fileNameOnly;
            payload->structureId = structureId;
            payload->atoms = task->result.atoms;
            payload->hasCellVectors = task->result.hasCellVectors;
            payload->cellVectorsConsistent = task->result.cellVectorsConsistent;
            if (payload->hasCellVectors) {
                for (int i = 0; i < 3; ++i) {
                    for (int j = 0; j < 3; ++j) {
                        payload->cellVectors[i][j] = task->result.cellVectors[i][j];
                    }
                }
            }

            // 여러 DATAGRID block의 cell vector가 다르면 atoms는 적용하되 unit cell rendering은 건너뛴다.
            const bool renderCell = payload->hasCellVectors && payload->cellVectorsConsistent;
            applySuccess = loader.applyXsfGridAtomsPayload(*payload, renderCell);
            if (!applySuccess && failureReason.empty()) {
                failureReason = "Failed to apply atomic data from XSF grid.";
            }
            if (applySuccess && payload->hasCellVectors && !payload->cellVectorsConsistent) {
                loader.m_XsfGridCellWarningText =
                    "Cell vectors differ across DATAGRID_3D blocks. Cell rendering was skipped.";
                loader.m_ShowXsfGridCellWarningPopup = true;
            }
        }
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error applying XSF grid data: {}", e.what());
        failureReason = e.what();
        applySuccess = false;
    }

    // grid mesh 또는 atoms payload 적용 중 실패한 경우 새 structure와 관련 mesh를 제거한다.
    if (!applySuccess) {
        if (failureReason.empty()) {
            failureReason = "Failed to apply parsed XSF grid data.";
        }
        loader.showStructureImportErrorPopup("Import Structure Failed", failureReason);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(structureId);
        } else if (structureId >= 0) {
            AtomsTemplate::Instance().RemoveStructure(structureId);
            MeshManager::Instance().DeleteXsfStructure(structureId);
        }
        finishWithCleanup();
        return;
    }

    // replace import 성공 시 이전 scene을 제거하고 새 grid structure 기준으로 view를 초기화한다.
    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}

void FileLoader::ApplyChgcarParseResult(int dummy, const void* data) {
    // parser thread가 넘긴 CHGCAR 결과 ownership을 main runtime thread에서 회수한다.
    std::unique_ptr<ChgcarParseTask> task(static_cast<ChgcarParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    // CHGCAR는 파일 크기가 큰 경우가 많으므로 성공 여부와 관계없이 임시 파일을 즉시 제거한다.
    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary CHGCAR file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

    // parser 실패는 scene 적용 전 단계라 popup, rollback, cleanup만 수행한다.
    FileLoader& loader = FileLoader::Instance();
    if (!task->result.success) {
        SPDLOG_ERROR("Failed to parse CHGCAR file: {}", task->result.errorMessage);
        loader.showStructureImportErrorPopup("Import Structure Failed", task->result.errorMessage);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(-1);
        }
        finishWithCleanup();
        return;
    }

    // 표시용 파일명을 준비하고 CHGCAR structure id를 등록한다.
    std::string fileNameOnly = task->filePath;
    size_t lastSlash = fileNameOnly.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        fileNameOnly = fileNameOnly.substr(lastSlash + 1);
    }
    if (fileNameOnly.empty()) {
        fileNameOnly = "CHGCAR";
    }

    int32_t structureId = -1;
    bool applySuccess = false;
    std::string failureReason;
    try {
        // LoadChgcarParsedData()가 lattice/atoms와 density/magnetization data를 한 번에 반영한다.
        structureId = MeshManager::Instance().RegisterXsfStructure(fileNameOnly);
        if (structureId < 0) {
            throw std::runtime_error("Failed to register CHGCAR structure");
        }
        AtomsTemplate::Instance().SetCurrentStructureId(structureId);
        AtomsTemplate::Instance().RegisterStructure(structureId, fileNameOnly);

        applySuccess = AtomsTemplate::Instance().LoadChgcarParsedData(task->result);
        if (applySuccess) {
            AtomsTemplate::Instance().SetLoadedFileName(fileNameOnly);
            SPDLOG_INFO("CHGCAR file loaded successfully: {}", fileNameOnly);
        } else {
            SPDLOG_ERROR("Failed to apply CHGCAR parse result: {}", fileNameOnly);
            failureReason = "Failed to apply parsed CHGCAR data.";
        }
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error applying CHGCAR data: {}", e.what());
        failureReason = e.what();
        applySuccess = false;
    }

    // 적용 실패 시 구조 등록 이후 생성된 Mesh/AtomsTemplate 상태를 제거하거나 transaction rollback한다.
    if (!applySuccess) {
        if (failureReason.empty()) {
            failureReason = "Failed to import CHGCAR data.";
        }
        loader.showStructureImportErrorPopup("Import Structure Failed", failureReason);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(structureId);
        } else if (structureId >= 0) {
            AtomsTemplate::Instance().RemoveStructure(structureId);
            MeshManager::Instance().DeleteXsfStructure(structureId);
        }
        finishWithCleanup();
        return;
    }

    // 성공한 replace import는 이전 scene 삭제를 확정하고 viewer camera를 새 bounds에 맞게 reset한다.
    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}

void FileLoader::ApplyPOSCARParseResult(int dummy, const void* data) {
    // POSCAR, CONTCAR 그리고 현재 CIF/MOL 공통 callback 경로가 이 payload 타입을 사용한다.
    std::unique_ptr<PoscarParseTask> task(static_cast<PoscarParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    // parser/apply 모든 경로에서 MemFS 파일과 progress popup을 정리한다.
    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary POSCAR file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

    // 공통 ParseResult 실패는 아직 structure 등록 전이므로 rollback id 없이 처리한다.
    FileLoader& loader = FileLoader::Instance();
    if (!task->result.success) {
        SPDLOG_ERROR("Failed to parse POSCAR file: {}", task->result.errorMessage);
        loader.showStructureImportErrorPopup("Import Structure Failed", task->result.errorMessage);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(-1);
        }
        finishWithCleanup();
        return;
    }

    // POSCAR/CONTCAR는 확장자가 없을 수 있어 filePath 마지막 segment를 그대로 표시 이름으로 쓴다.
    std::string fileNameOnly = task->filePath;
    size_t lastSlash = fileNameOnly.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        fileNameOnly = fileNameOnly.substr(lastSlash + 1);
    }
    if (fileNameOnly.empty()) {
        fileNameOnly = "POSCAR";
    }

    int32_t structureId = -1;
    bool applySuccess = false;
    std::string failureReason;
    try {
        // LoadPOSCARParsedData()는 공통 ParseResult를 atom/cell renderer 상태로 반영한다.
        structureId = MeshManager::Instance().RegisterXsfStructure(fileNameOnly);
        if (structureId < 0) {
            throw std::runtime_error("Failed to register POSCAR structure");
        }
        AtomsTemplate::Instance().SetCurrentStructureId(structureId);
        AtomsTemplate::Instance().RegisterStructure(structureId, fileNameOnly);
        AtomsTemplate::Instance().SetLoadedFileName(fileNameOnly);
        applySuccess = AtomsTemplate::Instance().LoadPOSCARParsedData(task->result);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error applying POSCAR data: {}", e.what());
        failureReason = e.what();
        applySuccess = false;
    }

    // 공통 적용 경로 실패 시 새 structure를 제거하거나 replace transaction을 원상 복구한다.
    if (!applySuccess) {
        if (failureReason.empty()) {
            failureReason = "Failed to apply parsed POSCAR data.";
        }
        loader.showStructureImportErrorPopup("Import Structure Failed", failureReason);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(structureId);
        } else if (structureId >= 0) {
            AtomsTemplate::Instance().RemoveStructure(structureId);
            MeshManager::Instance().DeleteXsfStructure(structureId);
        }
        finishWithCleanup();
        return;
    }

    // 성공한 구조 import는 replace transaction을 확정하고 viewer camera를 reset한다.
    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}

void FileLoader::ApplyFDFParseResult(int dummy, const void* data) {
    // FDF parser 결과는 공통 ParseResult지만 별도 callback을 사용해 로그와 기본 표시명을 구분한다.
    std::unique_ptr<FdfParseTask> task(static_cast<FdfParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    // FDF 임시 파일과 progress popup은 모든 종료 경로에서 정리한다.
    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary FDF file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

    // parser 실패는 scene mutation 이전 단계라 popup과 transaction rollback만 수행한다.
    FileLoader& loader = FileLoader::Instance();
    if (!task->result.success) {
        SPDLOG_ERROR("Failed to parse FDF file: {}", task->result.errorMessage);
        loader.showStructureImportErrorPopup("Import Structure Failed", task->result.errorMessage);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(-1);
        }
        finishWithCleanup();
        return;
    }

    // 표시용 파일명을 정리한 뒤 FDF structure를 등록한다.
    std::string fileNameOnly = task->filePath;
    size_t lastSlash = fileNameOnly.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        fileNameOnly = fileNameOnly.substr(lastSlash + 1);
    }
    if (fileNameOnly.empty()) {
        fileNameOnly = "FDF";
    }

    int32_t structureId = -1;
    bool applySuccess = false;
    std::string failureReason;
    try {
        // FDF는 FileIOManager가 이미 Cartesian atom/cell ParseResult로 정규화했으므로
        // POSCAR 적용 경로를 재사용한다.
        structureId = MeshManager::Instance().RegisterXsfStructure(fileNameOnly);
        if (structureId < 0) {
            throw std::runtime_error("Failed to register FDF structure");
        }
        AtomsTemplate::Instance().SetCurrentStructureId(structureId);
        AtomsTemplate::Instance().RegisterStructure(structureId, fileNameOnly);
        AtomsTemplate::Instance().SetLoadedFileName(fileNameOnly);
        applySuccess = AtomsTemplate::Instance().LoadPOSCARParsedData(task->result);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error applying FDF data: {}", e.what());
        failureReason = e.what();
        applySuccess = false;
    }

    // structure 등록 이후 적용 실패는 새 structure 제거 또는 replace rollback으로 정리한다.
    if (!applySuccess) {
        if (failureReason.empty()) {
            failureReason = "Failed to apply parsed FDF data.";
        }
        loader.showStructureImportErrorPopup("Import Structure Failed", failureReason);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(structureId);
        } else if (structureId >= 0) {
            AtomsTemplate::Instance().RemoveStructure(structureId);
            MeshManager::Instance().DeleteXsfStructure(structureId);
        }
        finishWithCleanup();
        return;
    }

    // FDF import가 성공하면 replace transaction을 확정하고 새 structure 기준으로 view를 초기화한다.
    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}

void FileLoader::ApplyCIFParseResult(int dummy, const void* data) {
    // 별도 CIF callback은 현재 processCIFFileInBackground()의 주 경로는 아니지만, 활성화 시를 위해
    // CIF 전용 로그와 LoadCIFParsedData() 경로를 보존한다.
    std::unique_ptr<CifParseTask> task(static_cast<CifParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    // 모든 종료 경로에서 CIF 임시 파일과 progress popup을 정리한다.
    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary CIF file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

    // parser 실패는 popup과 replace transaction rollback으로 정규화한다.
    FileLoader& loader = FileLoader::Instance();
    if (!task->result.success) {
        SPDLOG_ERROR("Failed to parse CIF file: {}", task->result.errorMessage);
        loader.showStructureImportErrorPopup("Import Structure Failed", task->result.errorMessage);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(-1);
        }
        finishWithCleanup();
        return;
    }

    // CIF 파일명 표시 기본값을 준비한다.
    std::string fileNameOnly = task->filePath;
    size_t lastSlash = fileNameOnly.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        fileNameOnly = fileNameOnly.substr(lastSlash + 1);
    }
    if (fileNameOnly.empty()) {
        fileNameOnly = "CIF";
    }

    int32_t structureId = -1;
    bool applySuccess = false;
    std::string failureReason;
    try {
        // CIF 전용 적용 함수가 필요해질 때 이 callback이 POSCAR 공통 경로 대신 사용될 수 있다.
        structureId = MeshManager::Instance().RegisterXsfStructure(fileNameOnly);
        if (structureId < 0) {
            throw std::runtime_error("Failed to register CIF structure");
        }
        AtomsTemplate::Instance().SetCurrentStructureId(structureId);
        AtomsTemplate::Instance().RegisterStructure(structureId, fileNameOnly);
        AtomsTemplate::Instance().SetLoadedFileName(fileNameOnly);
        applySuccess = AtomsTemplate::Instance().LoadCIFParsedData(task->result);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error applying CIF data: {}", e.what());
        failureReason = e.what();
        applySuccess = false;
    }

    // 적용 실패 후에는 새 structure를 제거해 이전 scene과 섞이지 않게 한다.
    if (!applySuccess) {
        if (failureReason.empty()) {
            failureReason = "Failed to apply parsed CIF data.";
        }
        loader.showStructureImportErrorPopup("Import Structure Failed", failureReason);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(structureId);
        } else if (structureId >= 0) {
            AtomsTemplate::Instance().RemoveStructure(structureId);
            MeshManager::Instance().DeleteXsfStructure(structureId);
        }
        finishWithCleanup();
        return;
    }

    // 성공 시 replace transaction을 확정하고 view를 새 structure에 맞춘다.
    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}

void FileLoader::ApplyMOLParseResult(int dummy, const void* data) {
    // 별도 MOL callback은 현재 processMOLFileInBackground()의 주 경로는 아니지만, 활성화 시를 위해
    // MOL 전용 로그와 LoadMOLParsedData() 경로를 보존한다.
    std::unique_ptr<MolParseTask> task(static_cast<MolParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    // 모든 종료 경로에서 MOL 임시 파일과 progress popup을 정리한다.
    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary MOL file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

    // parser 실패는 scene mutation 없이 popup/rollback/cleanup으로 처리한다.
    FileLoader& loader = FileLoader::Instance();
    if (!task->result.success) {
        SPDLOG_ERROR("Failed to parse MOL file: {}", task->result.errorMessage);
        loader.showStructureImportErrorPopup("Import Structure Failed", task->result.errorMessage);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(-1);
        }
        finishWithCleanup();
        return;
    }

    // MOL 파일명 표시 기본값을 준비한다.
    std::string fileNameOnly = task->filePath;
    size_t lastSlash = fileNameOnly.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        fileNameOnly = fileNameOnly.substr(lastSlash + 1);
    }
    if (fileNameOnly.empty()) {
        fileNameOnly = "MOL";
    }

    int32_t structureId = -1;
    bool applySuccess = false;
    std::string failureReason;
    try {
        // MOL 전용 적용 함수가 필요해질 때 이 callback이 POSCAR 공통 경로 대신 사용될 수 있다.
        structureId = MeshManager::Instance().RegisterXsfStructure(fileNameOnly);
        if (structureId < 0) {
            throw std::runtime_error("Failed to register MOL structure");
        }
        AtomsTemplate::Instance().SetCurrentStructureId(structureId);
        AtomsTemplate::Instance().RegisterStructure(structureId, fileNameOnly);
        AtomsTemplate::Instance().SetLoadedFileName(fileNameOnly);
        applySuccess = AtomsTemplate::Instance().LoadMOLParsedData(task->result);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error applying MOL data: {}", e.what());
        failureReason = e.what();
        applySuccess = false;
    }

    // 적용 실패 후에는 새 structure를 제거해 이전 scene과 섞이지 않게 한다.
    if (!applySuccess) {
        if (failureReason.empty()) {
            failureReason = "Failed to apply parsed POSCAR data.";
        }
        loader.showStructureImportErrorPopup("Import Structure Failed", failureReason);
        if (loader.m_ReplaceSceneImportTransactionActive) {
            loader.rollbackFailedStructureImport(structureId);
        } else if (structureId >= 0) {
            AtomsTemplate::Instance().RemoveStructure(structureId);
            MeshManager::Instance().DeleteXsfStructure(structureId);
        }
        finishWithCleanup();
        return;
    }

    // 성공 시 replace transaction을 확정하고 view를 새 structure에 맞춘다.
    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}



void FileLoader::ApplyStructureImportError(int dummy, const void* data) {
    // routing 실패 payload를 main runtime thread에서 회수해 popup과 cleanup으로 변환한다.
    std::unique_ptr<StructureImportErrorTask> task(static_cast<StructureImportErrorTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    // unsupported format도 replace transaction 중이면 기존 scene snapshot을 복원해야 한다.
    FileLoader& loader = FileLoader::Instance();
    loader.showStructureImportErrorPopup(task->title, task->message);
    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.rollbackFailedStructureImport(-1);
    }
    if (!task->filePath.empty()) {
        std::remove(task->filePath.c_str());
        SPDLOG_INFO("Temporary unsupported structure file deleted: {}", task->filePath);
    }
    App::Instance().ShowProgressPopup(false);
}

bool FileLoader::applyXsfGridAtomsPayload(const XsfGridAtomsPayload& payload, bool renderCell) {
    // grid-only XSF 파일은 atoms payload가 없을 수 있으며, 이 경우 grid import 성공으로 간주한다.
    if (payload.atoms.empty()) {
        return true;
    }

    // grid import 중 이미 structureId를 만들었으면 그 id에 붙이고, 없으면 atoms 적용용 structure를 새로 등록한다.
    std::string structureName = payload.structureName;
    if (structureName.empty()) {
        structureName = "XSF Grid";
    }
    int32_t structureId = payload.structureId;
    if (structureId < 0) {
        structureId = MeshManager::Instance().RegisterXsfStructure(structureName);
    }
    if (structureId < 0) {
        SPDLOG_ERROR("Failed to register XSF grid structure for atoms payload");
        return false;
    }

    AtomsTemplate::Instance().SetCurrentStructureId(structureId);
    AtomsTemplate::Instance().RegisterStructure(structureId, structureName);

    // XSF grid parser의 atoms/cell payload를 기존 XSF ParseResult 형태로 바꾸어 AtomsTemplate 경로를 재사용한다.
    atoms::infrastructure::FileIOManager::ParseResult parse;
    parse.success = true;
    if (payload.hasCellVectors) {
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                parse.cellVectors[i][j] = payload.cellVectors[i][j];
            }
        }
    }
    parse.atoms = payload.atoms;

    // cell vector 불일치가 있는 경우 호출자가 renderCell=false를 넘겨 atoms만 적용한다.
    try {
        return AtomsTemplate::Instance().LoadXSFParsedData(parse, renderCell);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error applying XSF grid atoms: {}", e.what());
        return false;
    }
}

void FileLoader::RenderXsfGridImportPopups() {
    // 구조 import 요청 시 기존 scene이 있으면 먼저 전체 scene 교체 여부를 확인한다.
    if (m_ShowStructureReplacePopup) {
        ImGui::OpenPopup("Clear Current Data and Import?");
        m_ShowStructureReplacePopup = false;
    }
    ImGui::SetNextWindowSizeConstraints(ImVec2(520.0f, 0.0f), ImVec2(FLT_MAX, FLT_MAX));
    if (ImGui::BeginPopupModal("Clear Current Data and Import?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped("Viewer is not empty.");
        ImGui::TextWrapped("Do you want to clear all current data and continue importing?");

        if (ImGui::Button("Yes")) {
            // 이미 MemFS에 올라온 deferred 파일이 있으면 progress popup을 복원하고 즉시 import를 재개한다.
            if (!m_DeferredStructureFileName.empty()) {
                m_ReplaceSceneOnNextStructureImport = true;
                App::Instance().SetProgressPopupText(
                    "Loading structure file",
                    "File(" + m_DeferredStructureFileName + ") is loading, please wait...");
                App::Instance().ShowProgressPopup(true);
                const std::string deferredFileName = m_DeferredStructureFileName;
                m_DeferredStructureFileName.clear();
                handleStructureFile(deferredFileName);
            } else {
                // 메뉴에서 시작한 import라면 replace flag만 세우고 파일 선택 dialog를 연다.
                m_ReplaceSceneOnNextStructureImport = true;
                OpenStructureFileBrowser();
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("No")) {
            // 사용자가 교체를 취소하면 deferred MemFS 파일도 제거해 다음 import와 충돌하지 않게 한다.
            m_ReplaceSceneOnNextStructureImport = false;
            if (!m_DeferredStructureFileName.empty()) {
                const std::string memfsPath = "/" + m_DeferredStructureFileName;
                std::remove(memfsPath.c_str());
                m_DeferredStructureFileName.clear();
            }
            App::Instance().ShowProgressPopup(false);
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // parser 또는 apply callback에서 남긴 구조 import 실패 메시지를 modal로 표시한다.
    if (m_ShowStructureImportErrorPopup) {
        ImGui::OpenPopup("Import Structure Failed");
        m_ShowStructureImportErrorPopup = false;
    }
    ImGui::SetNextWindowSizeConstraints(ImVec2(540.0f, 0.0f), ImVec2(FLT_MAX, FLT_MAX));
    if (ImGui::BeginPopupModal("Import Structure Failed", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (!m_StructureImportErrorTitle.empty()) {
            ImGui::TextUnformatted(m_StructureImportErrorTitle.c_str());
            ImGui::Separator();
        }
        if (m_StructureImportErrorMessage.empty()) {
            ImGui::TextWrapped("The selected structure file could not be imported.");
        } else {
            ImGui::TextWrapped("%s", m_StructureImportErrorMessage.c_str());
        }
        if (ImGui::Button("OK")) {
            m_StructureImportErrorTitle.clear();
            m_StructureImportErrorMessage.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // XSF grid 파일 안에 ATOMS/cell payload가 있을 때 기존 atomistic 상태를 대체할지 확인한다.
    if (m_ShowXsfGridReplacePopup) {
        ImGui::OpenPopup("Replace Atoms and Cell?");
        m_ShowXsfGridReplacePopup = false;
    }
    if (ImGui::BeginPopupModal("Replace Atoms and Cell?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped("Existing atoms or unit cell detected.");
        ImGui::TextWrapped("Replace them with ATOMS data from the XSF grid file?");

        if (ImGui::Button("Yes")) {
            // cell vector가 여러 grid block에서 다르면 atoms는 적용하되 cell rendering은 건너뛴다.
            if (m_PendingXsfGridAtoms) {
                const bool renderCell = m_PendingXsfGridAtoms->hasCellVectors &&
                                        m_PendingXsfGridAtoms->cellVectorsConsistent;
                applyXsfGridAtomsPayload(*m_PendingXsfGridAtoms, renderCell);
                if (m_PendingXsfGridAtoms->hasCellVectors &&
                    !m_PendingXsfGridAtoms->cellVectorsConsistent) {
                    m_XsfGridCellWarningText =
                        "Cell vectors differ across DATAGRID_3D blocks. Cell rendering was skipped.";
                    m_ShowXsfGridCellWarningPopup = true;
                }
            }
            m_PendingXsfGridAtoms.reset();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("No")) {
            m_PendingXsfGridAtoms.reset();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // XSF grid cell vector 불일치처럼 import는 성공했지만 사용자에게 알려야 하는 상태를 별도 warning으로 표시한다.
    if (m_ShowXsfGridCellWarningPopup) {
        ImGui::OpenPopup("XSF Cell Warning");
        m_ShowXsfGridCellWarningPopup = false;
    }
    if (ImGui::BeginPopupModal("XSF Cell Warning", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (m_XsfGridCellWarningText.empty()) {
            ImGui::TextWrapped("Cell vectors differ across DATAGRID_3D blocks.");
        } else {
            ImGui::TextWrapped("%s", m_XsfGridCellWarningText.c_str());
        }
        if (ImGui::Button("OK")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void FileLoader::OpenChgcarFileBrowser() {
    // CHGCAR 전용 entry는 accept를 넓게 두어 확장자가 없거나 .vasp인 파일도 선택할 수 있게 한다.
    EM_ASM({
        let fileInput = document.createElement('input');
        fileInput.type = 'file';
        fileInput.multiple = false;
        fileInput.accept = '.vasp,*CHGCAR*,*';
        fileInput.onchange = () => {
            if (fileInput.files.length == 0) {
                return;
            }
            const file = fileInput.files[0];
            
            VtkModule.setProgressPopupText("Loading CHGCAR file", `File(${file.name}) is loading, please wait...`);
            VtkModule.showProgressPopup(true);
            
            // 선택 파일을 MemFS에 올린 뒤 CHGCAR parser wrapper로 전달한다.
            const reader = new FileReader();
            reader.readAsArrayBuffer(file);
            reader.onload = () => {
                try {
                    const data = new Uint8Array(reader.result);
                    VtkModule.FS.createDataFile('/', file.name, data, true, false, true);
                    VtkModule.loadChgcarFile(file.name);
                }
                catch (e) {
                    console.error("CHGCAR file loading error", e);
                    VtkModule.showProgressPopup(false);
                }
            };
            reader.onerror = (e) => {
                console.error("File reading error", e);
                VtkModule.showProgressPopup(false);
            };
        };
        fileInput.click();
    });
}

void FileLoader::LoadChgcarFile(const std::string& filename) {
    // embind/static entry는 singleton instance의 parser thread 경로로 연결한다.
    SPDLOG_INFO("LoadChgcarFile called: {}", filename);

    Instance().processChgcarFileInBackground(filename);
}

void FileLoader::RenderExportWarningPopup() {
    // ExportStructure()와 IntegrateXSF()가 설정한 one-shot warning flag를 ImGui modal open으로 변환한다.
    if (m_ShowExportWarningPopup) {
        ImGui::OpenPopup("Export Warning");
        m_ShowExportWarningPopup = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(420, 200), ImGuiCond_Appearing);

    // popup text는 호출자가 넣은 상세 메시지를 우선 사용하고, 없으면 단일 structure 제한을 안내한다.
    if (ImGui::BeginPopupModal("Export Warning", nullptr,
                               ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
        if (!m_ExportWarningText.empty()) {
            ImGui::TextWrapped("%s", m_ExportWarningText.c_str());
        } else {
            ImGui::TextWrapped("Export is available only when exactly one structure is loaded.");
        }

        if (ImGui::Button("OK")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void FileLoader::ExportStructure(ExportFormat format) {
    // export는 현재 선택된 단일 structure만 허용한다. 여러 structure나 빈 scene은 popup으로 안내한다.
    StructureSelection selection;
    if (!resolveSingleStructure(selection)) {
        m_ExportWarningText = "Export is available only when exactly one structure is loaded.";
        m_ShowExportWarningPopup = true;
        return;
    }

    // domain 전역 atom 목록과 현재 cell matrix를 export formatter용 snapshot으로 모은다.
    ExportData data;
    if (!collectExportData(selection, data)) {
        m_ExportWarningText = "Export is available only when exactly one structure is loaded.";
        m_ShowExportWarningPopup = true;
        return;
    }

    // format enum은 text builder와 확장자 선택을 동시에 결정한다.
    std::string content;
    std::string extension;
    switch (format) {
        case ExportFormat::XSF:
            content = buildXSFContent(data);
            extension = "xsf";
            break;
        case ExportFormat::CIF:
            content = buildCIFContent(data);
            extension = "cif";
            break;
        case ExportFormat::MOL:
            content = buildMOLContent(data);
            extension = "mol";
            break;
        default:
            SPDLOG_WARN("ExportStructure: unsupported format");
            return;
    }

    // 생성된 text가 없으면 browser download를 만들지 않고 log만 남긴다.
    if (content.empty()) {
        SPDLOG_WARN("ExportStructure: empty content");
        return;
    }

    // WebAssembly build에서는 JS helper가 VS Code WebView와 일반 browser download를 분기한다.
    const std::string fileName = makeExportFileName(data.name, extension.c_str());
    SPDLOG_INFO("ExportStructure: fileName='{}', contentSize={}", fileName, content.size());
#ifdef __EMSCRIPTEN__
    download_text_file(fileName.c_str(),
                       static_cast<int>(fileName.size()),
                       content.c_str(),
                       static_cast<int>(content.size()));
#else
    SPDLOG_WARN("ExportStructure is only supported in WebAssembly builds");
#endif
}

void FileLoader::IntegrateXSF() {
    // integrate도 export와 같은 단일 structure snapshot을 사용하되 출력은 browser download가 아니라 API bridge이다.
    StructureSelection selection;
    if (!resolveSingleStructure(selection)) {
        m_ExportWarningText = "Integrate requires exactly one structure to be loaded.";
        m_ShowExportWarningPopup = true;
        return;
    }

    // XSF text를 만들 atom/cell snapshot을 수집한다.
    ExportData data;
    if (!collectExportData(selection, data)) {
        m_ExportWarningText = "Integrate requires exactly one structure to be loaded.";
        m_ShowExportWarningPopup = true;
        return;
    }

    // integrate bridge는 현재 XSF만 사용하므로 buildXSFContent() 결과를 그대로 POST한다.
    std::string content = buildXSFContent(data);
    if (content.empty()) {
        SPDLOG_WARN("IntegrateXSF: empty content");
        return;
    }

    // WebAssembly build에서만 /api/integrate-xsf로 전달한다. non-WASM build는 host bridge가 없다.
    const std::string fileName = makeExportFileName(data.name, "xsf");
    SPDLOG_INFO("IntegrateXSF: fileName='{}', contentSize={}", fileName, content.size());
#ifdef __EMSCRIPTEN__
    post_xsf_to_api(fileName.c_str(),
                    static_cast<int>(fileName.size()),
                    content.c_str(),
                    static_cast<int>(content.size()));
#else
    SPDLOG_WARN("IntegrateXSF is only supported in WebAssembly builds");
#endif
}
