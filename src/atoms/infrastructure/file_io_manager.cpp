/**
 * @file file_io_manager.cpp
 * @brief FileIOManager의 구조 파일 parser, XSF DATAGRID_3D parser, progress reporting helper를 구현한다.
 *
 * @details FileLoader가 넘긴 파일 경로를 format별 공통 결과로 바꾸는 구현부이다. XSF/POSCAR/CIF/MOL/FDF는
 * AtomsSceneRuntime 적용이 쉬운 ParseResult로 정규화하고, XSF DATAGRID_3D는 high/medium/low 품질 grid와
 * optional ATOMS/cell payload를 포함하는 Grid3DParseResult로 변환한다. 이 파일은 파일 선택 UI,
 * background thread 관리, 최종 scene rollback을 담당하지 않고, parser 내부 fallback과 좌표 변환,
 * progress throttling만 다룬다.
 */
#include "file_io_manager.h"
#include "fdf_structure_parser.h"
#include "poscar_parser.h"
#include "atoms/infrastructure/atoms_scene_runtime.h"
#include "../../config/log_config.h"
#include "../domain/element_database.h"
#include "atoms/infrastructure/atom_manager.h"
#include "atoms/infrastructure/cell_manager.h"

#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <unordered_map>
#include <unordered_set>
#include <cmath>

