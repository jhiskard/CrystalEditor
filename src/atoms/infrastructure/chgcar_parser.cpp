/**
 * @file chgcar_parser.cpp
 * @brief ChgcarParser의 VASP 구조 block 파싱, CHGCAR density block 파싱, spin/magnetization labeling을 구현한다.
 *
 * @details VaspStructureParser가 구조 header를 읽은 뒤, 이 파일은 이어지는 volumetric block들을
 * grid shape, value stream, augmentation text section으로 나누어 처리한다. VASP file order values는
 * ChargeDensityUI/renderer가 사용하는 내부 order로 재배열하고, cell volume과 grid point 수로
 * density normalization을 수행한다.
 */
#include "chgcar_parser.h"
#include "vasp_structure_parser.h"
#include "../../config/log_config.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <utility>

namespace atoms {
namespace infrastructure {

namespace {
/**
 * @brief progress callback을 너무 자주 호출하지 않기 위한 최소 시간 간격.
 */
constexpr int kMinProgressIntervalMs = 1000;

/**
 * @brief density parser에서 progress 위치를 sampling하는 line 간격.
 */
constexpr uint64_t kProgressLineStep = 256;

/**
 * @brief 문자열 양끝 공백을 제거한다.
 */
std::string trim(const std::string& str) {
    const size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, last - first + 1);
}

/**
 * @brief 대소문자 독립 marker 검사를 위해 lower-case copy를 만든다.
 */
std::string toLowerCopy(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

/**
 * @brief whitespace 기준 token vector를 만든다.
 */
std::vector<std::string> split(const std::string& str) {
    std::vector<std::string> tokens;
    std::istringstream iss(str);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

/**
 * @brief CHGCAR grid shape line 판별용 signed integer token인지 검사한다.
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
 * @brief VASP Fortran exponent 표기를 C++ stof가 읽을 수 있는 표기로 바꿔 float로 변환한다.
 */
float parseVaspFloat(const std::string& str) {
    std::string value = str;
    for (char& c : value) {
        if (c == 'D' || c == 'd' || c == 'E') {
            c = 'e';
        }
    }
    return std::stof(value);
}

/**
 * @brief lattice determinant의 절댓값으로 cell volume을 계산한다.
 */
float cellVolume(const float lattice[3][3]) {
    const float det =
        lattice[0][0] * (lattice[1][1] * lattice[2][2] - lattice[1][2] * lattice[2][1]) -
        lattice[0][1] * (lattice[1][0] * lattice[2][2] - lattice[1][2] * lattice[2][0]) +
        lattice[0][2] * (lattice[1][0] * lattice[2][1] - lattice[1][1] * lattice[2][0]);
    return std::fabs(det);
}

/**
 * @brief `nx ny nz` 형태의 CHGCAR grid shape line을 읽는다.
 */
bool parseGridShapeLine(const std::string& line, std::array<int, 3>& shape) {
    const auto tokens = split(line);
    if (tokens.size() != 3) {
        return false;
    }
    if (!isIntegerToken(tokens[0]) || !isIntegerToken(tokens[1]) || !isIntegerToken(tokens[2])) {
        return false;
    }
    try {
        shape = {std::stoi(tokens[0]), std::stoi(tokens[1]), std::stoi(tokens[2])};
    } catch (...) {
        return false;
    }
    return shape[0] > 0 && shape[1] > 0 && shape[2] > 0;
}

/**
 * @brief grid shape에서 전체 sample 수를 계산한다.
 */
size_t totalGridPoints(const std::array<int, 3>& shape) {
    return static_cast<size_t>(shape[0]) *
           static_cast<size_t>(shape[1]) *
           static_cast<size_t>(shape[2]);
}

/**
 * @brief stream 위치를 기준으로 progress callback을 throttling해 호출한다.
 */
void reportProgress(std::istream& stream,
                    std::streampos totalSize,
                    const ChgcarParser::ProgressCallback& progressCallback,
                    float& lastProgress,
                    std::chrono::steady_clock::time_point& lastProgressTime,
                    bool force = false) {
    if (!progressCallback || totalSize <= 0) {
        return;
    }

    auto now = std::chrono::steady_clock::now();
    if (!force && lastProgressTime.time_since_epoch().count() != 0) {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastProgressTime);
        if (elapsed.count() < kMinProgressIntervalMs) {
            return;
        }
    }

    std::streampos pos = stream.tellg();
    if (pos == std::streampos(-1)) {
        if (!force) {
            return;
        }
        pos = totalSize;
    } else if (pos <= 0 && !force) {
        return;
    }

    float progress = static_cast<float>(pos) / static_cast<float>(totalSize);
    progress = std::clamp(progress, 0.0f, 1.0f);
    if (!force && lastProgress >= 0.0f && progress - lastProgress < 0.01f && progress < 1.0f) {
        return;
    }

    lastProgress = progress;
    lastProgressTime = now;
    progressCallback(progress);
}

/**
 * @brief VASP file order density values를 renderer/UI 내부 order로 재배열한다.
 *
 * @details 파일은 ix가 가장 빠르게 변하는 순서로 저장되고, 내부 order는 z/y/x 접근에 맞춰
 * index를 배치한다. ChargeDensityRenderer와 grid entry 생성 경로의 indexing과 함께 유지되어야 한다.
 */
void reorderFileOrderToInternalOrder(const std::array<int, 3>& shape,
                                     const std::vector<float>& fileOrder,
                                     std::vector<float>& internalOrder) {
    const int nx = shape[0];
    const int ny = shape[1];
    const int nz = shape[2];
    const size_t total = totalGridPoints(shape);
    internalOrder.assign(total, 0.0f);

    for (int iz = 0; iz < nz; ++iz) {
        for (int iy = 0; iy < ny; ++iy) {
            for (int ix = 0; ix < nx; ++ix) {
                const size_t fileIndex = static_cast<size_t>(ix)
                    + static_cast<size_t>(iy) * static_cast<size_t>(nx)
                    + static_cast<size_t>(iz) * static_cast<size_t>(nx) * static_cast<size_t>(ny);
                const size_t internalIndex = static_cast<size_t>(iz)
                    + static_cast<size_t>(iy) * static_cast<size_t>(nz)
                    + static_cast<size_t>(ix) * static_cast<size_t>(ny) * static_cast<size_t>(nz);
                if (fileIndex < fileOrder.size()) {
                    internalOrder[internalIndex] = fileOrder[fileIndex];
                }
            }
        }
    }
}

/**
 * @brief volumetric block의 min/max 값을 갱신한다.
 */
void updateBlockStats(ChgcarParser::VolumetricBlock& block) {
    if (block.density.empty()) {
        block.minValue = 0.0f;
        block.maxValue = 0.0f;
        return;
    }
    const auto [minIt, maxIt] = std::minmax_element(block.density.begin(), block.density.end());
    block.minValue = *minIt;
    block.maxValue = *maxIt;
}

/**
 * @brief 두 grid shape가 같은지 비교한다.
 */
bool sameShape(const std::array<int, 3>& lhs, const std::array<int, 3>& rhs) {
    return lhs[0] == rhs[0] && lhs[1] == rhs[1] && lhs[2] == rhs[2];
}

/**
 * @brief charge와 magnetization density에서 spin up/down 파생 block을 만든다.
 */
ChgcarParser::VolumetricBlock makeDerivedSpinBlock(
    const ChgcarParser::VolumetricBlock& charge,
    const ChgcarParser::VolumetricBlock& magnetization,
    const std::string& label,
    float magnetizationSign) {
    ChgcarParser::VolumetricBlock block;
    block.label = label;
    block.gridShape = charge.gridShape;
    block.density.resize(charge.density.size(), 0.0f);
    for (size_t i = 0; i < block.density.size(); ++i) {
        block.density[i] = (charge.density[i] + magnetizationSign * magnetization.density[i]) * 0.5f;
    }
    updateBlockStats(block);
    return block;
}

/**
 * @brief raw volumetric block 개수에 따라 label과 legacy 대표 필드를 채운다.
 *
 * @details CHGCAR block 수가 1이면 charge, 2이면 charge/magnetization으로 보고 spin_up/down을
 * 파생한다. 4개이면 non-collinear sigma_1/2/3 magnetization component로 label을 붙인다.
 */
void labelBlocksAndPopulateLegacyFields(ChgcarParser::ParseResult& result) {
    const size_t rawBlockCount = result.volumetricBlocks.size();
    if (rawBlockCount == 0) {
        return;
    }

    if (rawBlockCount == 1) {
        result.volumetricBlocks[0].label = "charge";
    } else if (rawBlockCount == 2) {
        result.volumetricBlocks[0].label = "charge";
        result.volumetricBlocks[1].label = "magnetization";
    } else if (rawBlockCount == 4) {
        result.volumetricBlocks[0].label = "charge";
        result.volumetricBlocks[1].label = "magnetization_x (sigma_1)";
        result.volumetricBlocks[2].label = "magnetization_y (sigma_2)";
        result.volumetricBlocks[3].label = "magnetization_z (sigma_3)";
    } else {
        result.volumetricBlocks[0].label = "charge";
        for (size_t i = 1; i < rawBlockCount; ++i) {
            result.volumetricBlocks[i].label = "volumetric_" + std::to_string(i + 1);
        }
    }

    if (rawBlockCount == 2 &&
        sameShape(result.volumetricBlocks[0].gridShape, result.volumetricBlocks[1].gridShape) &&
        result.volumetricBlocks[0].density.size() == result.volumetricBlocks[1].density.size()) {
        result.volumetricBlocks.push_back(
            makeDerivedSpinBlock(result.volumetricBlocks[0], result.volumetricBlocks[1], "spin_up", 1.0f));
        result.volumetricBlocks.push_back(
            makeDerivedSpinBlock(result.volumetricBlocks[0], result.volumetricBlocks[1], "spin_down", -1.0f));
        result.hasSpinPolarization = true;
        result.spinDensity = result.volumetricBlocks[1].density;
    }

    const auto& charge = result.volumetricBlocks.front();
    result.gridShape = charge.gridShape;
    result.density = charge.density;
    result.minValue = charge.minValue;
    result.maxValue = charge.maxValue;
}

/**
 * @brief augmentation line이 imaginary augmentation marker를 포함하는지 판정한다.
 */
bool isImaginaryAugmentationLine(const std::string& line) {
    const std::string lower = toLowerCopy(line);
    return lower.find("augmentation") != std::string::npos &&
           lower.find("imag") != std::string::npos;
}

} // namespace

ChgcarParser::ParseResult ChgcarParser::parse(const std::string& filePath, ProgressCallback progressCallback) {
    // 1. 파일을 열고 progress 계산을 위해 전체 크기를 구한다.
    std::ifstream file(filePath);
    if (!file.is_open()) {
        ParseResult result;
        result.errorMessage = "Failed to open file: " + filePath;
        return result;
    }

    file.seekg(0, std::ios::end);
    const std::streampos fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    ParseResult result;
    float lastProgress = -1.0f;
    std::chrono::steady_clock::time_point lastProgressTime{};
    reportProgress(file, fileSize, progressCallback, lastProgress, lastProgressTime, true);

    // 2. POSCAR/CONTCAR와 동일한 구조 header를 먼저 읽는다. 실패하면 density block을 시도하지 않는다.
    if (!parseStructureBlock(file, result)) {
        return result;
    }

    // 3. 구조 block 이후의 CHGCAR volumetric data를 모두 읽는다.
    if (!parseDensityData(file, result, progressCallback, fileSize)) {
        return result;
    }

    // 4. 파일 기반 parser는 마지막 progress를 명시적으로 1.0까지 밀어준다.
    reportProgress(file, fileSize, progressCallback, lastProgress, lastProgressTime, true);
    if (progressCallback) {
        progressCallback(1.0f);
    }

    result.success = true;
    SPDLOG_INFO("CHGCAR parsed successfully: {} atoms, {} volumetric blocks",
                result.positions.size(), result.volumetricBlocks.size());
    return result;
}

ChgcarParser::ParseResult ChgcarParser::parseFromString(const std::string& content) {
    ParseResult result;
    std::istringstream stream(content);

    // 1. 문자열 기반 parser는 test/helper 경로라 file size 기반 progress 없이 같은 parsing 단계를 재사용한다.
    if (!parseStructureBlock(stream, result)) {
        return result;
    }

    // 2. stream 위치가 구조 block 뒤로 이동한 상태에서 density data를 이어서 읽는다.
    if (!parseDensityData(stream, result)) {
        return result;
    }

    result.success = true;
    SPDLOG_INFO("CHGCAR parsed successfully: {} atoms, {} volumetric blocks",
                result.positions.size(), result.volumetricBlocks.size());
    return result;
}

bool ChgcarParser::parseStructureBlock(std::istream& stream, ParseResult& result) {
    // VASP 구조 header는 POSCAR parser와 같은 문법이므로 전용 parser에 위임한다.
    VaspStructure structure = VaspStructureParser::parse(stream);
    if (!structure.success) {
        result.errorMessage = structure.errorMessage;
        return false;
    }

    // ParseResult는 CHGCAR density와 함께 구조 정보를 보존해야 하므로 VaspStructure 필드를 복사/이동한다.
    result.systemName = structure.systemName;
    result.scale = structure.scale;
    result.elements = std::move(structure.elements);
    result.atomCounts = std::move(structure.atomCounts);
    result.positions = std::move(structure.positions);
    result.isDirect = structure.isDirect;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            result.lattice[i][j] = structure.lattice[i][j];
        }
    }
    return true;
}

