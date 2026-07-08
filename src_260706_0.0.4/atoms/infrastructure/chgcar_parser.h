// atoms/infrastructure/chgcar_parser.h
#pragma once

#include "grid_coordinate_convention.h"

#include <array>
#include <functional>
#include <istream>
#include <string>
#include <vector>

namespace atoms {
namespace infrastructure {

class ChgcarParser {
public:
    using ProgressCallback = std::function<void(float)>;

    struct VolumetricBlock {
        std::string label;
        std::array<int, 3> gridShape = {0, 0, 0};
        std::vector<float> density;
        float minValue = 0.0f;
        float maxValue = 0.0f;
    };

    struct AugmentationBlock {
        size_t afterVolumetricBlockIndex = 0;
        bool isImaginary = false;
        std::vector<std::string> lines;
    };

    struct ParseResult {
        bool success = false;
        std::string errorMessage;

        std::string systemName;
        float scale = 1.0f;
        float lattice[3][3] = {};
        float gridOrigin[3] = {0.0f, 0.0f, 0.0f};
        GridCoordinateConvention coordinateConvention =
            GridCoordinateConvention::PeriodicPoint;

        std::vector<std::string> elements;
        std::vector<int> atomCounts;
        std::vector<std::array<float, 3>> positions;
        bool isDirect = true;

        std::array<int, 3> gridShape = {0, 0, 0};
        std::vector<float> density;
        float minValue = 0.0f;
        float maxValue = 0.0f;

        bool hasSpinPolarization = false;
        std::vector<float> spinDensity;

        std::vector<VolumetricBlock> volumetricBlocks;
        std::vector<AugmentationBlock> augmentationBlocks;
    };

    static ParseResult parse(const std::string& filePath, ProgressCallback progressCallback = nullptr);
    static ParseResult parseFromString(const std::string& content);

private:
    static bool parseStructureBlock(std::istream& stream, ParseResult& result);
    static bool parseDensityData(std::istream& stream,
                                 ParseResult& result,
                                 const ProgressCallback& progressCallback = nullptr,
                                 std::streampos totalSize = 0);
};

} // namespace infrastructure
} // namespace atoms