namespace atoms {
namespace infrastructure {

namespace {
/**
 * @brief progress callback을 너무 자주 호출하지 않기 위한 최소 시간 간격.
 */
constexpr int kMinProgressIntervalMs = 1000;

/**
 * @brief line 기반 parser에서 progress 위치를 sampling하는 간격.
 */
constexpr uint64_t kLineStep = 200;

/**
 * @brief token 기반 XSF grid parser에서 progress 위치를 sampling하는 간격.
 */
constexpr uint64_t kTokenStep = 4096;

/**
 * @brief 대형 grid value block에서 progress 위치를 sampling하는 간격.
 */
constexpr uint64_t kValueStep = 16384;

/**
 * @brief CIF token에서 양끝 quote를 제거한다.
 */
std::string stripQuotes(std::string value) {
    if (value.size() >= 2) {
        const char first = value.front();
        const char last = value.back();
        if ((first == '\'' && last == '\'') ||
            (first == '"' && last == '"')) {
            return value.substr(1, value.size() - 2);
        }
    }
    return value;
}

/**
 * @brief CIF 숫자 token에서 quote와 uncertainty suffix를 제거한 뒤 double로 변환한다.
 *
 * @details CIF의 `1.234(5)`, `.`, `?` 같은 표기를 parser가 좌표/격자 계산에 사용할 수 있는 값으로
 * 정규화한다.
 */
double parseCifNumber(std::string value) {
    value = stripQuotes(value);
    const size_t paren = value.find('(');
    if (paren != std::string::npos) {
        value = value.substr(0, paren);
    }
    if (value == "." || value == "?") {
        return 0.0;
    }
    return std::stod(value);
}

/**
 * @brief CIF atom label에서 원소 기호를 추정한다.
 *
 * @details `_atom_site_type_symbol`이 없는 loop에서는 label 앞쪽 alphabetic 부분을 원소 기호 후보로
 * 사용한다.
 */
std::string inferElementFromLabel(std::string label) {
    label = stripQuotes(label);
    std::string symbol;

    for (char ch : label) {
        if (std::isalpha(static_cast<unsigned char>(ch))) {
            if (symbol.empty()) {
                symbol += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            } else if (symbol.size() == 1) {
                symbol += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                break;
            }
        } else if (!symbol.empty()) {
            break;
        }
    }

    return symbol.empty() ? "X" : symbol;
}

/**
 * @brief 문자열 양끝 공백을 제거한 copy를 반환한다.
 */
std::string trimCopy(const std::string& input) {

    auto begin = std::find_if_not(
        input.begin(),
        input.end(),
        [](unsigned char ch) {
            return std::isspace(ch);
        });

    auto end = std::find_if_not(
        input.rbegin(),
        input.rend(),
        [](unsigned char ch) {
            return std::isspace(ch);
        }).base();

    if (begin >= end) {
        return "";
    }

    return std::string(begin, end);
}

/**
 * @brief cell vector를 갖지 않는 format의 ParseResult를 identity cell로 초기화한다.
 */
void setIdentityCell(FileIOManager::ParseResult& result) {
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

/**
 * @brief XSF stream parser에서 DATAGRID value block의 끝을 판단할 keyword token인지 확인한다.
 */
bool isKeywordToken(const std::string& token) {
    if (token == "CRYSTAL" ||
        token == "PRIMVEC" ||
        token == "PRIMCOORD" ||
        token == "ATOMS" ||
        token == "BEGIN_BLOCK_DATAGRID_3D" ||
        token == "END_BLOCK_DATAGRID_3D" ||
        token.rfind("BEGIN_DATAGRID_3D", 0) == 0 ||
        token.rfind("END_DATAGRID_3D", 0) == 0) {
        return true;
    }
    return token.rfind("DATAGRID_3D", 0) == 0;
}

/**
 * @brief XSF ATOMS block에서 atomic number 형태 token인지 판정한다.
 */
bool isNumberToken(const std::string& token) {
    if (token.empty()) {
        return false;
    }
    size_t idx = 0;
    if (token[0] == '-' || token[0] == '+') {
        idx = 1;
    }
    bool hasDigit = false;
    for (; idx < token.size(); ++idx) {
        if (std::isdigit(static_cast<unsigned char>(token[idx]))) {
            hasDigit = true;
            continue;
        }
        return false;
    }
    return hasDigit;
}

/**
 * @brief 대소문자 독립 label 비교를 위해 upper-case copy를 만든다.
 */
std::string toUpperCopy(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return value;
}

/**
 * @brief BEGIN_DATAGRID_3D token 뒤에 붙은 label 부분을 추출한다.
 */
std::string extractGridLabelFromToken(const std::string& token, const std::string& prefix) {
    if (token.size() <= prefix.size()) {
        return std::string();
    }
    std::string label = token.substr(prefix.size());
    if (!label.empty() && (label.front() == '_' || label.front() == ':' || label.front() == '-')) {
        label.erase(label.begin());
    }
    return label;
}

/**
 * @brief grid label에서 leading 구분자와 namespace-like prefix를 제거한 짧은 label을 만든다.
 */
std::string shortGridLabel(const std::string& label) {
    std::string trimmed = label;
    while (!trimmed.empty() && (trimmed.front() == '_' || trimmed.front() == ':' || trimmed.front() == '-')) {
        trimmed.erase(trimmed.begin());
    }
    if (trimmed.empty()) {
        return trimmed;
    }
    auto pos = trimmed.rfind(':');
    if (pos != std::string::npos && pos + 1 < trimmed.size()) {
        return trimmed.substr(pos + 1);
    }
    return trimmed;
}

/**
 * @brief label suffix로 high/medium/low 품질 grid를 구분한다.
 *
 * @details 같은 logical grid가 `_LOW`, `_MED`, `_HIGH` suffix로 여러 block에 나뉘어 있을 때
 * baseLabel과 qualityIndex를 분리한다. qualityIndex는 0=low, 1=medium, 2=high이다.
 */
void parseLabelQuality(const std::string& label, std::string& baseLabel, int& qualityIndex) {
    baseLabel = label;
    qualityIndex = 2;
    std::string upper = toUpperCopy(label);

    auto stripSuffix = [&](const std::string& suffix, int quality) {
        if (upper.size() < suffix.size()) {
            return false;
        }
        if (upper.compare(upper.size() - suffix.size(), suffix.size(), suffix) != 0) {
            return false;
        }
        baseLabel = label.substr(0, label.size() - suffix.size());
        while (!baseLabel.empty() && (baseLabel.back() == '_' || baseLabel.back() == '-')) {
            baseLabel.pop_back();
        }
        qualityIndex = quality;
        return true;
    };

    if (stripSuffix("_LOW", 0) || stripSuffix("-LOW", 0) || stripSuffix("LOW", 0)) {
        return;
    }
    if (stripSuffix("_MEDIUM", 1) || stripSuffix("_MED", 1) || stripSuffix("-MEDIUM", 1) ||
        stripSuffix("-MED", 1) || stripSuffix("MEDIUM", 1) || stripSuffix("MED", 1)) {
        return;
    }
    if (stripSuffix("_HIGH", 2) || stripSuffix("-HIGH", 2) || stripSuffix("HIGH", 2)) {
        return;
    }
}

/**
 * @brief source dimension에서 factor 간격으로 sample했을 때의 output dimension을 계산한다.
 */
int calcDownsampleDim(int dim, int factor) {
    if (dim <= 1) {
        return 1;
    }
    return (dim - 1) / factor + 1;
}

/**
 * @brief source grid values에서 factor 간격으로 point sampling한 downsample grid를 만든다.
 */
bool buildDownsampledGrid(const FileIOManager::Grid3DResult& source,
    int factor,
    FileIOManager::Grid3DResult& output) {
    if (factor <= 1 || source.values.empty()) {
        return false;
    }

    const size_t sourceTotal = static_cast<size_t>(source.dims[0]) *
        static_cast<size_t>(source.dims[1]) *
        static_cast<size_t>(source.dims[2]);
    if (sourceTotal == 0 || source.values.size() != sourceTotal) {
        return false;
    }

    output = source;
    output.dims[0] = calcDownsampleDim(source.dims[0], factor);
    output.dims[1] = calcDownsampleDim(source.dims[1], factor);
    output.dims[2] = calcDownsampleDim(source.dims[2], factor);

    const bool hasReduction = output.dims[0] != source.dims[0] ||
        output.dims[1] != source.dims[1] ||
        output.dims[2] != source.dims[2];
    if (!hasReduction) {
        return false;
    }

    const size_t downsampleTotal = static_cast<size_t>(output.dims[0]) *
        static_cast<size_t>(output.dims[1]) *
        static_cast<size_t>(output.dims[2]);
    output.values.clear();
    output.values.reserve(downsampleTotal);

    for (int k = 0; k < output.dims[2]; ++k) {
        const int srcK = std::min(k * factor, source.dims[2] - 1);
        for (int j = 0; j < output.dims[1]; ++j) {
            const int srcJ = std::min(j * factor, source.dims[1] - 1);
            for (int i = 0; i < output.dims[0]; ++i) {
                const int srcI = std::min(i * factor, source.dims[0] - 1);
                const size_t srcIndex = static_cast<size_t>(srcI) +
                    static_cast<size_t>(srcJ) * static_cast<size_t>(source.dims[0]) +
                    static_cast<size_t>(srcK) * static_cast<size_t>(source.dims[0]) * static_cast<size_t>(source.dims[1]);
                output.values.push_back(source.values[srcIndex]);
            }
        }
    }

    return output.values.size() == downsampleTotal;
}

/**
 * @brief cell-centered source grid를 endpoint point downsample grid geometry로 보정한다.
 *
 * @details 값을 factor 간격으로 선택하면 첫/마지막 sample 위치가 원본 cell center에 놓인다.
 * 따라서 output origin/vector를 sample endpoint에 맞춰 조정해 FileLoader의 VTK 변환이 같은 물리
 * 위치를 사용하게 한다.
 */
void configureDownsampledGridGeometry(
    const FileIOManager::Grid3DResult& source,
    int factor,
    FileIOManager::Grid3DResult& output) {
    if (factor <= 1 || source.coordinateConvention != GridCoordinateConvention::CellCentered) {
        output.coordinateConvention = source.coordinateConvention;
        return;
    }

    output.coordinateConvention = GridCoordinateConvention::EndpointPoint;

    float firstCoord[3] = {0.0f, 0.0f, 0.0f};
    float lastCoord[3] = {0.0f, 0.0f, 0.0f};
    for (int axis = 0; axis < 3; ++axis) {
        const int sourceDim = std::max(source.dims[axis], 1);
        const int outputDim = std::max(output.dims[axis], 1);
        const int lastSourceIndex = std::min((outputDim - 1) * factor, sourceDim - 1);
        firstCoord[axis] = 0.5f / static_cast<float>(sourceDim);
        lastCoord[axis] = (static_cast<float>(lastSourceIndex) + 0.5f) /
            static_cast<float>(sourceDim);
    }

    for (int component = 0; component < 3; ++component) {
        output.origin[component] = source.origin[component];
        for (int axis = 0; axis < 3; ++axis) {
            output.origin[component] += firstCoord[axis] * source.vectors[axis][component];
            output.vectors[axis][component] =
                (lastCoord[axis] - firstCoord[axis]) * source.vectors[axis][component];
        }
    }
}
} // namespace

// ============================================================================
// 정적 데이터
// ============================================================================

// XSF의 atomic number 입력과 fallback symbol 변환에서 사용하는 lookup table이다.
const char* FileIOManager::s_chemicalSymbols[] = {
    "X", "H", "He", "Li", "Be", "B", "C", "N", "O", "F", "Ne", 
    "Na", "Mg", "Al", "Si", "P", "S", "Cl", "Ar", "K", "Ca", 
    "Sc", "Ti", "V", "Cr", "Mn", "Fe", "Co", "Ni", "Cu", "Zn", 
    "Ga", "Ge", "As", "Se", "Br", "Kr", "Rb", "Sr", "Y", "Zr", 
    "Nb", "Mo", "Tc", "Ru", "Rh", "Pd", "Ag", "Cd", "In", "Sn", 
    "Sb", "Te", "I", "Xe", "Cs", "Ba", "La", "Ce", "Pr", "Nd", 
    "Pm", "Sm", "Eu", "Gd", "Tb", "Dy", "Ho", "Er", "Tm", "Yb", 
    "Lu", "Hf", "Ta", "W", "Re", "Os", "Ir", "Pt", "Au", "Hg", 
    "Tl", "Pb", "Bi", "Po", "At", "Rn", "Fr", "Ra", "Ac", "Th", 
    "Pa", "U", "Np", "Pu", "Am", "Cm", "Bk", "Cf", "Es", "Fm", 
    "Md", "No", "Lr", "Rf", "Db", "Sg", "Bh", "Hs", "Mt", "Ds", 
    "Rg", "Cn", "Nh", "Fl", "Mc", "Lv", "Ts", "Og"
};

const size_t FileIOManager::s_numElements = 
    sizeof(FileIOManager::s_chemicalSymbols) / sizeof(FileIOManager::s_chemicalSymbols[0]);

// ============================================================================
// 생성자/소멸자
// ============================================================================

FileIOManager::FileIOManager(::AtomsSceneRuntime* parent)
    : m_parent(parent) {
    SPDLOG_DEBUG("FileIOManager initialized");
}

FileIOManager::~FileIOManager() {
    SPDLOG_DEBUG("FileIOManager destroyed");
}

// ============================================================================
// Public 인터페이스
// ============================================================================

FileIOManager::ParseResult FileIOManager::loadXSFFile(const std::string& filePath) {
    SPDLOG_INFO("Loading XSF file: {}", filePath);

    // FileLoader가 content routing을 수행하더라도 직접 호출 경로를 위해 확장자 mismatch를 log에 남긴다.
    std::string ext = getFileExtension(filePath);
    if (ext != "xsf") {
        SPDLOG_WARN("File extension is not .xsf: {}", ext);
    }

    // 실제 section parsing은 private parser에 위임해 public API는 validation/logging boundary만 담당한다.
    return parseXSFFile(filePath);
}

FileIOManager::ParseResult FileIOManager::loadPOSCARFile(const std::string& filePath) {
    SPDLOG_INFO("Loading POSCAR file: {}", filePath);

    // POSCAR/CONTCAR는 확장자가 없을 수 있으므로 비어 있는 extension은 허용하고, 낯선 extension만 경고한다.
    std::string ext = getFileExtension(filePath);
    if (!ext.empty() && ext != "vasp" && ext != "poscar" && ext != "contcar") {
        SPDLOG_WARN("File extension is not a typical POSCAR extension: {}", ext);
    }

    return parsePOSCARFile(filePath);
}

FileIOManager::Grid3DParseResult FileIOManager::load3DGridXSFFile(const std::string& filePath) {
    SPDLOG_INFO("Loading XSF grid file: {}", filePath);

    // DATAGRID_3D는 XSF container 안에 들어오므로 extension은 경고만 하고 token parser가 최종 판별한다.
    std::string ext = getFileExtension(filePath);
    if (ext != "xsf") {
        SPDLOG_WARN("File extension is not .xsf: {}", ext);
    }

    return parse3DGridXSFFile(filePath);
}

FileIOManager::ParseResult FileIOManager::loadCIFFile(
    const std::string& filePath) {

    SPDLOG_INFO("Loading CIF file: {}", filePath);

    // CIF는 확장자 기반 진입이 일반적이므로 mismatch를 log에 남기되 parsing은 계속 시도한다.
    std::string ext = getFileExtension(filePath);
    if (ext != "cif") {
        SPDLOG_WARN("File extension is not .cif: {}", ext);
    }

    return parseCIFFile(filePath);
}

FileIOManager::ParseResult FileIOManager::loadMOLFile(
    const std::string& filePath) {

    SPDLOG_INFO("Loading MOL file: {}", filePath);

    // MOL V2000 parser는 확장자와 무관하게 counts line을 다시 검증한다.
    std::string ext = getFileExtension(filePath);
    if (ext != "mol") {
        SPDLOG_WARN("File extension is not .mol: {}", ext);
    }

    return parseMOLFile(filePath);
}

FileIOManager::ParseResult FileIOManager::loadFDFFile(
    const std::string& filePath) {

    SPDLOG_INFO("Loading FDF file: {}", filePath);

    // FDF parser는 FileLoader content detector에서도 호출될 수 있으므로 extension mismatch는 경고에 그친다.
    std::string ext = getFileExtension(filePath);
    if (ext != "fdf") {
        SPDLOG_WARN("File extension is not .fdf: {}", ext);
    }

    return parseFDFFile(filePath);
}


void FileIOManager::SetProgressCallback(std::function<void(float)> callback) {
    // 새 parser run의 progress가 이전 파일 진행률과 섞이지 않도록 throttling 상태를 함께 초기화한다.
    m_progressCallback = std::move(callback);
    m_lastProgress = -1.0f;
    m_lastProgressTime = std::chrono::steady_clock::time_point{};
    m_progressCounter = 0;
}

bool FileIOManager::saveXSFFile(const std::string& filePath, 
                                const float cellVectors[3][3],
                                const std::vector<AtomData>& atoms) {
    SPDLOG_WARN("XSF file saving not implemented yet");
    return false;
}

bool FileIOManager::initializeStructureFromXSF(const std::string& filePath, ::AtomsSceneRuntime* parent, std::string& errorMessage, std::vector<uint32_t>* outNewAtomIds) {
    // Legacy helper는 XSF parser 결과를 곧바로 initializeStructure()에 넘겨 기존 적용 경로를 재사용한다.
    auto result = loadXSFFile(filePath);
    if (!result.success) {
        errorMessage = result.errorMessage;
        return false;
    }
    return initializeStructure(result.cellVectors, result.atoms, parent, errorMessage, outNewAtomIds);
}

bool FileIOManager::initializeStructure(const float cellVectors[3][3], const std::vector<AtomData>& atomsData, ::AtomsSceneRuntime* parent, std::string& errorMessage, std::vector<uint32_t>* outNewAtomIds) {
    if (!parent) {
        errorMessage = "AtomsSceneRuntime parent is null";
        return false;
    }
    try {
        // 1. Domain cellInfo를 parser 결과 cell matrix로 교체하고 inverse matrix를 재계산한다.
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                cellInfo.matrix[i][j] = cellVectors[i][j];
            }
        }
        cellInfo.modified = true;
        atoms::domain::calculateInverseMatrix(cellInfo.matrix, cellInfo.invmatrix);

