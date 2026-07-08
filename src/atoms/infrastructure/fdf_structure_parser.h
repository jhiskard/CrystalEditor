// atoms/infrastructure/fdf_structure_parser.h
#pragma once

#include <istream>
#include <string>
#include <vector>

namespace atoms {
namespace infrastructure {

struct FdfStructure {
    bool success = false;
    std::string errorMessage;
    std::vector<std::string> warnings;

    bool hasCell = false;
    float cellVectors[3][3] = {
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f}
    };

    struct Atom {
        std::string symbol;
        float cartesian[3] = {0.0f, 0.0f, 0.0f};
    };

    std::vector<Atom> atoms;
};

class FdfStructureParser {
public:
    static FdfStructure parse(std::istream& stream);
    static FdfStructure parseFromString(const std::string& content);
    static bool looksLikeFdfStructure(std::istream& stream);
    static bool looksLikeFdfStructureFile(const std::string& filePath);
};

} // namespace infrastructure
} // namespace atoms
