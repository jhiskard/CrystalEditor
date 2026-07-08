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

struct XsfParseTask {
    atoms::infrastructure::FileIOManager::ParseResult result;
    std::string filePath;
};

struct XsfGridParseTask {
    atoms::infrastructure::FileIOManager::Grid3DParseResult result;
    std::string filePath;
};

struct ChgcarParseTask {
    atoms::infrastructure::ChgcarParser::ParseResult result;
    std::string filePath;
};

struct PoscarParseTask {
    atoms::infrastructure::FileIOManager::ParseResult result;
    std::string filePath;
};

struct CifParseTask {
    atoms::infrastructure::FileIOManager::ParseResult result;
    std::string filePath;
};

struct MolParseTask {
    atoms::infrastructure::FileIOManager::ParseResult result;
    std::string filePath;
};

struct FdfParseTask {
    atoms::infrastructure::FileIOManager::ParseResult result;
    std::string filePath;
};

struct StructureImportErrorTask {
    std::string title;
    std::string message;
    std::string filePath;
};

struct ExportAtom {
    std::string symbol;
    float position[3] {0.0f, 0.0f, 0.0f};
};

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

struct StructureSelection {
    int32_t id = -1;
    std::string name;
};

std::string trimExtension(const std::string& name);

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

double vectorLength(const float v[3]) {
    return std::sqrt(static_cast<double>(v[0]) * v[0] +
                     static_cast<double>(v[1]) * v[1] +
                     static_cast<double>(v[2]) * v[2]);
}

double vectorDot(const float a[3], const float b[3]) {
    return static_cast<double>(a[0]) * b[0] +
           static_cast<double>(a[1]) * b[1] +
           static_cast<double>(a[2]) * b[2];
}

constexpr double kPi = 3.14159265358979323846;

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
bool isAxisAlignedGrid(const float vectors[3][3]) {
    const float eps = 1e-6f;
    return std::fabs(vectors[0][1]) < eps &&
           std::fabs(vectors[0][2]) < eps &&
           std::fabs(vectors[1][0]) < eps &&
           std::fabs(vectors[1][2]) < eps &&
           std::fabs(vectors[2][0]) < eps &&
           std::fabs(vectors[2][1]) < eps;
}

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

double normalizedGridOrigin(
    int dim,
    atoms::infrastructure::GridCoordinateConvention convention) {
    if (convention == atoms::infrastructure::GridCoordinateConvention::CellCentered) {
        return 0.5 / static_cast<double>(std::max(dim, 1));
    }
    return 0.0;
}

double normalizedGridSpacing(
    int dim,
    atoms::infrastructure::GridCoordinateConvention convention) {
    const int safeDim = std::max(dim, 1);
    if (convention == atoms::infrastructure::GridCoordinateConvention::EndpointPoint && safeDim > 1) {
        return 1.0 / static_cast<double>(safeDim - 1);
    }
    return 1.0 / static_cast<double>(safeDim);
}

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

