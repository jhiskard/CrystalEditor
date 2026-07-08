// atoms/infrastructure/vasp_structure_parser.h
#pragma once

#include <array>
#include <istream>
#include <string>
#include <vector>

namespace atoms {
namespace infrastructure {

struct VaspStructure {
    bool success = false;
    std::string errorMessage;

    std::string systemName;
    float scale = 1.0f;
    std::array<float, 3> coordinateScale = {1.0f, 1.0f, 1.0f};
    float lattice[3][3] = {};

    std::vector<std::string> elements;
    std::vector<int> atomCounts;
    std::vector<std::array<float, 3>> positions;
    bool isDirect = true;
    bool hasSelectiveDynamics = false;
};

class VaspStructureParser {
public:
    static VaspStructure parse(std::istream& stream);
    static VaspStructure parseFromString(const std::string& content);
    static bool looksLikePoscar(std::istream& stream);
    static bool looksLikePoscarFile(const std::string& filePath);
};

} // namespace infrastructure
} // namespace atoms