        parent->createUnitCell(cellInfo.matrix);

        // 2. ElementDatabase 기본 색상/반경을 사용해 original atom sphere를 생성한다.
        const auto& elementDB = atoms::domain::ElementDatabase::getInstance();
        for (const auto& atom : atomsData) {
            const std::string& symbol = atom.symbol;
            const float* position = atom.position;
            atoms::domain::Color4f color = elementDB.getDefaultColor(symbol);
            float radius = elementDB.getDefaultRadius(symbol);

            parent->createAtomSphere(symbol.c_str(), color, radius, position);
            if (outNewAtomIds && !atoms::domain::createdAtoms.empty()) {
                outNewAtomIds->push_back(atoms::domain::createdAtoms.back().id);
            }
        }

        // 3. 새로 import한 structure는 unit cell만 보이고 surrounding 복제 원자는 숨긴 상태로 시작한다.
        atoms::domain::setCellVisible(true);
        atoms::domain::setSurroundingsVisible(false);

        SPDLOG_INFO("Initialized structure: {} atoms", atomsData.size());
        return true;
    } catch (const std::exception& e) {
        errorMessage = e.what();
        return false;
    }
}

std::string FileIOManager::getSymbolFromAtomicNumber(int atomicNumber) {
    if (atomicNumber >= 0 && atomicNumber < static_cast<int>(s_numElements)) {
        return s_chemicalSymbols[atomicNumber];
    }
    return "X";
}

std::string FileIOManager::getFileExtension(const std::string& filePath) {
    size_t dotPos = filePath.find_last_of('.');
    if (dotPos == std::string::npos) {
        return "";
    }
    
    std::string ext = filePath.substr(dotPos + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), 
                  [](unsigned char c) { return std::tolower(c); });
    return ext;
}

// ============================================================================
// XSF 파싱 구현
// ============================================================================

