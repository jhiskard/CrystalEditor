// atoms/infrastructure/poscar_parser.cpp
#include "poscar_parser.h"

#include <fstream>
#include <sstream>

namespace atoms {
namespace infrastructure {

PoscarParser::ParseResult PoscarParser::parse(const std::string& filePath) {
    ParseResult result;
    std::ifstream file(filePath);
    if (!file.is_open()) {
        result.errorMessage = "Failed to open file: " + filePath;
        return result;
    }

    result.structure = VaspStructureParser::parse(file);
    result.success = result.structure.success;
    result.errorMessage = result.structure.errorMessage;
    return result;
}

PoscarParser::ParseResult PoscarParser::parseFromString(const std::string& content) {
    ParseResult result;
    std::istringstream stream(content);
    result.structure = VaspStructureParser::parse(stream);
    result.success = result.structure.success;
    result.errorMessage = result.structure.errorMessage;
    return result;
}

} // namespace infrastructure
} // namespace atoms