bool ChgcarParser::parseDensityData(std::istream& stream,
                                    ParseResult& result,
                                    const ProgressCallback& progressCallback,
                                    std::streampos totalSize) {
    // 1. CHGCAR density는 total grid sum을 cell volume과 grid point 수로 나눠 물리 density로 정규화한다.
    const float volume = cellVolume(result.lattice);
    if (volume <= 0.0f) {
        result.errorMessage = "Invalid cell volume for CHGCAR density normalization";
        return false;
    }

    std::string line;
    std::string pendingGridLine;
    bool hasPendingGridLine = false;
    uint64_t lineCounter = 0;
    float lastProgress = -1.0f;
    std::chrono::steady_clock::time_point lastProgressTime{};
    reportProgress(stream, totalSize, progressCallback, lastProgress, lastProgressTime, true);

    // 2. CHGCAR는 `grid shape -> values -> optional augmentation -> next grid shape`가 반복된다.
    while (true) {
        std::array<int, 3> shape = {0, 0, 0};
        if (hasPendingGridLine) {
            // 이전 augmentation scan에서 다음 grid shape line을 미리 만났으면 현재 block의 시작으로 재사용한다.
            line = pendingGridLine;
            hasPendingGridLine = false;
        } else {
            // 빈 줄과 구조 block 뒤 여백을 건너뛰고 다음 grid shape 후보 line을 찾는다.
            bool foundGridLine = false;
            while (std::getline(stream, line)) {
                ++lineCounter;
                if (lineCounter % kProgressLineStep == 0) {
                    reportProgress(stream, totalSize, progressCallback, lastProgress, lastProgressTime);
                }
                if (trim(line).empty()) {
                    continue;
                }
                foundGridLine = true;
                break;
            }
            if (!foundGridLine) {
                // 더 이상 grid shape line이 없으면 정상 EOF로 loop를 끝낸다.
                break;
            }
        }

        // 3. 현재 block의 grid shape를 확정한다. shape가 아니면 CHGCAR density section이 깨진 것으로 본다.
        if (!parseGridShapeLine(line, shape)) {
            result.errorMessage = "Invalid CHGCAR grid size line: " + line;
            return false;
        }

        // 4. value block은 VASP file order로 먼저 읽는다. token parsing 실패는 warning으로 남기고
        // 부족분은 뒤에서 zero padding한다.
        const size_t totalPoints = totalGridPoints(shape);
        std::vector<float> fileOrderDensity;
        fileOrderDensity.reserve(totalPoints);

        while (fileOrderDensity.size() < totalPoints && std::getline(stream, line)) {
            ++lineCounter;
            if (lineCounter % kProgressLineStep == 0) {
                reportProgress(stream, totalSize, progressCallback, lastProgress, lastProgressTime);
            }

            const auto tokens = split(line);
            for (const auto& token : tokens) {
                if (fileOrderDensity.size() >= totalPoints) {
                    break;
                }
                try {
                    fileOrderDensity.push_back(parseVaspFloat(token));
                } catch (const std::exception& e) {
                    SPDLOG_WARN("Failed to parse CHGCAR density value '{}': {}", token, e.what());
                }
            }
        }

        // 5. 파일이 조기 종료되었거나 일부 token이 invalid이면 renderer 크기 계약을 맞추기 위해 zero padding한다.
        if (fileOrderDensity.size() != totalPoints) {
            SPDLOG_WARN("Expected {} density values, got {}. Padding with zeros.",
                        totalPoints, fileOrderDensity.size());
            fileOrderDensity.resize(totalPoints, 0.0f);
        }

        // 6. file order values를 내부 order로 재배열한 뒤 volume normalization과 min/max 통계를 적용한다.
        VolumetricBlock block;
        block.gridShape = shape;
        reorderFileOrderToInternalOrder(shape, fileOrderDensity, block.density);

        const float normalization = static_cast<float>(totalPoints) * volume;
        for (float& value : block.density) {
            value /= normalization;
        }
        updateBlockStats(block);

        const size_t blockIndex = result.volumetricBlocks.size();
        result.volumetricBlocks.push_back(std::move(block));

        // 7. density block 뒤의 augmentation text를 수집한다. 다음 grid shape line을 만나면 pending으로
        // 저장하고 다음 loop iteration에서 새 volumetric block으로 처리한다.
        AugmentationBlock augmentation;
        augmentation.afterVolumetricBlockIndex = blockIndex;
        while (std::getline(stream, line)) {
            ++lineCounter;
            if (lineCounter % kProgressLineStep == 0) {
                reportProgress(stream, totalSize, progressCallback, lastProgress, lastProgressTime);
            }

            const std::string trimmed = trim(line);
            if (trimmed.empty() && augmentation.lines.empty()) {
                continue;
            }

            // augmentation scan 중 다음 `nx ny nz` line을 만나면 현재 augmentation을 종료한다.
            std::array<int, 3> nextShape = {0, 0, 0};
            if (!trimmed.empty() && parseGridShapeLine(trimmed, nextShape)) {
                pendingGridLine = trimmed;
                hasPendingGridLine = true;
                break;
            }

            augmentation.isImaginary = augmentation.isImaginary || isImaginaryAugmentationLine(line);
            augmentation.lines.push_back(line);
        }

        // 8. 실제 augmentation line이 있었던 경우만 result에 보존한다.
        if (!augmentation.lines.empty()) {
            result.augmentationBlocks.push_back(std::move(augmentation));
        }

        // 다음 grid shape를 미리 찾지 못했다면 stream이 끝난 것이므로 전체 loop를 종료한다.
        if (!hasPendingGridLine) {
            break;
        }
    }

    // 9. 하나 이상의 volumetric block이 있어야 CHGCAR density import로 간주한다.
    if (result.volumetricBlocks.empty()) {
        result.errorMessage = "No CHGCAR volumetric data blocks found";
        return false;
    }

    // 10. raw block label, spin 파생 block, legacy 대표 필드를 한 번에 확정한다.
    labelBlocksAndPopulateLegacyFields(result);
    reportProgress(stream, totalSize, progressCallback, lastProgress, lastProgressTime, true);
    SPDLOG_INFO("CHGCAR density data: {} blocks, charge range=[{:.4e}, {:.4e}]",
                result.volumetricBlocks.size(), result.minValue, result.maxValue);
    return true;
}

} // namespace infrastructure
} // namespace atoms