FileIOManager::ParseResult FileIOManager::parseXSFFile(const std::string& filePath) {
    ParseResult result;

    // 1. 파일을 열고 progress 계산을 위해 전체 크기와 throttle 상태를 초기화한다.
    std::ifstream file(filePath);
    if (!file.is_open()) {
        result.success = false;
        result.errorMessage = "Failed to open file: " + filePath;
        SPDLOG_ERROR("{}", result.errorMessage);
        return result;
    }

    std::streampos fileSize = 0;
    file.seekg(0, std::ios::end);
    fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    m_lastProgress = -1.0f;
    m_lastProgressTime = std::chrono::steady_clock::time_point{};
    m_progressCounter = 0;

    std::string line;
    bool readingPrimvec = false;
    bool readingPrimcoord = false;
    int atomCount = 0;
    int currentAtomLine = 0;
    int primvecLine = 0;

    try {
        // 2. XSF structure section을 line 단위로 훑으며 PRIMVEC와 PRIMCOORD 상태만 추적한다.
        reportProgress(file, fileSize, true);
        while (std::getline(file, line)) {
            ++m_progressCounter;
            if (m_progressCounter % kLineStep == 0) {
                reportProgress(file, fileSize);
            }
            std::istringstream iss(line);
            std::string firstToken;
            iss >> firstToken;
            
            if (firstToken == "CRYSTAL") {
                SPDLOG_DEBUG("Found CRYSTAL keyword");
                continue;
            }
            
            if (firstToken == "PRIMVEC") {
                SPDLOG_DEBUG("Starting PRIMVEC section");
                readingPrimvec = true;
                primvecLine = 0;
                continue;
            }
            
            if (readingPrimvec) {
                // PRIMVEC 다음 3줄은 real-space cell vector로 순서대로 들어온다.
                if (primvecLine < 3) {
                    if (!parsePrimvecLine(line, primvecLine, result.cellVectors)) {
                        SPDLOG_WARN("Failed to parse PRIMVEC line {}", primvecLine);
                    }
                    primvecLine++;
                    
                    if (primvecLine >= 3) {
                        readingPrimvec = false;
                        SPDLOG_DEBUG("Completed PRIMVEC section");
                    }
                }
            }
            
            if (firstToken == "PRIMCOORD") {
                SPDLOG_DEBUG("Starting PRIMCOORD section");
                readingPrimcoord = true;
                currentAtomLine = 0;
                continue;
            }
            
            if (readingPrimcoord) {
                if (currentAtomLine == 0) {
                    // PRIMCOORD 첫 줄은 atom count와 coordinate flag를 담는다. 여기서는 count만 사용한다.
                    iss.str(line);
                    iss >> atomCount;
                    SPDLOG_DEBUG("Expecting {} atoms", atomCount);
                    currentAtomLine++;
                    continue;
                }
                
                if (currentAtomLine <= atomCount) {
                    // 이후 atomCount개 줄은 atomic number와 Cartesian 좌표로 해석한다.
                    if (parseAtomLine(line, result.atoms)) {
                        SPDLOG_DEBUG("Parsed atom {}/{}", currentAtomLine, atomCount);
                    } else {
                        SPDLOG_WARN("Failed to parse atom line {}", currentAtomLine);
                    }
                    
                    currentAtomLine++;
                    if (currentAtomLine > atomCount) {
                        readingPrimcoord = false;
                        SPDLOG_DEBUG("Completed PRIMCOORD section");
                    }
                }
            }
        }

        // 3. EOF에 도달하면 progress를 완료로 밀어주고, 필수 section이 모두 채워졌는지 검증한다.
        reportProgress(file, fileSize, true);
        file.close();
        if (m_progressCallback) {
            m_progressCallback(1.0f);
        }
        
        if (primvecLine == 3 && !result.atoms.empty()) {
            result.success = true;
            SPDLOG_INFO("Successfully parsed XSF file: {} atoms, cell vectors complete", 
                       result.atoms.size());
        } else {
            result.success = false;
            result.errorMessage = "Invalid XSF file structure";
            SPDLOG_ERROR("{}: Cell vectors: {}, Atoms: {}", 
                        result.errorMessage, primvecLine, result.atoms.size());
        }
        
    } catch (const std::exception& e) {
        // parser 예외는 FileLoader popup에서 그대로 보여줄 수 있도록 errorMessage에 보존한다.
        result.success = false;
        result.errorMessage = "Exception during parsing: " + std::string(e.what());
        SPDLOG_ERROR("{}", result.errorMessage);
    }
    
    return result;
}

FileIOManager::ParseResult FileIOManager::parsePOSCARFile(const std::string& filePath) {
    ParseResult result;

    // 1. POSCAR 문법 세부 처리는 PoscarParser/VaspStructureParser에 위임한다.
    auto parsed = PoscarParser::parse(filePath);
    if (!parsed.success) {
        result.success = false;
        result.errorMessage = parsed.errorMessage.empty()
            ? "Invalid POSCAR/CONTCAR file"
            : parsed.errorMessage;
        SPDLOG_ERROR("{}", result.errorMessage);
        return result;
    }

    // 2. VASP lattice를 공통 ParseResult cellVectors로 복사한다.
    const auto& structure = parsed.structure;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            result.cellVectors[i][j] = structure.lattice[i][j];
        }
    }

    // 3. element별 atom count를 펼치고 Direct 좌표는 Cartesian 좌표로 변환한다.
    size_t atomIndex = 0;
    for (size_t elemIdx = 0; elemIdx < structure.atomCounts.size(); ++elemIdx) {
        const std::string symbol =
            elemIdx < structure.elements.size() ? structure.elements[elemIdx] : "X";
        const int count = structure.atomCounts[elemIdx];
        for (int i = 0; i < count; ++i) {
            if (atomIndex >= structure.positions.size()) {
                result.success = false;
                result.errorMessage = "POSCAR atom position count is shorter than atom counts";
                SPDLOG_ERROR("{}", result.errorMessage);
                return result;
            }

            const auto& pos = structure.positions[atomIndex++];
            float cart[3] = {pos[0], pos[1], pos[2]};
            if (structure.isDirect) {
                // VASP Direct coordinate는 lattice vector 선형결합으로 Cartesian 좌표가 된다.
                cart[0] = pos[0] * structure.lattice[0][0] +
                          pos[1] * structure.lattice[1][0] +
                          pos[2] * structure.lattice[2][0];
                cart[1] = pos[0] * structure.lattice[0][1] +
                          pos[1] * structure.lattice[1][1] +
                          pos[2] * structure.lattice[2][1];
                cart[2] = pos[0] * structure.lattice[0][2] +
                          pos[1] * structure.lattice[1][2] +
                          pos[2] * structure.lattice[2][2];
            }
            result.atoms.emplace_back(symbol, cart[0], cart[1], cart[2]);
        }
    }

    // 4. position 수가 count 합보다 많으면 적용 가능한 원자만 사용하고 경고를 남긴다.
    if (atomIndex != structure.positions.size()) {
        SPDLOG_WARN("POSCAR has {} parsed positions but {} were assigned from atom counts",
                    structure.positions.size(), atomIndex);
    }

    result.success = true;
    SPDLOG_INFO("Successfully parsed POSCAR file: {} atoms", result.atoms.size());
    return result;
}

FileIOManager::ParseResult FileIOManager::parseFDFFile(const std::string& filePath) {
    ParseResult result;

    // 1. FDF parser는 stream 기반이므로 파일을 여기서 열고 세부 문법은 FdfStructureParser에 위임한다.
    std::ifstream file(filePath);
    if (!file.is_open()) {
        result.success = false;
        result.errorMessage = "Failed to open FDF file: " + filePath;
        SPDLOG_ERROR("{}", result.errorMessage);
        return result;
    }

    // 2. SIESTA FDF 결과가 구조 import에 필요한 cell과 atom을 모두 갖는지 검증한다.
    FdfStructure parsed = FdfStructureParser::parse(file);
    if (!parsed.success) {
        result.success = false;
        result.errorMessage = parsed.errorMessage.empty()
            ? "Invalid FDF structure file"
            : parsed.errorMessage;
        SPDLOG_ERROR("{}", result.errorMessage);
        return result;
    }

    if (!parsed.hasCell) {
        result.success = false;
        result.errorMessage = "FDF structure does not contain cell vectors";
        SPDLOG_ERROR("{}", result.errorMessage);
        return result;
    }

    if (parsed.atoms.empty()) {
        result.success = false;
        result.errorMessage = "FDF structure does not contain atoms";
        SPDLOG_ERROR("{}", result.errorMessage);
        return result;
    }

    // 3. parser warning은 import를 중단하지 않고 log로 보존한다.
    for (const auto& warning : parsed.warnings) {
        SPDLOG_WARN("{}", warning);
    }

    // 4. FDF parser가 이미 Cartesian atom 배열로 정규화한 값을 공통 ParseResult에 복사한다.
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            result.cellVectors[i][j] = parsed.cellVectors[i][j];
        }
    }

    result.atoms.reserve(parsed.atoms.size());
    for (const auto& atom : parsed.atoms) {
        result.atoms.emplace_back(
            atom.symbol,
            atom.cartesian[0],
            atom.cartesian[1],
            atom.cartesian[2]);
    }

    result.success = true;
    SPDLOG_INFO("Successfully parsed FDF file: {} atoms", result.atoms.size());
    return result;
}

