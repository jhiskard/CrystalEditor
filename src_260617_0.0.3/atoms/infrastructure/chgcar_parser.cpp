// atoms/infrastructure/chgcar_parser.cpp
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
constexpr int kMinProgressIntervalMs = 1000;
constexpr uint64_t kProgressLineStep = 256;

std::string trim(const std::string& str) {
    const size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, last - first + 1);
}

std::string toLowerCopy(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

std::vector<std::string> split(const std::string& str) {
    std::vector<std::string> tokens;
    std::istringstream iss(str);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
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

float parseVaspFloat(const std::string& str) {
    std::string value = str;
    for (char& c : value) {
        if (c == 'D' || c == 'd' || c == 'E') {
            c = 'e';
        }
    }
    return std::stof(value);
}

float cellVolume(const float lattice[3][3]) {
    const float det =
        lattice[0][0] * (lattice[1][1] * lattice[2][2] - lattice[1][2] * lattice[2][1]) -
        lattice[0][1] * (lattice[1][0] * lattice[2][2] - lattice[1][2] * lattice[2][0]) +
        lattice[0][2] * (lattice[1][0] * lattice[2][1] - lattice[1][1] * lattice[2][0]);
    return std::fabs(det);
}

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

size_t totalGridPoints(const std::array<int, 3>& shape) {
    return static_cast<size_t>(shape[0]) *
           static_cast<size_t>(shape[1]) *
           static_cast<size_t>(shape[2]);
}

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

bool sameShape(const std::array<int, 3>& lhs, const std::array<int, 3>& rhs) {
    return lhs[0] == rhs[0] && lhs[1] == rhs[1] && lhs[2] == rhs[2];
}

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

bool isImaginaryAugmentationLine(const std::string& line) {
    const std::string lower = toLowerCopy(line);
    return lower.find("augmentation") != std::string::npos &&
           lower.find("imag") != std::string::npos;
}

} // namespace

ChgcarParser::ParseResult ChgcarParser::parse(const std::string& filePath, ProgressCallback progressCallback) {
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

    if (!parseStructureBlock(file, result)) {
        return result;
    }

    if (!parseDensityData(file, result, progressCallback, fileSize)) {
        return result;
    }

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

    if (!parseStructureBlock(stream, result)) {
        return result;
    }

    if (!parseDensityData(stream, result)) {
        return result;
    }

    result.success = true;
    SPDLOG_INFO("CHGCAR parsed successfully: {} atoms, {} volumetric blocks",
                result.positions.size(), result.volumetricBlocks.size());
    return result;
}

bool ChgcarParser::parseStructureBlock(std::istream& stream, ParseResult& result) {
    VaspStructure structure = VaspStructureParser::parse(stream);
    if (!structure.success) {
        result.errorMessage = structure.errorMessage;
        return false;
    }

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

    while (true) {
        std::array<int, 3> shape = {0, 0, 0};
        if (hasPendingGridLine) {
            line = pendingGridLine;
            hasPendingGridLine = false;
        } else {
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
                break;
            }
        }

        if (!parseGridShapeLine(line, shape)) {
            result.errorMessage = "Invalid CHGCAR grid size line: " + line;
            return false;
        }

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

        if (fileOrderDensity.size() != totalPoints) {
            SPDLOG_WARN("Expected {} density values, got {}. Padding with zeros.",
                        totalPoints, fileOrderDensity.size());
            fileOrderDensity.resize(totalPoints, 0.0f);
        }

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

            std::array<int, 3> nextShape = {0, 0, 0};
            if (!trimmed.empty() && parseGridShapeLine(trimmed, nextShape)) {
                pendingGridLine = trimmed;
                hasPendingGridLine = true;
                break;
            }

            augmentation.isImaginary = augmentation.isImaginary || isImaginaryAugmentationLine(line);
            augmentation.lines.push_back(line);
        }

        if (!augmentation.lines.empty()) {
            result.augmentationBlocks.push_back(std::move(augmentation));
        }

        if (!hasPendingGridLine) {
            break;
        }
    }

    if (result.volumetricBlocks.empty()) {
        result.errorMessage = "No CHGCAR volumetric data blocks found";
        return false;
    }

    labelBlocksAndPopulateLegacyFields(result);
    reportProgress(stream, totalSize, progressCallback, lastProgress, lastProgressTime, true);
    SPDLOG_INFO("CHGCAR density data: {} blocks, charge range=[{:.4e}, {:.4e}]",
                result.volumetricBlocks.size(), result.minValue, result.maxValue);
    return true;
}

} // namespace infrastructure
} // namespace atoms