std::string trimCopy(const std::string& value) {
    const size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::vector<std::string> splitTokens(const std::string& value) {
    std::vector<std::string> tokens;
    std::istringstream iss(value);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

std::string fileExtensionLower(const std::string& fileName) {
    const size_t dot = fileName.find_last_of('.');
    if (dot == std::string::npos || dot + 1 >= fileName.size()) {
        return "";
    }
    std::string extension = fileName.substr(dot + 1);
    StringUtils::ToLower(extension);
    return extension;
}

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
    m_ProgressCallback->SetClientData(this);
    m_ProgressCallback->SetCallback(FileLoader::progressCallback);
}

FileLoader::~FileLoader() {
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
    // Clear stale one-shot state from previous cancelled requests.
    m_ReplaceSceneOnNextStructureImport = false;
    m_DeferredStructureFileName.clear();

    if (!hasSceneDataForStructureImport()) {
        OpenStructureFileBrowser();
        return;
    }
    m_ShowStructureReplacePopup = true;
}

bool FileLoader::hasSceneDataForStructureImport() const {
    if (!collectRootMeshIds().empty()) {
        return true;
    }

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
    m_ReplaceSceneImportTransactionActive = true;
    m_PreImportRootMeshIds = collectRootMeshIds();

    const AtomsTemplate& atomsTemplate = AtomsTemplate::Instance();
    m_PreImportCurrentStructureId = atomsTemplate.GetCurrentStructureId();
    m_PreImportChargeDensityStructureId = atomsTemplate.GetChargeDensityStructureId();
    m_PreImportLoadedFileName = atomsTemplate.GetLoadedFileName();
}

void FileLoader::clearReplaceSceneImportTransaction() {
    m_ReplaceSceneOnNextStructureImport = false;
    m_ReplaceSceneImportTransactionActive = false;
    m_DeferredStructureFileName.clear();
    m_PreImportRootMeshIds.clear();
    m_PreImportCurrentStructureId = -1;
    m_PreImportChargeDensityStructureId = -1;
    m_PreImportLoadedFileName.clear();
}

void FileLoader::showStructureImportErrorPopup(const std::string& title, const std::string& message) {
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

    atomsTemplate.RemoveUnassignedData();
    if (importedStructureId >= 0 && meshManager.GetMeshById(importedStructureId) != nullptr) {
        atomsTemplate.SetCurrentStructureId(importedStructureId);
    }

    clearReplaceSceneImportTransaction();
}

void FileLoader::rollbackFailedStructureImport(int32_t importedStructureId) {
    MeshManager& meshManager = MeshManager::Instance();
    AtomsTemplate& atomsTemplate = AtomsTemplate::Instance();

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

    clearReplaceSceneImportTransaction();
}

void FileLoader::OpenFileBrowser(bool useMainThread) {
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
    EM_ASM({
        let fileInput = document.createElement('input');
        fileInput.type = 'file';
        fileInput.multiple = false;
        // The accept attribute cannot filter by filename substrings such as CHGCAR.
        // Leave it unset so no-extension CHGCAR variants remain visible in the picker.
        fileInput.accept = "";
        fileInput.onchange = () => {
            if (fileInput.files.length == 0) {
                return;
            }
            const file = fileInput.files[0];

            VtkModule.setProgressPopupText("Loading structure file", `File(${file.name}) is loading, please wait...`);
            VtkModule.showProgressPopup(true);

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
    if (!m_ReplaceSceneOnNextStructureImport && hasSceneDataForStructureImport()) {
        m_DeferredStructureFileName = fileName;
        m_ShowStructureReplacePopup = true;
        App::Instance().ShowProgressPopup(false);
        return;
    }

    if (m_ReplaceSceneOnNextStructureImport) {
        beginReplaceSceneImportTransaction();
        m_ReplaceSceneOnNextStructureImport = false;
    }

    processStructureFileInBackground(fileName);
}

void FileLoader::LoadArrayBuffer(const std::string& fileName, bool deleteFile) {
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

    Instance().CloseFile(fileName);
    if (deleteFile) {
        std::remove(fileName.c_str());
    }

    if (newMesh == nullptr) {
        SPDLOG_ERROR("Failed to load file: {}", fileName);
        return;
    }

    runInMainRuntimeThreadSync(DisplayNewMesh, newMesh);
}

Mesh* FileLoader::readVtkFile(const std::string& fileName) {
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

    size_t written = fwrite(reinterpret_cast<void*>(data), 1, length, file);
    if (written != static_cast<size_t>(length)) {
        SPDLOG_ERROR("Failed to write data to file: {}", fileName);
    }

    fflush(file);
}

void FileLoader::CloseFile(const std::string& fileName) {
    auto it = s_FileMap.find(fileName);
    if (it != s_FileMap.end()) {
        fclose(it->second);
        s_FileMap.erase(it);
    }
}

void FileLoader::progressCallback(vtkObject* caller, long unsigned int eventId, void* clientData, void* callData) {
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
    try {
        LoadArrayBuffer(fileName, deleteFile);
        App::Instance().ShowProgressPopup(false);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error loading file: {}", e.what());
        App::Instance().ShowProgressPopup(false);
    }
    return;
#endif

    if (m_LoadingThread.joinable()) {
        m_LoadingThread.join();
    }
    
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
    routeStructureFileInBackground(fileName);
    return;
#endif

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
        const StructureFileKind kind = detectStructureFileKind(filePath, fileName);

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

        auto* task = new StructureImportErrorTask{
            "Import Structure Failed",
            "Unsupported structure file format. Expected XSF, XSF DATAGRID_3D, CHGCAR, POSCAR, CONTCAR, CIF, MOL, or FDF.",
            filePath
        };
        runInMainRuntimeThreadAsync(ApplyStructureImportError, task);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error routing structure file {}: {}", fileName, e.what());
        auto* task = new StructureImportErrorTask{
            "Import Structure Failed",
            e.what(),
            filePath
        };
        runInMainRuntimeThreadAsync(ApplyStructureImportError, task);
    } catch (...) {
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
    SPDLOG_INFO("Starting POSCAR file processing (single-thread): {}", fileName);
    const std::string filePath = "/" + fileName;

    atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
    auto result = loader.loadPOSCARFile(filePath);
    App::Instance().SetProgress(1.0f);

    auto* task = new PoscarParseTask{std::move(result), filePath};
    runInMainRuntimeThreadAsync(ApplyPOSCARParseResult, task);
    return;
#endif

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
    SPDLOG_INFO("Starting MOL file processing (single-thread): {}", fileName);
    const std::string filePath = "/" + fileName;

    atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
    auto result = loader.loadMOLFile(filePath);
    App::Instance().SetProgress(1.0f);

    auto* task = new PoscarParseTask{std::move(result), filePath};
    runInMainRuntimeThreadAsync(ApplyPOSCARParseResult, task);
    return;
#endif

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
    SPDLOG_INFO("Starting CIF file processing (single-thread): {}", fileName);
    const std::string filePath = "/" + fileName;

    atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
    auto result = loader.loadCIFFile(filePath);

    App::Instance().SetProgress(1.0f);

    auto* task = new PoscarParseTask{std::move(result), filePath};
    runInMainRuntimeThreadAsync(ApplyPOSCARParseResult, task);
    return;
#endif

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
    SPDLOG_INFO("Starting FDF file processing (single-thread): {}", fileName);
    const std::string filePath = "/" + fileName;

    atoms::infrastructure::FileIOManager loader(&AtomsTemplate::Instance());
    auto result = loader.loadFDFFile(filePath);
    App::Instance().SetProgress(1.0f);

    auto* task = new FdfParseTask{std::move(result), filePath};
    runInMainRuntimeThreadAsync(ApplyFDFParseResult, task);
    return;
#endif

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
    const Mesh* newMesh = static_cast<const Mesh*>(mesh);
    VtkViewer::Instance().AddActor(newMesh->GetVolumeMeshActor(), true);
}

void FileLoader::ApplyXSFParseResult(int dummy, const void* data) {
    std::unique_ptr<XsfParseTask> task(static_cast<XsfParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary XSF file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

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

    std::string fileNameOnly = task->filePath;
    size_t lastSlash = fileNameOnly.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        fileNameOnly = fileNameOnly.substr(lastSlash + 1);
    }
    if (fileNameOnly.empty()) {
        fileNameOnly = "XSF";
    }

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

    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}

void FileLoader::ApplyXSFGridParseResult(int dummy, const void* data) {
    std::unique_ptr<XsfGridParseTask> task(static_cast<XsfGridParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary XSF grid file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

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

        if (!gridEntries.empty()) {
            if (auto* cdUI = AtomsTemplate::Instance().chargeDensityUI()) {
                cdUI->setGridDataEntries(std::move(gridEntries));
            }

            // Import 초기 상태: Isosurface 첫 번째 데이터만 표시되도록
            // Advanced(Surface/Volume) visibility 상태는 모두 숨김으로 초기화한다.
            AtomsTemplate::Instance().SetAllChargeDensityAdvancedGridVisible(
                structureId, false, false);
            AtomsTemplate::Instance().SetAllChargeDensityAdvancedGridVisible(
                structureId, true, false);
        }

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

    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}

void FileLoader::ApplyChgcarParseResult(int dummy, const void* data) {
    std::unique_ptr<ChgcarParseTask> task(static_cast<ChgcarParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary CHGCAR file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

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

    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}

void FileLoader::ApplyPOSCARParseResult(int dummy, const void* data) {
    std::unique_ptr<PoscarParseTask> task(static_cast<PoscarParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary POSCAR file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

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

    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}

void FileLoader::ApplyFDFParseResult(int dummy, const void* data) {
    std::unique_ptr<FdfParseTask> task(static_cast<FdfParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary FDF file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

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

    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}

void FileLoader::ApplyCIFParseResult(int dummy, const void* data) {
    std::unique_ptr<CifParseTask> task(static_cast<CifParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary CIF file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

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

    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}

void FileLoader::ApplyMOLParseResult(int dummy, const void* data) {
    std::unique_ptr<MolParseTask> task(static_cast<MolParseTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

    auto finishWithCleanup = [&task]() {
        if (!task->filePath.empty()) {
            std::remove(task->filePath.c_str());
            SPDLOG_INFO("Temporary MOL file deleted: {}", task->filePath);
        }
        App::Instance().ShowProgressPopup(false);
    };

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

    if (loader.m_ReplaceSceneImportTransactionActive) {
        loader.finalizeReplaceSceneImportSuccess(structureId);
    }

    VtkViewer::Instance().ResetView();
    finishWithCleanup();
}



void FileLoader::ApplyStructureImportError(int dummy, const void* data) {
    std::unique_ptr<StructureImportErrorTask> task(static_cast<StructureImportErrorTask*>(const_cast<void*>(data)));
    if (!task) {
        return;
    }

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
    if (payload.atoms.empty()) {
        return true;
    }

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

    try {
        return AtomsTemplate::Instance().LoadXSFParsedData(parse, renderCell);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error applying XSF grid atoms: {}", e.what());
        return false;
    }
}

void FileLoader::RenderXsfGridImportPopups() {
    if (m_ShowStructureReplacePopup) {
        ImGui::OpenPopup("Clear Current Data and Import?");
        m_ShowStructureReplacePopup = false;
    }
    ImGui::SetNextWindowSizeConstraints(ImVec2(520.0f, 0.0f), ImVec2(FLT_MAX, FLT_MAX));
    if (ImGui::BeginPopupModal("Clear Current Data and Import?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped("Viewer is not empty.");
        ImGui::TextWrapped("Do you want to clear all current data and continue importing?");

        if (ImGui::Button("Yes")) {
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
                m_ReplaceSceneOnNextStructureImport = true;
                OpenStructureFileBrowser();
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("No")) {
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

    if (m_ShowXsfGridReplacePopup) {
        ImGui::OpenPopup("Replace Atoms and Cell?");
        m_ShowXsfGridReplacePopup = false;
    }
    if (ImGui::BeginPopupModal("Replace Atoms and Cell?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped("Existing atoms or unit cell detected.");
        ImGui::TextWrapped("Replace them with ATOMS data from the XSF grid file?");

        if (ImGui::Button("Yes")) {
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
    SPDLOG_INFO("LoadChgcarFile called: {}", filename);

    Instance().processChgcarFileInBackground(filename);
}

void FileLoader::RenderExportWarningPopup() {
    if (m_ShowExportWarningPopup) {
        ImGui::OpenPopup("Export Warning");
        m_ShowExportWarningPopup = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(420, 200), ImGuiCond_Appearing);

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
    StructureSelection selection;
    if (!resolveSingleStructure(selection)) {
        m_ExportWarningText = "Export is available only when exactly one structure is loaded.";
        m_ShowExportWarningPopup = true;
        return;
    }

    ExportData data;
    if (!collectExportData(selection, data)) {
        m_ExportWarningText = "Export is available only when exactly one structure is loaded.";
        m_ShowExportWarningPopup = true;
        return;
    }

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

    if (content.empty()) {
        SPDLOG_WARN("ExportStructure: empty content");
        return;
    }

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
    StructureSelection selection;
    if (!resolveSingleStructure(selection)) {
        m_ExportWarningText = "Integrate requires exactly one structure to be loaded.";
        m_ShowExportWarningPopup = true;
        return;
    }

    ExportData data;
    if (!collectExportData(selection, data)) {
        m_ExportWarningText = "Integrate requires exactly one structure to be loaded.";
        m_ShowExportWarningPopup = true;
        return;
    }

    std::string content = buildXSFContent(data);
    if (content.empty()) {
        SPDLOG_WARN("IntegrateXSF: empty content");
        return;
    }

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