FileIOManager::ParseResult FileIOManager::parseCIFFile(
    const std::string& filePath) {

    ParseResult result;
    setIdentityCell(result);

    // 1. CIF는 cell scalar와 atom_site loop를 한 pass에서 모으고, loop parsing 후 cell matrix를 만든다.
    std::ifstream file(filePath);
    if (!file.is_open()) {
        result.success = false;
        result.errorMessage = "Failed to open CIF file: " + filePath;
        return result;
    }

    struct ParsedAtom {
        std::string symbol;
        bool hasFractional = false;
        bool hasCartesian = false;
        float frac[3] = {0.0f, 0.0f, 0.0f};
        float cart[3] = {0.0f, 0.0f, 0.0f};
    };

    // ParsedAtom은 fractional/cartesian 중 파일이 제공한 좌표 종류를 표시한 뒤 마지막 변환 단계에서
    // 공통 Cartesian AtomData로 정규화된다.
    std::vector<ParsedAtom> parsedAtoms;

    // CIF cell scalar는 없을 경우 identity cell에 가까운 기본값을 유지한다.
    double a = 1.0;
    double b = 1.0;
    double c = 1.0;
    double alpha = 90.0;
    double beta = 90.0;
    double gamma = 90.0;

    std::string line;
    bool inLoop = false;
    std::vector<std::string> headers;

    // 2. line 단위로 comment를 제거하고, whitespace token으로 단순 CIF subset을 해석한다.
    while (std::getline(file, line)) {
        const size_t commentPos = line.find('#');
        if (commentPos != std::string::npos) {
            line = line.substr(0, commentPos);
        }

        line = trimCopy(line);
        if (line.empty()) {
            continue;
        }

        std::istringstream iss(line);
        std::vector<std::string> tokens;
        std::string token;

        while (iss >> token) {
            tokens.push_back(stripQuotes(token));
        }

        if (tokens.empty()) {
            continue;
        }

        try {
            // 2-1. cell length/angle scalar는 loop 외부 item으로 먼저 수집한다.
            if (tokens[0] == "_cell_length_a" && tokens.size() >= 2) {
                a = parseCifNumber(tokens[1]);
                continue;
            }

            if (tokens[0] == "_cell_length_b" && tokens.size() >= 2) {
                b = parseCifNumber(tokens[1]);
                continue;
            }

            if (tokens[0] == "_cell_length_c" && tokens.size() >= 2) {
                c = parseCifNumber(tokens[1]);
                continue;
            }

            if (tokens[0] == "_cell_angle_alpha" && tokens.size() >= 2) {
                alpha = parseCifNumber(tokens[1]);
                continue;
            }

            if (tokens[0] == "_cell_angle_beta" && tokens.size() >= 2) {
                beta = parseCifNumber(tokens[1]);
                continue;
            }

            if (tokens[0] == "_cell_angle_gamma" && tokens.size() >= 2) {
                gamma = parseCifNumber(tokens[1]);
                continue;
            }

            // 2-2. loop_ 이후 header 목록을 모아 atom_site data row의 column index로 사용한다.
            if (tokens[0] == "loop_") {
                inLoop = true;
                headers.clear();
                continue;
            }

            if (inLoop && !tokens[0].empty() && tokens[0][0] == '_') {
                headers.push_back(tokens[0]);
                continue;
            }

            // 2-3. atom_site loop가 아니거나 아직 필요한 header가 없으면 data row로 취급하지 않는다.
            if (!inLoop || headers.empty()) {
                continue;
            }

            int labelIndex = -1;
            int symbolIndex = -1;

            int fxIndex = -1;
            int fyIndex = -1;
            int fzIndex = -1;

            int cxIndex = -1;
            int cyIndex = -1;
            int czIndex = -1;

            // 2-4. 현재 loop header에서 symbol/label과 fractional/cartesian coordinate column을 찾는다.
            for (int i = 0; i < static_cast<int>(headers.size()); ++i) {
                const std::string& header = headers[i];

                if (header == "_atom_site_label") {
                    labelIndex = i;
                }
                else if (header == "_atom_site_type_symbol") {
                    symbolIndex = i;
                }
                else if (header == "_atom_site_fract_x") {
                    fxIndex = i;
                }
                else if (header == "_atom_site_fract_y") {
                    fyIndex = i;
                }
                else if (header == "_atom_site_fract_z") {
                    fzIndex = i;
                }
                else if (header == "_atom_site_Cartn_x") {
                    cxIndex = i;
                }
                else if (header == "_atom_site_Cartn_y") {
                    cyIndex = i;
                }
                else if (header == "_atom_site_Cartn_z") {
                    czIndex = i;
                }
            }

            const bool hasSymbolSource =
                symbolIndex >= 0 || labelIndex >= 0;

            const bool hasFractionalCoords =
                fxIndex >= 0 && fyIndex >= 0 && fzIndex >= 0;

            const bool hasCartesianCoords =
                cxIndex >= 0 && cyIndex >= 0 && czIndex >= 0;

            if (!hasSymbolSource ||
                (!hasFractionalCoords && !hasCartesianCoords)) {
                continue;
            }

            // 2-5. data row가 필요한 column 수보다 짧으면 multi-line/복잡 CIF로 보고 이 row는 건너뛴다.
            int maxIndex = -1;
            maxIndex = std::max(maxIndex, labelIndex);
            maxIndex = std::max(maxIndex, symbolIndex);
            maxIndex = std::max(maxIndex, fxIndex);
            maxIndex = std::max(maxIndex, fyIndex);
            maxIndex = std::max(maxIndex, fzIndex);
            maxIndex = std::max(maxIndex, cxIndex);
            maxIndex = std::max(maxIndex, cyIndex);
            maxIndex = std::max(maxIndex, czIndex);

            if (tokens.size() <= static_cast<size_t>(maxIndex)) {
                continue;
            }

            ParsedAtom atom;

            // 2-6. type symbol이 없으면 atom label에서 원소 기호를 추정한다.
            if (symbolIndex >= 0) {
                atom.symbol = stripQuotes(tokens[symbolIndex]);
            }
            else {
                atom.symbol = inferElementFromLabel(tokens[labelIndex]);
            }

            if (atom.symbol.empty() || atom.symbol == "." || atom.symbol == "?") {
                atom.symbol = "X";
            }

            // 2-7. fractional 좌표와 Cartesian 좌표가 모두 있으면 fractional을 우선 적용하도록 둘 다 저장한다.
            if (hasFractionalCoords) {
                atom.hasFractional = true;
                atom.frac[0] = static_cast<float>(parseCifNumber(tokens[fxIndex]));
                atom.frac[1] = static_cast<float>(parseCifNumber(tokens[fyIndex]));
                atom.frac[2] = static_cast<float>(parseCifNumber(tokens[fzIndex]));
            }

            if (hasCartesianCoords) {
                atom.hasCartesian = true;
                atom.cart[0] = static_cast<float>(parseCifNumber(tokens[cxIndex]));
                atom.cart[1] = static_cast<float>(parseCifNumber(tokens[cyIndex]));
                atom.cart[2] = static_cast<float>(parseCifNumber(tokens[czIndex]));
            }

            parsedAtoms.push_back(atom);
        }
        catch (...) {
            // 실패한 line을 그대로 포함해 FileLoader error popup에서 문제 위치를 유추할 수 있게 한다.
            result.success = false;
            result.errorMessage = "Failed to parse CIF line: " + line;
            return result;
        }
    }

    // 3. cell length/angle scalar를 conventional triclinic cell matrix로 변환한다.
    const double pi = 3.14159265358979323846;
    const double degToRad = pi / 180.0;

    const double alphaRad = alpha * degToRad;
    const double betaRad  = beta  * degToRad;
    const double gammaRad = gamma * degToRad;

    const double cosAlpha = std::cos(alphaRad);
    const double cosBeta  = std::cos(betaRad);
    const double cosGamma = std::cos(gammaRad);
    const double sinGamma = std::sin(gammaRad);

    // gamma가 0 또는 180도에 가까우면 b vector와 c vector 계산이 불안정하므로 import를 중단한다.
    if (std::abs(sinGamma) < 1e-8) {
        result.success = false;
        result.errorMessage = "Invalid CIF cell: sin(gamma) is zero";
        return result;
    }

    result.cellVectors[0][0] = static_cast<float>(a);
    result.cellVectors[0][1] = 0.0f;
    result.cellVectors[0][2] = 0.0f;

    result.cellVectors[1][0] = static_cast<float>(b * cosGamma);
    result.cellVectors[1][1] = static_cast<float>(b * sinGamma);
    result.cellVectors[1][2] = 0.0f;

    result.cellVectors[2][0] = static_cast<float>(c * cosBeta);
    result.cellVectors[2][1] = static_cast<float>(
        c * (cosAlpha - cosBeta * cosGamma) / sinGamma
    );

    const double czSquared =
        c * c
        - static_cast<double>(result.cellVectors[2][0]) *
          static_cast<double>(result.cellVectors[2][0])
        - static_cast<double>(result.cellVectors[2][1]) *
          static_cast<double>(result.cellVectors[2][1]);

    result.cellVectors[2][2] =
        static_cast<float>(std::sqrt(std::max(0.0, czSquared)));

    // 4. atom_site row를 공통 Cartesian AtomData로 변환한다.
    for (const auto& atom : parsedAtoms) {
        float cart[3] = {0.0f, 0.0f, 0.0f};

        if (atom.hasFractional) {
            // fractional atom_site 좌표는 방금 구성한 CIF cell matrix를 기준으로 Cartesian 변환한다.
            atoms::domain::fractionalToCartesian(
                atom.frac,
                cart,
                result.cellVectors
            );
        }
        else if (atom.hasCartesian) {
            // Cartesian column이 있는 CIF subset은 그대로 공통 결과에 전달한다.
            cart[0] = atom.cart[0];
            cart[1] = atom.cart[1];
            cart[2] = atom.cart[2];
        }
        else {
            continue;
        }

        result.atoms.emplace_back(
            atom.symbol,
            cart[0],
            cart[1],
            cart[2]
        );
    }

    // 5. 최소 하나 이상의 atom을 읽어야 FileLoader apply 단계로 전달한다.
    result.success = !result.atoms.empty();

    if (!result.success) {
        result.errorMessage = "No atoms found in CIF file";
    }

    return result;
}

FileIOManager::Grid3DParseResult FileIOManager::parse3DGridXSFFile(const std::string& filePath) {
    Grid3DParseResult result;

    // 1. XSF grid parser는 ATOMS payload와 DATAGRID_3D block을 같은 file에서 읽는다.
    // block keyword는 token parser와 line parser가 공유하므로 상수로 고정한다.
    const std::string blockBegin = "BEGIN_BLOCK_DATAGRID_3D";
    const std::string blockEnd = "END_BLOCK_DATAGRID_3D";
    const std::string gridPrefix = "BEGIN_DATAGRID_3D";
    const float kCellEps = 1e-6f;

    // 2. ATOMS payload 사전 스캔에 사용할 line 기반 local helper이다. DATAGRID value block은
    // whitespace token parser로 읽지만 ATOMS block은 line 경계가 더 안전하다.
    auto ltrim = [](const std::string& input) {
        size_t start = input.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) {
            return std::string();
        }
        return input.substr(start);
    };

    auto startsWith = [](const std::string& value, const std::string& prefix) {
        return value.rfind(prefix, 0) == 0;
    };

    auto isKeywordLine = [&](const std::string& trimmed) {
        return startsWith(trimmed, "BEGIN_") ||
               startsWith(trimmed, "END_") ||
               startsWith(trimmed, "PRIMVEC") ||
               startsWith(trimmed, "PRIMCOORD") ||
               startsWith(trimmed, "ATOMS");
    };

    {
        // 3. DATAGRID_3D 앞쪽에 ATOMS section이 있으면 grid 적용 뒤 같은 structure에 atoms/cell을
        // 함께 적용할 수 있도록 먼저 수집한다.
        std::ifstream atomsFile(filePath);
        if (atomsFile.is_open()) {
            std::string line;
            bool inAtoms = false;
            while (std::getline(atomsFile, line)) {
                std::string trimmed = ltrim(line);
                if (trimmed.empty()) {
                    continue;
                }
                if (!inAtoms) {
                    // ATOMS section이 DATAGRID block보다 앞에 있을 때만 payload로 취급한다.
                    if (startsWith(trimmed, "ATOMS")) {
                        inAtoms = true;
                        continue;
                    }
                    if (startsWith(trimmed, blockBegin)) {
                        break;
                    }
                    continue;
                }
                if (isKeywordLine(trimmed)) {
                    break;
                }
                // XSF ATOMS line은 atomic number와 Cartesian 좌표 네 값을 기대한다.
                std::istringstream iss(trimmed);
                int atomicNumber = 0;
                float x = 0.0f;
                float y = 0.0f;
                float z = 0.0f;
                if (!(iss >> atomicNumber >> x >> y >> z)) {
                    continue;
                }
                result.atoms.emplace_back(getSymbolFromAtomicNumber(atomicNumber), x, y, z);
            }
        }
    }

    // 4. grid 본문은 대형 value block을 포함하므로 token stream으로 읽고 file position 기반 progress를 보고한다.
    std::ifstream file(filePath);
    if (!file.is_open()) {
        result.success = false;
        result.errorMessage = "Failed to open file: " + filePath;
        SPDLOG_ERROR("{}", result.errorMessage);
        return result;
    }

    std::streampos fileSize = 0;
    file.seekg(0, std::ios::end);
    fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    m_lastProgress = -1.0f;
    m_lastProgressTime = std::chrono::steady_clock::time_point{};
    m_progressCounter = 0;

    bool inBlock = false;
    std::string token;

    reportProgress(file, fileSize, true);

    auto calcDownsampleDim = [](int dim, int factor) {
        if (dim <= 1) {
            return 1;
        }
        return (dim - 1) / factor + 1;
    };

    // 5. BEGIN_BLOCK_DATAGRID_3D 안에서 BEGIN_DATAGRID_3D* token을 만나면 하나의 gridSet을 만든다.
    while (file >> token) {
        ++m_progressCounter;
        if (m_progressCounter % kTokenStep == 0) {
            reportProgress(file, fileSize);
        }
        if (token == blockBegin) {
            inBlock = true;
            continue;
        }
        if (token == blockEnd) {
            inBlock = false;
            continue;
        }
        if (!inBlock) {
            continue;
        }

        if (token.rfind(gridPrefix, 0) != 0) {
            continue;
        }

        Grid3DSet gridSet;
        Grid3DResult& grid = gridSet.high;
        // label은 BEGIN_DATAGRID_3D_label처럼 token에 붙거나 다음 token으로 올 수 있어 두 형태를 모두 허용한다.
        if (token.size() > gridPrefix.size()) {
            size_t start = gridPrefix.size();
            if (token[start] == '_' || token[start] == ':') {
                start += 1;
            }
            if (start < token.size()) {
                grid.label = token.substr(start);
            }
        }
        if (grid.label.empty()) {
            if (!(file >> grid.label)) {
                result.success = false;
                result.errorMessage = "Missing DATAGRID_3D label";
                SPDLOG_ERROR("{}", result.errorMessage);
                return result;
            }
        }

        // 6. dimensions를 읽고 high/medium/low grid의 목표 크기를 미리 계산한다.
        if (!(file >> grid.dims[0] >> grid.dims[1] >> grid.dims[2])) {
            result.success = false;
            result.errorMessage = "Failed to read DATAGRID_3D dimensions";
            SPDLOG_ERROR("{}", result.errorMessage);
            return result;
        }
        if (grid.dims[0] <= 0 || grid.dims[1] <= 0 || grid.dims[2] <= 0) {
            result.success = false;
            result.errorMessage = "Invalid DATAGRID_3D dimensions";
            SPDLOG_ERROR("{}", result.errorMessage);
            return result;
        }

        gridSet.medium.label = grid.label;
        gridSet.low.label = grid.label;
        for (int axis = 0; axis < 3; ++axis) {
            gridSet.medium.dims[axis] = calcDownsampleDim(grid.dims[axis], 2);
            gridSet.low.dims[axis] = calcDownsampleDim(grid.dims[axis], 4);
        }
        gridSet.hasMedium = (gridSet.medium.dims[0] != grid.dims[0] ||
            gridSet.medium.dims[1] != grid.dims[1] ||
            gridSet.medium.dims[2] != grid.dims[2]);
        gridSet.hasLow = (gridSet.low.dims[0] != grid.dims[0] ||
            gridSet.low.dims[1] != grid.dims[1] ||
            gridSet.low.dims[2] != grid.dims[2]);

        // 7. origin과 vector는 high grid에서 읽은 뒤 quality grid에 복사하고, downsample geometry는
        // cell-centered convention을 endpoint point convention으로 보정한다.
        if (!(file >> grid.origin[0] >> grid.origin[1] >> grid.origin[2])) {
            result.success = false;
            result.errorMessage = "Failed to read DATAGRID_3D origin";
            SPDLOG_ERROR("{}", result.errorMessage);
            return result;
        }
        gridSet.medium.origin[0] = grid.origin[0];
        gridSet.medium.origin[1] = grid.origin[1];
        gridSet.medium.origin[2] = grid.origin[2];
        gridSet.low.origin[0] = grid.origin[0];
        gridSet.low.origin[1] = grid.origin[1];
        gridSet.low.origin[2] = grid.origin[2];

        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                if (!(file >> grid.vectors[i][j])) {
                    result.success = false;
                    result.errorMessage = "Failed to read DATAGRID_3D vectors";
                    SPDLOG_ERROR("{}", result.errorMessage);
                    return result;
                }
                gridSet.medium.vectors[i][j] = grid.vectors[i][j];
                gridSet.low.vectors[i][j] = grid.vectors[i][j];
            }
        }
        configureDownsampledGridGeometry(grid, 2, gridSet.medium);
        configureDownsampledGridGeometry(grid, 4, gridSet.low);
        // 8. FileLoader가 ATOMS payload의 unit cell을 렌더링할 수 있도록 첫 grid vector를 cell 후보로
        // 보관하고, 이후 grid block과 vector가 다르면 warning 상태를 남긴다.
        if (!result.hasCellVectors) {
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    result.cellVectors[i][j] = grid.vectors[i][j];
                }
            }
            result.hasCellVectors = true;
        } else if (result.cellVectorsConsistent) {
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    if (std::fabs(result.cellVectors[i][j] - grid.vectors[i][j]) > kCellEps) {
                        result.cellVectorsConsistent = false;
                        break;
                    }
                }
                if (!result.cellVectorsConsistent) {
                    break;
                }
            }
        }

        // 9. 대형 value block을 읽기 전에 vector capacity를 예약해 WASM heap에서 재할당 횟수를 줄인다.
        size_t totalValues = static_cast<size_t>(grid.dims[0]) *
                             static_cast<size_t>(grid.dims[1]) *
                             static_cast<size_t>(grid.dims[2]);
        grid.values.reserve(totalValues);
        size_t mediumTotal = static_cast<size_t>(gridSet.medium.dims[0]) *
                             static_cast<size_t>(gridSet.medium.dims[1]) *
                             static_cast<size_t>(gridSet.medium.dims[2]);
        size_t lowTotal = static_cast<size_t>(gridSet.low.dims[0]) *
                          static_cast<size_t>(gridSet.low.dims[1]) *
                          static_cast<size_t>(gridSet.low.dims[2]);
        if (gridSet.hasMedium) {
            gridSet.medium.values.reserve(mediumTotal);
        }
        if (gridSet.hasLow) {
            gridSet.low.values.reserve(lowTotal);
        }

        int iIndex = 0;
        int jIndex = 0;
        int kIndex = 0;
        // 10. high grid는 모든 value를 저장하고, medium/low grid는 index 간격에 맞는 sample만
        // 같은 streaming loop에서 채운다.
        for (size_t idx = 0; idx < totalValues; ++idx) {
            float value = 0.0f;
            if (!(file >> value)) {
                result.success = false;
                result.errorMessage = "Failed to read DATAGRID_3D values";
                SPDLOG_ERROR("{}", result.errorMessage);
                return result;
            }
            grid.values.push_back(value);
            if (gridSet.hasMedium && (iIndex % 2 == 0) && (jIndex % 2 == 0) && (kIndex % 2 == 0)) {
                gridSet.medium.values.push_back(value);
            }
            if (gridSet.hasLow && (iIndex % 4 == 0) && (jIndex % 4 == 0) && (kIndex % 4 == 0)) {
                gridSet.low.values.push_back(value);
            }
            ++iIndex;
            if (iIndex >= grid.dims[0]) {
                iIndex = 0;
                ++jIndex;
                if (jIndex >= grid.dims[1]) {
                    jIndex = 0;
                    ++kIndex;
                }
            }
            if (idx % kValueStep == 0) {
                reportProgress(file, fileSize);
            }
        }

        // 11. downsample grid는 원본 차원에 따라 예상 sample 수와 다를 수 있어 warning으로만 남긴다.
        if (gridSet.hasMedium && gridSet.medium.values.size() != mediumTotal) {
            SPDLOG_WARN("Medium grid value count mismatch: expected {}, got {}",
                mediumTotal, gridSet.medium.values.size());
        }
        if (gridSet.hasLow && gridSet.low.values.size() != lowTotal) {
            SPDLOG_WARN("Low grid value count mismatch: expected {}, got {}",
                lowTotal, gridSet.low.values.size());
        }

        // 12. value block 뒤에는 END_DATAGRID_3D가 와야 하며, block end가 먼저 나오면 파일 구조 오류이다.
        std::string endToken;
        if (!(file >> endToken)) {
            result.success = false;
            result.errorMessage = "Missing END_DATAGRID_3D token";
            SPDLOG_ERROR("{}", result.errorMessage);
            return result;
        }
        while (endToken != "END_DATAGRID_3D") {
            if (endToken == blockEnd) {
                result.success = false;
                result.errorMessage = "Unexpected END_BLOCK_DATAGRID_3D before END_DATAGRID_3D";
                SPDLOG_ERROR("{}", result.errorMessage);
                return result;
            }
            if (!(file >> endToken)) {
                result.success = false;
                result.errorMessage = "Missing END_DATAGRID_3D token";
                SPDLOG_ERROR("{}", result.errorMessage);
                return result;
            }
        }

        // 13. 완성된 gridSet은 FileLoader apply 단계에서 VTK dataset과 ChargeDensityUI entry로 변환된다.
        result.grids.push_back(std::move(gridSet));
    }

    // 14. 전체 token scan이 끝나면 progress를 완료 처리하고 최소 하나의 grid를 찾았는지 검증한다.
    reportProgress(file, fileSize, true);
    file.close();
    if (m_progressCallback) {
        m_progressCallback(1.0f);
    }

    if (result.grids.empty()) {
        result.success = false;
        result.errorMessage = "No DATAGRID_3D blocks found";
        SPDLOG_ERROR("{}", result.errorMessage);
        return result;
    }

    result.success = true;
    SPDLOG_INFO("Parsed DATAGRID_3D blocks: {}", result.grids.size());
    return result;
}

FileIOManager::ParseResult FileIOManager::parseMOLFile(
    const std::string& filePath)
{
    ParseResult result;
    setIdentityCell(result);

    // 1. MOL은 cell 정보를 제공하지 않는 구조 format으로 취급하므로 identity cell을 유지한다.
    std::ifstream file(filePath);

    if (!file.is_open()) {
        result.success = false;
        result.errorMessage =
            "Failed to open MOL file: " + filePath;
        return result;
    }

    std::string line;

    // 2. V2000 MOL header 세 줄은 structure 이름/program/comment 영역이며 현재 import에는 사용하지 않는다.
    std::getline(file, line);
    std::getline(file, line);
    std::getline(file, line);

    // 3. counts line에서 atom count를 읽고, 지원하지 않는 V3000 block은 명시적으로 거부한다.
    if (!std::getline(file, line)) {
        result.success = false;
        result.errorMessage =
            "Missing MOL counts line";
        return result;
    }

    if (line.find("V3000") != std::string::npos) {
        result.success = false;
        result.errorMessage =
            "MOL V3000 is not supported yet";
        return result;
    }

    int atomCount = 0;

    try {
        atomCount = std::stoi(line.substr(0, 3));
    }
    catch (...) {
        result.success = false;
        result.errorMessage =
            "Invalid MOL counts line";
        return result;
    }

    // 4. atom block은 V2000 fixed-width를 우선 사용하고, 짧은 line은 whitespace fallback을 시도한다.
    for (int i = 0; i < atomCount; ++i) {

        if (!std::getline(file, line)) {
            result.success = false;
            result.errorMessage =
                "Unexpected EOF in atom block";
            return result;
        }

        try {

            float x = 0.f;
            float y = 0.f;
            float z = 0.f;
            std::string symbol;

            if (line.size() >= 34) {

                x = std::stof(line.substr(0, 10));
                y = std::stof(line.substr(10, 10));
                z = std::stof(line.substr(20, 10));

                symbol = trimCopy(
                    line.substr(31, 3)
                );
            }
            else {

                std::istringstream iss(line);

                if (!(iss >> x >> y >> z >> symbol)) {
                    throw std::runtime_error(
                        "Failed fallback parse");
                }
            }

            if (symbol.empty()) {
                symbol = "X";
            }

            result.atoms.emplace_back(
                symbol,
                x,
                y,
                z
            );
        }
        catch (...) {

            result.success = false;
            result.errorMessage =
                "Failed to parse MOL atom line: " + line;

            return result;
        }
    }

    // 5. bond block은 현재 AtomsSceneRuntime 적용 경로에서 사용하지 않으므로 atom 좌표만 검증한다.
    result.success = !result.atoms.empty();

    if (!result.success) {
        result.errorMessage =
            "No atoms found in MOL file";
    }

    return result;
}

void FileIOManager::reportProgress(std::ifstream& file, std::streampos totalSize, bool force) {
    // 1. progress callback이 없거나 file size를 모르면 parser hot path 비용을 피한다.
    if (!m_progressCallback) {
        return;
    }
    if (totalSize <= 0) {
        return;
    }

    auto now = std::chrono::steady_clock::now();
    if (!force) {
        // 2. 대형 grid value loop에서는 호출 빈도를 시간 기준으로 제한한다.
        if (m_lastProgressTime.time_since_epoch().count() != 0) {
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_lastProgressTime);
            if (elapsed.count() < kMinProgressIntervalMs) {
                return;
            }
        }
    }

    // 3. tellg()가 실패한 EOF/stream 상태에서는 force 호출일 때만 완료 progress로 처리한다.
    std::streampos pos = file.tellg();
    if (pos == std::streampos(-1)) {
        if (!force) {
            return;
        }
        pos = totalSize;
    } else if (pos <= 0 && !force) {
        return;
    }

    // 4. file position을 0.0~1.0으로 clamp한다.
    float progress = static_cast<float>(pos) / static_cast<float>(totalSize);
    if (progress > 1.0f) {
        progress = 1.0f;
    }
    if (progress < 0.0f) {
        progress = 0.0f;
    }

    if (!force) {
        // 5. 값 변화가 작으면 UI popup 갱신을 생략해 parsing 중 main thread callback 부담을 줄인다.
        if (m_lastProgress >= 0.0f && progress - m_lastProgress < 0.01f && progress < 1.0f) {
            return;
        }
    }

    m_lastProgress = progress;
    m_lastProgressTime = now;
    m_progressCallback(progress);
}

bool FileIOManager::parsePrimvecLine(const std::string& line, int primvecLine, 
                                     float cellVectors[3][3]) {
    // PRIMVEC는 정확히 세 줄만 유효하므로 범위 밖 index는 parser 오류로 처리한다.
    if (primvecLine < 0 || primvecLine >= 3) {
        return false;
    }
    
    std::istringstream iss(line);
    float v1, v2, v3;
    
    if (iss >> v1 >> v2 >> v3) {
        cellVectors[primvecLine][0] = v1;
        cellVectors[primvecLine][1] = v2;
        cellVectors[primvecLine][2] = v3;
        
        SPDLOG_DEBUG("PRIMVEC[{}]: ({:.6f}, {:.6f}, {:.6f})", 
                    primvecLine, v1, v2, v3);
        return true;
    }
    
    return false;
}

bool FileIOManager::parseAtomLine(const std::string& line, 
                                  std::vector<AtomData>& atoms) {
    // XSF PRIMCOORD atom line은 atomic number와 Cartesian x/y/z 네 값을 기대한다.
    std::istringstream iss(line);
    int atomicNum;
    float x, y, z;
    
    if (iss >> atomicNum >> x >> y >> z) {
        std::string symbol = getSymbolFromAtomicNumber(atomicNum);
        atoms.push_back(AtomData(symbol, x, y, z));
        
        SPDLOG_DEBUG("Parsed atom: {} ({}) at ({:.6f}, {:.6f}, {:.6f})", 
                    symbol, atomicNum, x, y, z);
        return true;
    }
    
    return false;
}

} // namespace infrastructure
} // namespace atoms
